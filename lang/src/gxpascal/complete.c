/*
 * AES Everywhere
 * gxPascal for the editor: errors without the C, completions, definitions
 *
 * The program is compiled as for a build, without writing its C. For a
 * completion or a definition the parser is told a place (the caret): the
 * first token it reads at or after it records the names it sees there (its
 * scopes, its unit), even when the line has a mistake, as a half-typed line
 * has. The text before the caret then says what is asked: a name being typed,
 * or a member after "a.b.", which those scopes resolve.
 */

#include "np.inl"
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

/* The same file: '/' and '\\' alike, and Windows' letters in any case */
int np_same_file(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        char ca = *a == '\\' ? '/' : (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
        char cb = *b == '\\' ? '/' : (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
        if (ca != cb)
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

uint32_t npascal_check(NPascal *np)
{
    np->noemit = 1;
    return npascal_compile(np);
}

/*---------------------------------------------------------------------------*/

static int i_ident(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/*---------------------------------------------------------------------------*/

/* The line up to the caret ends in a comment or a string */
static int i_in_comment(const char *s)
{
    int brace = 0, paren = 0, quote = 0;
    for (; *s != '\0'; ++s)
    {
        if (quote)
            quote = *s != '\'';
        else if (brace)
            brace = *s != '}';
        else if (paren)
        {
            if (s[0] == '*' && s[1] == ')')
            {
                paren = 0;
                s++;
            }
        }
        else if (*s == '\'')
            quote = 1;
        else if (*s == '{')
            brace = 1;
        else if (s[0] == '(' && s[1] == '*')
        {
            paren = 1;
            s++;
        }
        else if (s[0] == '/' && s[1] == '/')
            return 1;
    }
    return brace || paren || quote;
}

/*---------------------------------------------------------------------------*/

/*
 * What before ends with: the word being typed (*word) and the names before it
 * joined by dots (a.b(1).c[2]. gives a, b, c), in parts; 0 if before ends in a
 * comment or a string
 */
#define MAX_CHAIN 16

typedef struct _chain_t Chain;
struct _chain_t
{
    char names[MAX_CHAIN][64];
    int n;
    char word[64];
};

static int i_chain(const char *before, Chain *c)
{
    size_t end = strlen(before), i = end, n;
    memset(c, 0, sizeof(*c));
    if (i_in_comment(before))
        return 0;
    while (i > 0 && i_ident(before[i - 1]))
        i--;
    n = end - i < sizeof(c->word) ? end - i : sizeof(c->word) - 1;
    memcpy(c->word, before + i, n);
    c->word[n] = '\0';
    /* back over ".name", ".name(...)", ".name[...]" */
    while (i > 0 && before[i - 1] == '.' && c->n < MAX_CHAIN)
    {
        size_t e;
        i--;
        while (i > 0 && before[i - 1] == ' ')
            i--;
        while (i > 0 && (before[i - 1] == ')' || before[i - 1] == ']'))
        {
            int depth = 0;
            do
            {
                char ch = before[i - 1];
                if (ch == ')' || ch == ']')
                    depth++;
                else if (ch == '(' || ch == '[')
                    depth--;
                i--;
            } while (i > 0 && depth > 0);
            if (depth > 0)
                return 0;
        }
        e = i;
        while (i > 0 && i_ident(before[i - 1]))
            i--;
        if (i == e)
            return 0;
        n = e - i < 64 ? e - i : 63;
        memmove(c->names[1], c->names[0], sizeof(c->names[0]) * (size_t)c->n);
        memcpy(c->names[0], before + i, n);
        c->names[0][n] = '\0';
        c->n++;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static char *i_lower(char *dst, const char *src, size_t n)
{
    size_t i;
    for (i = 0; i + 1 < n && src[i] != '\0'; i++)
        dst[i] = (src[i] >= 'A' && src[i] <= 'Z') ? (char)(src[i] + 32) : src[i];
    dst[i] = '\0';
    return dst;
}

/*---------------------------------------------------------------------------*/

static Sym *i_unit_sym(NPascal *np, Unit *u)
{
    Sym *us = ar_alloc(np, sizeof(Sym));
    us->k = SK_UNIT;
    us->name = u->name;
    us->key = u->key;
    us->ofunit = u;
    if (u->path != NULL)
    {
        us->pos.file = u->path;
        us->pos.line = 1;
        us->pos.col = 1;
    }
    return us;
}

/*---------------------------------------------------------------------------*/

static Sym *i_record_field(Type *t, const char *key)
{
    int i;
    for (i = 0; i < t->nfields; i++)
    {
        if (strcmp(t->fields[i]->key, key) == 0)
            return t->fields[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* A name where the probe stopped, as the parser looked it up there */
static Sym *i_lookup(NPascal *np, const char *key)
{
    Scope *s;
    Sym *sym;
    Unit *u = np->probeunit;
    Mode m = u != NULL ? u->mode : np->mode;
    int i;
    for (s = np->probescope; s != NULL; s = s->parent)
    {
        if (s->selfclass != NULL)
        {
            if ((sym = class_find(s->selfclass, key)) != NULL)
                return sym;
            continue;
        }
        if (s->withtype != NULL)
        {
            sym = type_isclasslike(s->withtype) || s->withtype->members != NULL ? class_find(s->withtype, key) : i_record_field(s->withtype, key);
            if (sym != NULL)
                return sym;
            continue;
        }
        if ((sym = scope_find(s, key)) != NULL)
            return sym;
    }
    if (u != NULL)
    {
        if (u->impl != NULL && (sym = scope_find(u->impl, key)) != NULL)
            return sym;
        if (u->iface != NULL && (sym = scope_find(u->iface, key)) != NULL)
            return sym;
        for (i = u->uses.n - 1; i >= 0; i--)
        {
            Unit *v = u->uses.p[i];
            if (strcmp(v->key, key) == 0)
                return i_unit_sym(np, v);
            if (v->iface != NULL && (sym = scope_find(v->iface, key)) != NULL)
                return sym;
        }
        if (strcmp(u->key, key) == 0)
            return i_unit_sym(np, u);
    }
    if (MODE_ST(m) && (sym = scope_find(np->sysst, key)) != NULL)
        return sym;
    if ((sym = scope_find(MODE_OLD(m) ? np->sysold : np->sysdelphi, key)) != NULL)
        return sym;
    if ((sym = scope_find(np->sysscope, key)) != NULL)
        return sym;
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* The helper the probe's place sees for t (its unit's last, then the used units'), or NULL */
static Type *i_helper(NPascal *np, Type *t)
{
    Unit *u = np->probeunit;
    int i, j;
    if (u == NULL || t == NULL)
        return NULL;
    for (j = -1; j < u->uses.n; j++)
    {
        Unit *v = j < 0 ? u : u->uses.p[u->uses.n - 1 - j];
        for (i = v->helpers.n - 1; i >= 0; i--)
        {
            Type *h = v->helpers.p[i];
            Type *f = h->helperfor;
            if (f == t || (f != NULL && f->k == T_CLASS && t->k == T_CLASS && class_descends(t, f)) || (f != NULL && f->k == t->k && f->k != T_CLASS && f->k != T_RECORD && f->tsym == t->tsym))
                return h;
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* What "sym." has members of: its type (a pointer's target), or a class type itself (TForm1.Create) */
static Type *i_owner(Sym *sym)
{
    Type *t = NULL;
    if (sym == NULL)
        return NULL;
    switch (sym->k)
    {
    case SK_VAR:
    case SK_PARAM:
    case SK_FIELD:
    case SK_CONST:
    case SK_PROPERTY:
    case SK_TYPE:
        t = sym->ty;
        break;
    case SK_PROC:
        t = sym->proc != NULL ? sym->proc->result : NULL;
        break;
    default:
        break;
    }
    if (t != NULL && t->k == T_PTR && t->base != NULL && (t->base->k == T_RECORD || t->base->k == T_OBJECT))
        t = t->base;
    if (t != NULL && t->k == T_CLASSREF)
        t = t->base;
    return t;
}

/*---------------------------------------------------------------------------*/

static Sym *i_member(NPascal *np, Sym *of, const char *key)
{
    Type *t;
    if (of == NULL)
        return NULL;
    if (of->k == SK_UNIT)
    {
        Unit *v = of->ofunit;
        Sym *sym = NULL;
        if (v == NULL)
            return NULL;
        if (v == np->probeunit && v->impl != NULL)
            sym = scope_find(v->impl, key);
        if (sym == NULL && v->iface != NULL)
            sym = scope_find(v->iface, key);
        return sym;
    }
    t = i_owner(of);
    if (t == NULL)
        return NULL;
    {
        Type *h = i_helper(np, t);
        Sym *m = h != NULL ? class_find(h, key) : NULL;
        if (m != NULL)
            return m;
    }
    if (type_isclasslike(t) || t->k == T_INTF || (t->k == T_RECORD && t->members != NULL))
        return class_find(t, key);
    if (t->k == T_RECORD)
        return i_record_field(t, key);
    return NULL;
}

/*---------------------------------------------------------------------------*/

/* The chain's names resolved one after the other: what the last one is, or NULL */
static Sym *i_resolve(NPascal *np, const Chain *c, int count)
{
    char key[64];
    Sym *sym = NULL;
    int i;
    for (i = 0; i < count; i++)
    {
        i_lower(key, c->names[i], sizeof(key));
        sym = i == 0 ? i_lookup(np, key) : i_member(np, sym, key);
        if (sym == NULL)
            return NULL;
    }
    return sym;
}

/*---------------------------------------------------------------------------*/
/* The list of names */

typedef struct _names_t Names;
struct _names_t
{
    const char *prefix; /* lower case */
    size_t plen;
    Vec v;              /* const char *: names as declared */
};

static int i_shown(const char *name)
{
    const char *c;
    if (name == NULL || name[0] == '\0' || name[0] == '_')
        return 0;
    /* the published properties' hidden readers and writers (NPRttiG1, parse.c) */
    if (strncmp(name, "NPRtti", 6) == 0)
        return 0;
    for (c = name; *c != '\0'; ++c)
    {
        if (!i_ident(*c))
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

static void i_add(NPascal *np, Names *ns, const char *name)
{
    size_t i;
    if (!i_shown(name))
        return;
    for (i = 0; i < ns->plen; i++)
    {
        char c = name[i];
        if (c == '\0')
            return;
        if (c >= 'A' && c <= 'Z')
            c = (char)(c + 32);
        if (c != ns->prefix[i])
            return;
    }
    vec_push(np, &ns->v, (void *)name);
}

/*---------------------------------------------------------------------------*/

static void i_add_scope(NPascal *np, Names *ns, Scope *s)
{
    Sym *sym;
    if (s == NULL)
        return;
    for (sym = s->first; sym != NULL; sym = sym->next)
        i_add(np, ns, sym->name);
}

/*---------------------------------------------------------------------------*/

static void i_add_members(NPascal *np, Names *ns, Type *t)
{
    int i;
    if (t == NULL)
        return;
    {
        /* a helper's members too */
        Type *h = i_helper(np, t);
        if (h != NULL)
            i_add_scope(np, ns, h->members);
    }
    if (t->k == T_RECORD && t->members != NULL)
    {
        /* a record with methods: its fields are among its members */
        i_add_scope(np, ns, t->members);
        return;
    }
    if (type_isclasslike(t) || t->k == T_INTF)
    {
        for (; t != NULL; t = t->parent)
            i_add_scope(np, ns, t->members);
    }
    else if (t->k == T_RECORD)
    {
        for (i = 0; i < t->nfields; i++)
            i_add(np, ns, t->fields[i]->name);
    }
}

/*---------------------------------------------------------------------------*/

/* Every name the probe's place sees */
static void i_add_visible(NPascal *np, Names *ns)
{
    Scope *s;
    Unit *u = np->probeunit;
    Mode m = u != NULL ? u->mode : np->mode;
    int i;
    for (s = np->probescope; s != NULL; s = s->parent)
    {
        if (s->selfclass != NULL)
            i_add_members(np, ns, s->selfclass);
        else if (s->withtype != NULL)
            i_add_members(np, ns, s->withtype);
        else
            i_add_scope(np, ns, s);
    }
    if (u != NULL)
    {
        i_add_scope(np, ns, u->impl);
        i_add_scope(np, ns, u->iface);
        for (i = 0; i < u->uses.n; i++)
        {
            Unit *v = u->uses.p[i];
            i_add(np, ns, v->name);
            i_add_scope(np, ns, v->iface);
        }
        if (!u->isprogram)
            i_add(np, ns, u->name);
    }
    if (MODE_ST(m))
        i_add_scope(np, ns, np->sysst);
    i_add_scope(np, ns, MODE_OLD(m) ? np->sysold : np->sysdelphi);
    i_add_scope(np, ns, np->sysscope);
}

/*---------------------------------------------------------------------------*/

static int i_cmp(const void *a, const void *b)
{
    const char *x = *(const char *const *)a, *y = *(const char *const *)b;
    for (;; ++x, ++y)
    {
        char cx = (*x >= 'A' && *x <= 'Z') ? (char)(*x + 32) : *x;
        char cy = (*y >= 'A' && *y <= 'Z') ? (char)(*y + 32) : *y;
        if (cx != cy || cx == '\0')
            return (unsigned char)cx - (unsigned char)cy;
    }
}

/*---------------------------------------------------------------------------*/

/* Compiles, stopping the probe at path:line after before */
static void i_probe(NPascal *np, const char *pathname, uint32_t line, const char *before)
{
    np->probefile = ar_strdup(np, pathname);
    np->probeline = (int)line;
    np->probecol = (int)strlen(before) + 1;
    npascal_check(np);
}

/*---------------------------------------------------------------------------*/

const char *npascal_complete(NPascal *np, const char *pathname, uint32_t line, const char *before)
{
    Chain c;
    Names ns;
    Buf b = {0};
    char prefix[64];
    char *list;
    int i;
    if (!i_chain(before, &c))
        return NULL;
    i_probe(np, pathname, line, before);
    if (np->probescope == NULL && np->probeunit == NULL)
        return NULL;
    memset(&ns, 0, sizeof(ns));
    ns.prefix = i_lower(prefix, c.word, sizeof(prefix));
    ns.plen = strlen(prefix);
    if (c.n == 0)
    {
        i_add_visible(np, &ns);
    }
    else
    {
        Sym *of = i_resolve(np, &c, c.n);
        if (of == NULL)
            return NULL;
        if (of->k == SK_UNIT)
        {
            if (of->ofunit != NULL)
            {
                if (of->ofunit == np->probeunit)
                    i_add_scope(np, &ns, of->ofunit->impl);
                i_add_scope(np, &ns, of->ofunit->iface);
            }
        }
        else
        {
            i_add_members(np, &ns, i_owner(of));
        }
    }
    if (ns.v.n == 0)
        return NULL;
    qsort(ns.v.p, (size_t)ns.v.n, sizeof(void *), i_cmp);
    for (i = 0; i < ns.v.n; i++)
    {
        /* each name once, as it was first declared */
        if (i > 0 && i_cmp(&ns.v.p[i - 1], &ns.v.p[i]) == 0)
            continue;
        if (b.len > 0)
            buf_add(&b, "\n");
        buf_add(&b, ns.v.p[i]);
    }
    list = ar_strndup(np, b.p != NULL ? b.p : "", b.len);
    buf_free(&b);
    return list;
}

/*---------------------------------------------------------------------------*/

int npascal_definition(NPascal *np, const char *pathname, uint32_t line, const char *before, const char **defpath, uint32_t *defline, uint32_t *defcol)
{
    Chain c;
    Sym *sym;
    if (!i_chain(before, &c) || c.word[0] == '\0' || c.n >= MAX_CHAIN)
        return 0;
    /* the word itself is the chain's last name */
    strcpy(c.names[c.n], c.word);
    c.n++;
    i_probe(np, pathname, line, before);
    sym = i_resolve(np, &c, c.n);
    if (sym == NULL || sym->pos.file == NULL || sym->pos.line <= 0)
        return 0;
    *defpath = sym->pos.file;
    *defline = (uint32_t)sym->pos.line;
    *defcol = (uint32_t)(sym->pos.col > 0 ? sym->pos.col : 1);
    return 1;
}

/*---------------------------------------------------------------------------*/
/* The debugger's view */

static void i_type_text(Buf *b, const Type *t, int depth)
{
    if (t == NULL)
    {
        buf_add(b, "?");
        return;
    }
    if (t->k == T_STR)
    {
        buf_add(b, "string");
        return;
    }
    if (t->tsym != NULL && t->tsym->name != NULL)
    {
        buf_add(b, t->tsym->name);
        return;
    }
    if (depth > 4)
    {
        buf_add(b, "...");
        return;
    }
    switch (t->k)
    {
    case T_STR:
        buf_add(b, "string");
        break;
    case T_SSTR:
        buf_printf(b, "string[%d]", t->sslen);
        break;
    case T_PTR:
        if (t->base == NULL)
            buf_add(b, "Pointer");
        else
        {
            buf_add(b, "^");
            i_type_text(b, t->base, depth + 1);
        }
        break;
    case T_DYN:
    case T_OPEN:
        buf_add(b, "array of ");
        i_type_text(b, t->base, depth + 1);
        break;
    case T_ARRAY:
        buf_printf(b, "array[%lld..%lld] of ", (long long)t->lo, (long long)t->hi);
        i_type_text(b, t->base, depth + 1);
        break;
    case T_SET:
        buf_add(b, "set of ");
        i_type_text(b, t->base, depth + 1);
        break;
    case T_RECORD:
        buf_add(b, "record");
        break;
    case T_ENUM:
        buf_add(b, "(enumeration)");
        break;
    case T_INT:
        buf_printf(b, "%lld..%lld", (long long)t->lo, (long long)t->hi);
        break;
    case T_CLASSREF:
        buf_add(b, "class of ");
        i_type_text(b, t->base, depth + 1);
        break;
    case T_PROC:
        buf_add(b, t->result != NULL ? "function" : "procedure");
        break;
    case T_FILE:
    case T_TEXT:
        buf_add(b, t->k == T_TEXT ? "Text" : "file");
        break;
    default:
        buf_add(b, "?");
        break;
    }
}

/*---------------------------------------------------------------------------*/

/* How the debugger shows a value of the type: one letter */
static char i_type_kind(const Type *t)
{
    if (t == NULL)
        return 'O';
    switch (t->k)
    {
    case T_INT:
        return 'i';
    case T_BOOL:
        return 'b';
    case T_CHAR:
        return 'c';
    case T_WCHAR:
        return 'w';
    case T_ENUM:
        return 'e';
    case T_REAL:
        return 'r';
    case T_STR:
        return 's';
    case T_SSTR:
        return 'S';
    case T_CLASS:
    case T_INTF:
    case T_CLASSREF:
        return 'C';
    case T_RECORD:
    case T_OBJECT:
        return 'R';
    case T_DYN:
        return 'D';
    case T_ARRAY:
        return 'A';
    case T_SET:
        return 'T';
    case T_PTR:
    case T_NIL:
    case T_PROC:
        return 'P';
    default:
        return 'O';
    }
}

/*---------------------------------------------------------------------------*/

static void i_local_line(Buf *b, const Sym *s)
{
    const Type *t = s->ty;
    int i;
    if (s->cname == NULL || s->name == NULL)
        return;
    buf_printf(b, "%s\t%s\t", s->cname, s->name);
    i_type_text(b, t, 0);
    buf_printf(b, "\t%c\t", i_type_kind(t));
    /* an enumeration's values: name=value,... */
    while (t != NULL && t->k == T_ENUM && t->values == NULL && t->base != NULL)
        t = t->base;
    if (t != NULL && t->k == T_ENUM)
    {
        for (i = 0; i < t->nvalues; i++)
            buf_printf(b, "%s%s=%lld", i > 0 ? "," : "", t->values[i]->name, (long long)t->values[i]->v.i);
    }
    buf_add(b, "\n");
}

/*---------------------------------------------------------------------------*/

const char *npascal_locals(NPascal *np, const char *pathname, uint32_t line)
{
    Buf b = {0};
    Scope *s;
    char *table;
    np->probefile = ar_strdup(np, pathname);
    np->probeline = (int)line;
    np->probecol = 1;
    npascal_check(np);
    for (s = np->probescope; s != NULL; s = s->parent)
    {
        Sym *sym;
        if (s->withtype != NULL || s->selfclass != NULL)
            continue;
        for (sym = s->first; sym != NULL; sym = sym->next)
        {
            if (sym->k == SK_VAR || sym->k == SK_PARAM)
                i_local_line(&b, sym);
        }
        if (s->proc != NULL && s->proc->scope == s)
        {
            Proc *pr = s->proc;
            /* the old modes' Result is no name in the scope: the function's own */
            if (pr->resultvar != NULL && MODE_OLD(np->probeunit != NULL ? np->probeunit->mode : np->mode))
                i_local_line(&b, pr->resultvar);
        }
    }
    table = ar_strndup(np, b.p != NULL ? b.p : "", b.len);
    buf_free(&b);
    return table;
}
