/*
 * AES-X
 * gxPascal: the arena, text and arrays, and the lexer (with {$...} directives,
 * conditional compilation and {$I} includes)
 */

#include "np.inl"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

#define BLOCK_SIZE (256 * 1024)

void *ar_alloc(NPascal *np, size_t size)
{
    void *p;
    size = (size + 15) & ~(size_t)15;
    if (size > np->blockleft)
    {
        size_t n = size > BLOCK_SIZE ? size : BLOCK_SIZE;
        np->block = calloc(1, n);
        if (np->block == NULL)
        {
            fprintf(stderr, "gxpascal: out of memory\n");
            exit(3);
        }
        np->blockleft = n;
        /* the list of blocks itself lives on the heap */
        if (np->blocks.n == np->blocks.cap)
        {
            np->blocks.cap = np->blocks.cap ? np->blocks.cap * 2 : 64;
            np->blocks.p = realloc(np->blocks.p, (size_t)np->blocks.cap * sizeof(void *));
        }
        np->blocks.p[np->blocks.n++] = np->block;
    }
    p = np->block;
    np->block += size;
    np->blockleft -= size;
    return p;
}

/*---------------------------------------------------------------------------*/

char *ar_strndup(NPascal *np, const char *s, size_t n)
{
    char *p = ar_alloc(np, n + 1);
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

/*---------------------------------------------------------------------------*/

char *ar_strdup(NPascal *np, const char *s)
{
    return ar_strndup(np, s, strlen(s));
}

/*---------------------------------------------------------------------------*/

char *ar_printf(NPascal *np, const char *fmt, ...)
{
    char tmp[1024];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < (int)sizeof(tmp))
        return ar_strndup(np, tmp, (size_t)n);
    else
    {
        char *p = ar_alloc(np, (size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(p, (size_t)n + 1, fmt, ap);
        va_end(ap);
        return p;
    }
}

/*---------------------------------------------------------------------------*/

void buf_addn(Buf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap)
    {
        size_t cap = b->cap ? b->cap * 2 : 4096;
        while (cap < b->len + n + 1)
            cap *= 2;
        b->p = realloc(b->p, cap);
        b->cap = cap;
    }
    memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
}

/*---------------------------------------------------------------------------*/

void buf_add(Buf *b, const char *s)
{
    buf_addn(b, s, strlen(s));
}

/*---------------------------------------------------------------------------*/

void buf_printf(Buf *b, const char *fmt, ...)
{
    char tmp[2048];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(tmp, sizeof(tmp), fmt, ap);
    va_end(ap);
    if (n < (int)sizeof(tmp))
        buf_addn(b, tmp, (size_t)n);
    else
    {
        char *p = malloc((size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(p, (size_t)n + 1, fmt, ap);
        va_end(ap);
        buf_addn(b, p, (size_t)n);
        free(p);
    }
}

/*---------------------------------------------------------------------------*/

void buf_free(Buf *b)
{
    free(b->p);
    b->p = NULL;
    b->len = b->cap = 0;
}

/*---------------------------------------------------------------------------*/

void vec_push(NPascal *np, Vec *v, void *x)
{
    if (v->n == v->cap)
    {
        int cap = v->cap ? v->cap * 2 : 8;
        void **p = ar_alloc(np, (size_t)cap * sizeof(void *));
        if (v->n)
            memcpy(p, v->p, (size_t)v->n * sizeof(void *));
        v->p = p;
        v->cap = cap;
    }
    v->p[v->n++] = x;
}

/*---------------------------------------------------------------------------*/

char *np_lower(NPascal *np, const char *s)
{
    size_t n = strlen(s), i;
    char *p = ar_alloc(np, n + 1);
    for (i = 0; i < n; i++)
        p[i] = (char)tolower((unsigned char)s[i]);
    p[n] = '\0';
    return p;
}

/*---------------------------------------------------------------------------*/

int np_eq(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

static const char *i_KEYWORDS[KW_LAST - KW_FIRST] = {
    "and", "array", "as", "asm", "begin", "case", "class", "const", "constructor", "destructor", "div", "do", "downto", "else", "end", "except",
    "file", "finalization", "finally", "for", "function", "goto", "if", "implementation", "in", "inherited", "initialization", "interface", "is",
    "label", "library", "mod", "nil", "not", "object", "of", "or", "packed", "procedure", "program", "property", "raise", "record", "repeat", "set",
    "shl", "shr", "string", "then", "to", "try", "type", "unit", "until", "uses", "var", "while", "with", "xor", "loop"};

static const char *i_PUNCT[] = {"end of file", "name", "number", "number", "string", "'+'", "'-'", "'*'", "'/'", "'='", "'<>'", "'<'", "'>'", "'<='", "'>='",
    "'('", "')'", "'['", "']'", "','", "';'", "':'", "':='", "'.'", "'..'", "'^'", "'@'", "'+='", "'-='", "'*='", "'/='"};

const char *tok_name(Tok k)
{
    static char buf[KW_LAST - KW_FIRST][24];
    if (k < KW_FIRST)
        return i_PUNCT[k];
    if (k < KW_LAST)
    {
        char *b = buf[k - KW_FIRST];
        snprintf(b, 24, "'%s'", i_KEYWORDS[k - KW_FIRST]);
        return b;
    }
    return "?";
}

/*---------------------------------------------------------------------------*/

static Tok i_keyword(const Lexer *lx, const char *key)
{
    int i;
    for (i = 0; i < KW_LAST - KW_FIRST; i++)
    {
        if (strcmp(i_KEYWORDS[i], key) == 0)
        {
            Tok k = (Tok)(KW_FIRST + i);
            Mode m = lx->unit != NULL ? lx->unit->mode : lx->np->mode;
            if (k == KW_LOOP && !MODE_ST(m))
                return TK_ID;
            /* ST Pascal's Shl(x, n) and Shr(x, n) are functions */
            if ((k == KW_SHL || k == KW_SHR) && MODE_ST(m))
                return TK_ID;
            /* Turbo Pascal 5 and the Atari compilers before objects knew none of these */
            if ((k == KW_CLASS || k == KW_AS || k == KW_IS || k == KW_PROPERTY || k == KW_TRY || k == KW_EXCEPT || k == KW_FINALLY || k == KW_RAISE ||
                 k == KW_INITIALIZATION || k == KW_FINALIZATION || k == KW_LIBRARY) && MODE_ST(m))
                return TK_ID;
            if ((k == KW_CLASS || k == KW_AS || k == KW_IS || k == KW_PROPERTY || k == KW_TRY || k == KW_EXCEPT || k == KW_FINALLY || k == KW_RAISE ||
                 k == KW_INITIALIZATION || k == KW_FINALIZATION) && (m == MODE_TP || m == MODE_PUREPASCAL))
                return TK_ID;
            /* Free Pascal's own mode: Turbo Pascal's words, and units' initialization and finalization */
            if ((k == KW_CLASS || k == KW_AS || k == KW_IS || k == KW_PROPERTY || k == KW_TRY || k == KW_EXCEPT || k == KW_FINALLY || k == KW_RAISE) && m == MODE_FPC)
                return TK_ID;
            return k;
        }
    }
    return TK_ID;
}

/*---------------------------------------------------------------------------*/

static Pos i_pos(const Lexer *lx)
{
    Pos p;
    const LineMap *map = lx->unit != NULL ? lx->unit->linemap : NULL;
    if (map != NULL && lx->src->path == lx->unit->path && lx->src->line >= 1 && lx->src->line <= map->n && map->pos[lx->src->line - 1].file != NULL)
        return map->pos[lx->src->line - 1];
    p.file = lx->src->path;
    p.line = lx->src->line;
    p.col = (int)(lx->src->p - lx->src->linestart) + 1;
    return p;
}

/*---------------------------------------------------------------------------*/

/* the symbols of the unit being read, or the command line's */
static Vec *i_defs(const Lexer *lx)
{
    return lx->unit != NULL && lx->unit->owndefs ? &lx->unit->defines : &lx->np->defines;
}

static int i_defined(const Lexer *lx, const char *name)
{
    Vec *d = i_defs(lx);
    int i;
    /* FPC in Free Pascal's mode (the units of Turbo Pascal's world, -M fpc) */
    if (np_eq(name, "fpc") && lx->unit != NULL && lx->unit->mode == MODE_FPC)
        return 1;
    for (i = 0; i < d->n; i++)
    {
        if (np_eq(d->p[i], name))
            return 1;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

static void i_define(Lexer *lx, const char *name, int on)
{
    Vec *d = i_defs(lx);
    int i;
    for (i = 0; i < d->n; i++)
    {
        if (np_eq(d->p[i], name))
        {
            if (!on)
            {
                d->p[i] = d->p[d->n - 1];
                d->n--;
            }
            return;
        }
    }
    if (on)
        vec_push(lx->np, d, np_lower(lx->np, name));
}

/*---------------------------------------------------------------------------*/

/* Whether the text is read: every level of {$IF} says so */
static int i_active(const Lexer *lx)
{
    return lx->nifs == 0 || lx->ifs[lx->nifs - 1] == 1;
}

/*---------------------------------------------------------------------------*/

/* {$IF ...}: defined(X), not, and, or, parentheses, numbers (true when not 0), comparisons
   (=, <>, <, >, <=, >=) and SizeOf of the simple types */
static int i_ifexpr(Lexer *lx, const char **pp);

/* SizeOf(name) in {$IF}: the simple types' sizes here, 0 for another */
static int i_ifsizeof(Lexer *lx, const char *name)
{
    static const char *const s8[] = {"extended", "double", "real", "comp", "currency", "int64", "qword", "uint64",
                                     "pointer", "codepointer", "ptrint", "ptruint", "sizeint", "sizeuint", "nativeint",
                                     "nativeuint", "pchar", "tobject", "string", "ansistring", NULL};
    static const char *const s4[] = {"single", "longint", "longword", "cardinal", "dword", "integer", "int32", "uint32", NULL};
    static const char *const s2[] = {"word", "smallint", "int16", "uint16", "widechar", NULL};
    static const char *const s1[] = {"byte", "shortint", "int8", "uint8", "char", "ansichar", "boolean", NULL};
    const char *const *lists[] = {s8, s4, s2, s1};
    static const int sizes[] = {8, 4, 2, 1};
    int i, j;
    (void)lx;
    for (i = 0; i < 4; i++)
    {
        for (j = 0; lists[i][j] != NULL; j++)
        {
            if (np_eq(name, lists[i][j]))
                return sizes[i];
        }
    }
    return 0;
}

static int64_t i_ifprimary(Lexer *lx, const char **pp)
{
    const char *p = *pp;
    char word[64];
    int n = 0;
    int64_t v = 0;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == '(')
    {
        p++;
        v = i_ifexpr(lx, &p);
        while (*p == ' ')
            p++;
        if (*p == ')')
            p++;
        *pp = p;
        return v;
    }
    while (isalnum((unsigned char)*p) || *p == '_')
    {
        if (n < 63)
            word[n++] = *p;
        p++;
    }
    word[n] = '\0';
    if (np_eq(word, "not"))
    {
        *pp = p;
        return !i_ifprimary(lx, pp);
    }
    if (np_eq(word, "sizeof"))
    {
        char name[64];
        int m = 0;
        while (*p == ' ' || *p == '(')
            p++;
        while (isalnum((unsigned char)*p) || *p == '_')
        {
            if (m < 63)
                name[m++] = *p;
            p++;
        }
        name[m] = '\0';
        while (*p == ' ' || *p == ')')
            p++;
        *pp = p;
        return i_ifsizeof(lx, name);
    }
    if (np_eq(word, "defined") || np_eq(word, "declared"))
    {
        char name[64];
        int m = 0;
        while (*p == ' ' || *p == '(')
            p++;
        while (isalnum((unsigned char)*p) || *p == '_')
        {
            if (m < 63)
                name[m++] = *p;
            p++;
        }
        name[m] = '\0';
        while (*p == ' ' || *p == ')')
            p++;
        *pp = p;
        return np_eq(word, "defined") ? i_defined(lx, name) : 0;
    }
    if (np_eq(word, "true"))
        v = 1;
    else if (isdigit((unsigned char)word[0]))
        v = strtoll(word, NULL, 10);
    *pp = p;
    return v;
}

/* a comparison of two primaries, or one */
static int64_t i_ifcompare(Lexer *lx, const char **pp)
{
    int64_t v = i_ifprimary(lx, pp), w;
    const char *p = *pp;
    int op;
    while (*p == ' ' || *p == '\t')
        p++;
    if (p[0] == '<' && p[1] == '>')
        op = 1, p += 2;
    else if (p[0] == '<' && p[1] == '=')
        op = 2, p += 2;
    else if (p[0] == '>' && p[1] == '=')
        op = 3, p += 2;
    else if (p[0] == '=')
        op = 4, p += 1;
    else if (p[0] == '<')
        op = 5, p += 1;
    else if (p[0] == '>')
        op = 6, p += 1;
    else
        return v;
    *pp = p;
    w = i_ifprimary(lx, pp);
    switch (op)
    {
    case 1: return v != w;
    case 2: return v <= w;
    case 3: return v >= w;
    case 4: return v == w;
    case 5: return v < w;
    default: return v > w;
    }
}

static int i_ifexpr(Lexer *lx, const char **pp)
{
    int v = i_ifcompare(lx, pp) != 0;
    for (;;)
    {
        const char *p = *pp;
        while (*p == ' ' || *p == '\t')
            p++;
        if ((p[0] == 'a' || p[0] == 'A') && (p[1] == 'n' || p[1] == 'N') && (p[2] == 'd' || p[2] == 'D') && !isalnum((unsigned char)p[3]))
        {
            int w;
            p += 3;
            *pp = p;
            w = i_ifcompare(lx, pp) != 0;
            v = v && w;
        }
        else if ((p[0] == 'o' || p[0] == 'O') && (p[1] == 'r' || p[1] == 'R') && !isalnum((unsigned char)p[2]))
        {
            int w;
            p += 2;
            *pp = p;
            w = i_ifcompare(lx, pp) != 0;
            v = v || w;
        }
        else
        {
            *pp = p;
            return v;
        }
    }
}

/*---------------------------------------------------------------------------*/

static void i_include(Lexer *lx, const char *name, Pos pos)
{
    char *path = NULL;
    uint32_t size = 0;
    char *text = NULL;
    Src *s;
    if (lx->np->load != NULL)
        text = lx->np->load(lx->np->loaduser, name, 1, lx->src->path, &path, &size);
    if (text == NULL)
    {
        np_error(lx->np, pos, "cannot find the include file '%s'", name);
        return;
    }
    s = ar_alloc(lx->np, sizeof(Src));
    s->path = ar_strdup(lx->np, path);
    s->text = ar_strndup(lx->np, text, size);
    free(text);
    free(path);
    s->p = s->text;
    s->end = s->text + size;
    s->line = 1;
    s->linestart = s->p;
    s->prev = lx->src;
    lx->src = s;
}

/*---------------------------------------------------------------------------*/

static Mode i_modename(const char *s, int *ok)
{
    *ok = 1;
    if (np_eq(s, "delphi") || np_eq(s, "objfpc") || np_eq(s, "delphiunicode"))
        return MODE_DELPHI;
    if (np_eq(s, "tp") || np_eq(s, "turbo"))
        return MODE_TP;
    if (np_eq(s, "purepascal") || np_eq(s, "pure"))
        return MODE_PUREPASCAL;
    if (np_eq(s, "stpascal") || np_eq(s, "stpascalplus"))
        return MODE_STPASCAL;
    if (np_eq(s, "personal") || np_eq(s, "personalpascal"))
        return MODE_PERSONAL;
    /* Free Pascal's ISO, Extended Pascal and Mac Pascal modes: its own mode here */
    if (np_eq(s, "fpc") || np_eq(s, "iso") || np_eq(s, "extendedpascal") || np_eq(s, "macpas"))
        return MODE_FPC;
    *ok = 0;
    return MODE_DELPHI;
}

/*---------------------------------------------------------------------------*/

/* {$RTTI INHERIT|EXPLICIT METHODS([vcPublic, ...]) PROPERTIES([...]) FIELDS([...])}: whose
   members the Rtti unit sees in the types after it (Delphi's; the sections not named keep theirs) */
static void i_rtti_directive(Unit *u, const char *arg)
{
    static const char *const sections[3] = {"methods", "properties", "fields"};
    const char *s = arg;
    int k;
    if (!u->rttivisset)
    {
        u->rttivis[0] = 12;
        u->rttivis[1] = 12;
        u->rttivis[2] = 15;
        u->rttivisset = 1;
    }
    while (*s)
    {
        char w[32];
        size_t n = 0;
        while (*s && !isalpha((unsigned char)*s))
            s++;
        while (*s && (isalnum((unsigned char)*s) || *s == '_') && n < sizeof(w) - 1)
            w[n++] = (char)tolower((unsigned char)*s++);
        w[n] = '\0';
        for (k = 0; k < 3 && strcmp(w, sections[k]) != 0; k++)
            ;
        if (k == 3)
            continue;
        /* (...[vcPrivate, vcProtected, vcPublic, vcPublished]) or a constant's name */
        {
            int mask = 0, depth = 0;
            while (*s && *s != '(')
                s++;
            do
            {
                if (*s == '(')
                    depth++;
                else if (*s == ')')
                    depth--;
                else if (isalpha((unsigned char)*s))
                {
                    char v[40];
                    size_t m = 0;
                    while (*s && (isalnum((unsigned char)*s) || *s == '_') && m < sizeof(v) - 1)
                        v[m++] = (char)tolower((unsigned char)*s++);
                    v[m] = '\0';
                    if (strcmp(v, "vcprivate") == 0)
                        mask |= 1;
                    else if (strcmp(v, "vcprotected") == 0)
                        mask |= 2;
                    else if (strcmp(v, "vcpublic") == 0)
                        mask |= 4;
                    else if (strcmp(v, "vcpublished") == 0)
                        mask |= 8;
                    continue;
                }
                if (*s)
                    s++;
            } while (*s && depth > 0);
            u->rttivis[k] = mask;
        }
    }
}

/* A directive's text, without {$ and }: name and argument */
static void i_directive(Lexer *lx, const char *text, size_t len, Pos pos)
{
    char name[32], arg[512];
    size_t i = 0, n = 0, m = 0;
    while (i < len && (isalnum((unsigned char)text[i]) || text[i] == '_') && n < sizeof(name) - 1)
        name[n++] = (char)tolower((unsigned char)text[i++]);
    name[n] = '\0';
    /* Mac Pascal's {$IFC}, {$ELIFC}, {$ELSEC}, {$ENDC}: the conditionals */
    if (strcmp(name, "ifc") == 0)
        strcpy(name, "if");
    else if (strcmp(name, "elifc") == 0)
        strcpy(name, "elseif");
    else if (strcmp(name, "elsec") == 0)
        strcpy(name, "else");
    else if (strcmp(name, "endc") == 0)
        strcpy(name, "endif");
    /* ST Pascal Plus's {$IGEMCONST}: an include, its name right after the I */
    if (n > 1 && name[0] == 'i' && MODE_ST(lx->unit != NULL ? lx->unit->mode : lx->np->mode) && strcmp(name, "if") != 0 &&
        strcmp(name, "ifdef") != 0 && strcmp(name, "ifndef") != 0 && strcmp(name, "ifopt") != 0 && strcmp(name, "ifend") != 0 &&
        strcmp(name, "include") != 0 && strcmp(name, "info") != 0)
    {
        i = 1;
        n = 1;
        name[1] = '\0';
    }
    /* {$I+} {$R-}: switches; a list {$I+,R-} too */
    if (i < len && (text[i] == '+' || text[i] == '-'))
    {
        if (!i_active(lx))
            return;
        for (;;)
        {
            int on = text[i] == '+';
            if (np_eq(name, "h"))
                lx->unit->shortstrings = !on;
            else if (np_eq(name, "i"))
                lx->unit->iocheck = on;
            else if (np_eq(name, "b"))
                lx->unit->completebool = on;
            else if (np_eq(name, "r"))
                lx->unit->rangecheck = on;
            else if (np_eq(name, "z"))
                lx->unit->enumsize = on ? 4 : 0;
            else if (np_eq(name, "bitpacking"))
                lx->unit->bitpacking = on;
            else if (np_eq(name, "a"))
                lx->unit->packrecords = on ? 0 : 1;
            i++;
            if (i >= len || text[i] != ',')
                break;
            i++;
            n = 0;
            while (i < len && (text[i] == ' '))
                i++;
            while (i < len && isalpha((unsigned char)text[i]) && n < sizeof(name) - 1)
                name[n++] = (char)tolower((unsigned char)text[i++]);
            name[n] = '\0';
            if (i >= len || (text[i] != '+' && text[i] != '-'))
                break;
        }
        return;
    }
    while (i < len && (text[i] == ' ' || text[i] == '\t'))
        i++;
    while (i < len && m < sizeof(arg) - 1)
        arg[m++] = text[i++];
    while (m > 0 && (arg[m - 1] == ' ' || arg[m - 1] == '\t' || arg[m - 1] == '\r' || arg[m - 1] == '\n'))
        m--;
    arg[m] = '\0';

    /* conditionals are looked at even when skipping */
    if (strcmp(name, "ifdef") == 0 || strcmp(name, "ifndef") == 0 || strcmp(name, "if") == 0 || strcmp(name, "ifopt") == 0)
    {
        int v;
        if (lx->nifs == MAX_IFS)
        {
            np_error(lx->np, pos, "too many nested {$IF}");
            return;
        }
        if (!i_active(lx))
        {
            lx->ifs[lx->nifs++] = -1;
            return;
        }
        if (name[2] == 'd')
        {
            char w[64];
            size_t k = 0;
            while (arg[k] && (isalnum((unsigned char)arg[k]) || arg[k] == '_') && k < 63)
            {
                w[k] = arg[k];
                k++;
            }
            w[k] = '\0';
            v = i_defined(lx, w);
        }
        else if (name[2] == 'n')
        {
            char w[64];
            size_t k = 0;
            while (arg[k] && (isalnum((unsigned char)arg[k]) || arg[k] == '_') && k < 63)
            {
                w[k] = arg[k];
                k++;
            }
            w[k] = '\0';
            v = !i_defined(lx, w);
        }
        else if (name[2] == 'o')
            v = 0;
        else
        {
            const char *p = arg;
            v = i_ifexpr(lx, &p);
        }
        lx->ifs[lx->nifs++] = v ? 1 : 0;
        return;
    }
    if (strcmp(name, "elseif") == 0)
    {
        if (lx->nifs == 0)
            np_error(lx->np, pos, "{$ELSEIF} without {$IF}");
        else if (lx->ifs[lx->nifs - 1] == 1)
            lx->ifs[lx->nifs - 1] = -1;
        else if (lx->ifs[lx->nifs - 1] == 0 && (lx->nifs == 1 || lx->ifs[lx->nifs - 2] == 1))
        {
            const char *p = arg;
            lx->ifs[lx->nifs - 1] = i_ifexpr(lx, &p) ? 1 : 0;
        }
        return;
    }
    if (strcmp(name, "else") == 0)
    {
        if (lx->nifs == 0)
            np_error(lx->np, pos, "{$ELSE} without {$IF}");
        else if (lx->ifs[lx->nifs - 1] == 1)
            lx->ifs[lx->nifs - 1] = -1;
        else if (lx->ifs[lx->nifs - 1] == 0)
            lx->ifs[lx->nifs - 1] = (lx->nifs == 1 || lx->ifs[lx->nifs - 2] == 1) ? 1 : -1;
        return;
    }
    if (strcmp(name, "endif") == 0 || strcmp(name, "ifend") == 0)
    {
        if (lx->nifs == 0)
            np_error(lx->np, pos, "{$ENDIF} without {$IF}");
        else
            lx->nifs--;
        return;
    }
    if (!i_active(lx))
        return;

    if (strcmp(name, "define") == 0 || strcmp(name, "undef") == 0)
    {
        char w[64];
        size_t k = 0;
        while (arg[k] && (isalnum((unsigned char)arg[k]) || arg[k] == '_') && k < 63)
        {
            w[k] = arg[k];
            k++;
        }
        w[k] = '\0';
        i_define(lx, w, name[0] == 'd');
    }
    else if (strcmp(name, "i") == 0 || strcmp(name, "include") == 0)
    {
        char *a = arg;
        size_t k;
        if (*a == '\'')
        {
            a++;
            for (k = 0; a[k] && a[k] != '\''; k++)
                ;
            a[k] = '\0';
        }
        if (*a)
            i_include(lx, a, pos);
    }
    else if (strcmp(name, "rtti") == 0 && lx->unit != NULL)
        i_rtti_directive(lx->unit, arg);
    else if (strcmp(name, "bitpacking") == 0 && lx->unit != NULL)
        lx->unit->bitpacking = np_eq(arg, "on") || strcmp(arg, "+") == 0;
    else if (strcmp(name, "mode") == 0)
    {
        int ok;
        Mode md = i_modename(arg, &ok);
        if (!ok)
            np_error(lx->np, pos, "unknown mode '%s' (delphi, tp, purepascal, stpascal, personal, fpc)", arg);
        else
        {
            lx->unit->mode = md;
            lx->unit->shortstrings = MODE_OLD(md);
            lx->unit->bitpacking = np_eq(arg, "macpas");
            /* the mode's enumerations' and sets' sizes (Free Pascal's: 4 or 32 bytes, 2 in Mac
               Pascal's mode; Delphi's and Turbo Pascal's: as small as they fit, sets by bytes) */
            lx->unit->enumsize = md == MODE_FPC || np_eq(arg, "objfpc") ? (np_eq(arg, "macpas") ? 2 : 4) : 0;
            lx->unit->setalloc = md == MODE_FPC || np_eq(arg, "objfpc") ? 0 : 1;
            /* Free Pascal's Write in its modes; kept by a {$MODE DELPHI} under -M fpc ({$IFDEF FPC}) */
            lx->unit->fpcdialect = lx->unit->fpcdialect || md == MODE_FPC || np_eq(arg, "objfpc");
        }
    }
    else if (strcmp(name, "push") == 0 && lx->unit->npushed < 16)
    {
        int *sv = lx->unit->pushed[lx->unit->npushed++];
        sv[0] = lx->unit->shortstrings;
        sv[1] = lx->unit->iocheck;
        sv[2] = lx->unit->completebool;
        sv[3] = lx->unit->rangecheck;
        sv[4] = lx->unit->enumsize;
        sv[5] = lx->unit->setalloc;
        sv[6] = lx->unit->packrecords;
        sv[7] = lx->unit->scopedenums;
    }
    else if (strcmp(name, "pop") == 0 && lx->unit->npushed > 0)
    {
        int *sv = lx->unit->pushed[--lx->unit->npushed];
        lx->unit->shortstrings = sv[0];
        lx->unit->iocheck = sv[1];
        lx->unit->completebool = sv[2];
        lx->unit->rangecheck = sv[3];
        lx->unit->enumsize = sv[4];
        lx->unit->setalloc = sv[5];
        lx->unit->packrecords = sv[6];
        lx->unit->scopedenums = sv[7];
    }
    else if (strcmp(name, "booleval") == 0)
        lx->unit->completebool = np_eq(arg, "on");
    else if (strcmp(name, "rangechecks") == 0)
        lx->unit->rangecheck = np_eq(arg, "on");
    else if (strcmp(name, "z1") == 0 || strcmp(name, "z2") == 0 || strcmp(name, "z4") == 0)
        lx->unit->enumsize = name[1] == '1' ? 0 : name[1] - '0';
    else if (strcmp(name, "packenum") == 0 || strcmp(name, "minenumsize") == 0)
    {
        int z = atoi(arg);
        lx->unit->enumsize = z == 2 || z == 4 ? z : 0;
    }
    else if (strcmp(name, "packrecords") == 0 || strcmp(name, "align") == 0 || strcmp(name, "a1") == 0 || strcmp(name, "a2") == 0 ||
             strcmp(name, "a4") == 0 || strcmp(name, "a8") == 0 || strcmp(name, "a16") == 0)
    {
        /* {$PACKRECORDS 1|2|4|8|16|C|DEFAULT}, {$A n}, {$ALIGN n}: at most n bytes' alignment */
        int z = name[0] == 'a' && name[1] != 'l' ? atoi(name + 1) : atoi(arg);
        if (np_eq(arg, "on"))
            z = 0;
        else if (np_eq(arg, "off"))
            z = 1;
        lx->unit->packrecords = z == 1 || z == 2 || z == 4 || z == 8 || z == 16 ? z : 0;
    }
    else if (strcmp(name, "packset") == 0)
    {
        /* {$PACKSET 1|2|4|8|DEFAULT|NORMAL|FIXED}: Free Pascal's sets' sizes */
        int z = atoi(arg);
        lx->unit->setalloc = z == 1 || z == 2 || z == 4 || z == 8 ? z : 0;
    }
    else if (strcmp(name, "codepage") == 0)
        lx->unit->cp437 = np_eq(arg, "cp437");
    else if (strcmp(name, "error") == 0 || strcmp(name, "fatal") == 0 || strcmp(name, "stop") == 0 || strcmp(name, "warning") == 0 ||
             strcmp(name, "message") == 0)
    {
        /* {$ERROR text}, {$FATAL text}, {$STOP text}, {$WARNING text}, {$MESSAGE ERROR 'text'} ... */
        const char *a = arg;
        const char *kind = name;
        int k, m = 0;
        if (name[0] == 'm')
        {
            static const char *const kinds[] = {"error", "fatal", "stop", "warning", "warn", "hint", "note", "info"};
            kind = "info";
            for (k = 0; k < 8; k++)
            {
                size_t q = strlen(kinds[k]);
                size_t j = 0;
                while (j < q && tolower((unsigned char)a[j]) == kinds[k][j])
                    j++;
                if (j == q && (a[q] == ' ' || a[q] == '\''))
                {
                    kind = kinds[k];
                    a += q;
                    break;
                }
            }
        }
        while (*a == ' ')
            a++;
        m = (int)strlen(a);
        if (m > 1 && a[0] == '\'' && a[m - 1] == '\'')
        {
            a++;
            m -= 2;
        }
        if (kind[0] == 'w')
            np_warning(lx->np, pos, "%.*s", m, a);
        else if (kind[0] == 'e' || kind[0] == 'f' || kind[0] == 's')
        {
            np_error(lx->np, pos, "%.*s", m, a);
            if (kind[0] != 'e')
                lx->np->fatal = 1;
        }
    }
    else if (strcmp(name, "textblock") == 0)
        lx->unit->textblock = np_eq(arg, "lf") ? 1 : np_eq(arg, "cr") ? 2 : np_eq(arg, "crlf") ? 3 : 0;
    else if (strcmp(name, "scopedenums") == 0)
        lx->unit->scopedenums = np_eq(arg, "on");
    else if (strcmp(name, "reexport") == 0)
        lx->unit->reexport = np_eq(arg, "on");
    else if ((strcmp(name, "l") == 0 || strcmp(name, "link") == 0) && arg[0] != '\0' && arg[0] != '+' && arg[0] != '-')
    {
        /* {$L file.o}: an object file; an external routine named in it is its contents (emit.c,
           i_linked: Pure Pascal's resources in objects) */
        char *a = arg;
        size_t k;
        if (*a == '\'')
            a++;
        for (k = 0; a[k] && a[k] != '\'' && a[k] != ' '; k++)
            ;
        a[k] = '\0';
        vec_push(lx->np, &lx->unit->linkobjs, ar_strdup(lx->np, a));
    }
    else if (strcmp(name, "linklib") == 0 && arg[0] != '\0')
    {
        /* {$LINKLIB foo} or {$LINKLIB libfoo.a[, static]}: linked with (emit.c, i_linklib) */
        char *a = arg;
        size_t k;
        if (*a == '\'')
            a++;
        for (k = 0; a[k] && a[k] != '\'' && a[k] != ' ' && a[k] != ','; k++)
            ;
        a[k] = '\0';
        vec_push(lx->np, &lx->unit->linklibs, ar_strdup(lx->np, a));
    }
    else if (strcmp(name, "longstrings") == 0)
        lx->unit->shortstrings = np_eq(arg, "off");
    else if ((strcmp(name, "r") == 0 || strcmp(name, "resource") == 0) && m > 6 && np_eq(arg + m - 6, ".nform"))
        np_error(lx->np, pos, "forms are .xfm files now: {$R *.xfm}");
    else if ((strcmp(name, "r") == 0 || strcmp(name, "resource") == 0) && m > 4 && (np_eq(arg + m - 4, ".xfm") || np_eq(arg + m - 4, ".dfm")))
    {
        /* a form's .xfm (a .dfm's text is the same): forms.c binds it to the unit's form class */
        char *a = arg;
        if (*a == '\'')
        {
            size_t k;
            a++;
            for (k = 0; a[k] && a[k] != '\''; k++)
                ;
            a[k] = '\0';
        }
        if (lx->unit->isprogram)
            np_error(lx->np, pos, "a form's .xfm goes in its unit, not in the program");
        else if (lx->unit->nform != NULL)
            np_error(lx->np, pos, "a unit has one form: '%s' is its .xfm already", lx->unit->nform);
        else
        {
            lx->unit->nform = ar_strdup(lx->np, a);
            lx->unit->nformpos = pos;
        }
    }
    else if (strcmp(name, "r") == 0 || strcmp(name, "resource") == 0)
    {
        /* {$R x.res}, {$R 'x.res' 'x.rc'}: in the program, for FindResource, TResourceStream, LoadStr (res.c) */
        char *a = arg, *f[2] = {NULL, NULL};
        int nf = 0;
        while (*a != '\0' && nf < 2)
        {
            char q = *a == '\'' || *a == '"' ? *a++ : ' ', *e = a;
            size_t k;
            while (*e != '\0' && *e != q)
                e++;
            k = (size_t)(e - a);
            if ((k > 4 && np_eq(ar_strndup(lx->np, e - 4, 4), ".res")) || (k > 3 && np_eq(ar_strndup(lx->np, e - 3, 3), ".rc")) ||
                (k > 5 && np_eq(ar_strndup(lx->np, e - 5, 5), ".dres")))
                f[nf++] = ar_strndup(lx->np, a, k);
            a = *e != '\0' ? e + 1 : e;
            while (*a == ' ' || *a == '\t')
                a++;
        }
        if (nf > 0)
        {
            vec_push(lx->np, &lx->unit->resfiles, nf == 1 ? f[0] : ar_printf(lx->np, "%s\n%s", f[0], f[1]));
            lx->unit->respos = pos;
        }
    }
    /* the rest ($R+, $APPTYPE, $H with a word, ...) change nothing here */
}

/*---------------------------------------------------------------------------*/

/* After { or (*: a comment, maybe a directive; p is past the opening */
static void i_comment(Lexer *lx, int paren, Pos pos)
{
    Src *s = lx->src;
    const char *start = s->p;
    int directive = s->p < s->end && *s->p == '$';
    while (s->p < s->end)
    {
        if (paren ? (s->p[0] == '*' && s->p + 1 < s->end && s->p[1] == ')') : s->p[0] == '}')
            break;
        if (*s->p == '\n')
        {
            s->line++;
            s->linestart = s->p + 1;
        }
        s->p++;
    }
    if (s->p >= s->end)
    {
        np_error(lx->np, pos, "comment not closed");
        return;
    }
    if (directive)
        i_directive(lx, start + 1, (size_t)(s->p - start - 1), pos);
    s->p += paren ? 2 : 1;
}

/*---------------------------------------------------------------------------*/

/* ''' (or five, seven ... quotes) with nothing after it on its line: a text over several lines begins; how many quotes, or 0 */
static int i_textblock(const Src *s)
{
    const char *p = s->p;
    int n = 0;
    while (p < s->end && *p == '\'')
        p++, n++;
    if (n < 3 || n % 2 == 0)
        return 0;
    while (p < s->end && (*p == ' ' || *p == '\t' || *p == '\r'))
        p++;
    return p < s->end && *p == '\n' ? n : 0;
}

/* The line at p, is it the text's last: blanks, then its n quotes? The quotes' place, or NULL */
static const char *i_textblock_end(const char *p, const char *end, int n)
{
    int k = 0;
    while (p < end && (*p == ' ' || *p == '\t'))
        p++;
    while (p + k < end && p[k] == '\'')
        k++;
    return k == n ? p : NULL;
}

static const char *i_line_after(const char *p, const char *end)
{
    while (p < end && *p != '\n')
        p++;
    return p < end ? p + 1 : end;
}

/*---------------------------------------------------------------------------*/

static void i_skip_space(Lexer *lx)
{
    for (;;)
    {
        Src *s = lx->src;
        if (s->p >= s->end)
        {
            if (s->prev != NULL)
            {
                lx->src = s->prev;
                continue;
            }
            return;
        }
        if (*s->p == '\n')
        {
            s->p++;
            s->line++;
            s->linestart = s->p;
        }
        else if (*s->p == ' ' || *s->p == '\t' || *s->p == '\r' || *s->p == '\f' || *s->p == 26)
            s->p++;
        else if (*s->p == '{')
        {
            Pos pos = i_pos(lx);
            s->p++;
            i_comment(lx, 0, pos);
        }
        else if (*s->p == '(' && s->p + 1 < s->end && s->p[1] == '*')
        {
            Pos pos = i_pos(lx);
            s->p += 2;
            i_comment(lx, 1, pos);
        }
        else if (*s->p == '/' && s->p + 1 < s->end && s->p[1] == '/')
        {
            while (s->p < s->end && *s->p != '\n')
                s->p++;
        }
        else if (!i_active(lx))
        {
            /* skipped text: strings are passed over whole, so a brace inside one is no comment */
            int nq = *s->p == '\'' ? i_textblock(s) : 0;
            if (nq > 0)
            {
                const char *q = NULL;
                while (s->p < s->end && q == NULL)
                {
                    s->p = i_line_after(s->p, s->end);
                    s->line++;
                    s->linestart = s->p;
                    q = i_textblock_end(s->p, s->end, nq);
                }
                if (q != NULL)
                    s->p = q + nq;
            }
            else if (*s->p == '\'')
            {
                s->p++;
                while (s->p < s->end && *s->p != '\'' && *s->p != '\n')
                    s->p++;
                if (s->p < s->end && *s->p == '\'')
                    s->p++;
            }
            else
                s->p++;
        }
        else
            return;
    }
}

/*---------------------------------------------------------------------------*/

static int i_digit(int c, int base)
{
    int v;
    if (c >= '0' && c <= '9')
        v = c - '0';
    else if (c >= 'a' && c <= 'f')
        v = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F')
        v = c - 'A' + 10;
    else
        return -1;
    return v < base ? v : -1;
}

/*---------------------------------------------------------------------------*/

/* A string: 'text' parts, #n and ^C characters, joined */
/* A UTF-8 character at *p as code page 437's byte; *p moves past it. Below 256 the
 * character is its byte (Free Vision's sources went from code page 437 to UTF-8 as if
 * they were Latin-1: U+00C0 is the byte $C0, CP437's corner); above, CP437's own
 * characters (U+2514 is $C0 too); '?' when it has none */
static unsigned char i_cp437(const char **p, const char *end)
{
    static const unsigned short hi[128] = {
        0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
        0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x20A7, 0x0192,
        0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA, 0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
        0x2591, 0x2592, 0x2593, 0x2502, 0x2524, 0x2561, 0x2562, 0x2556, 0x2555, 0x2563, 0x2551, 0x2557, 0x255D, 0x255C, 0x255B, 0x2510,
        0x2514, 0x2534, 0x252C, 0x251C, 0x2500, 0x253C, 0x255E, 0x255F, 0x255A, 0x2554, 0x2569, 0x2566, 0x2560, 0x2550, 0x256C, 0x2567,
        0x2568, 0x2564, 0x2565, 0x2559, 0x2558, 0x2552, 0x2553, 0x256B, 0x256A, 0x2518, 0x250C, 0x2588, 0x2584, 0x258C, 0x2590, 0x2580,
        0x03B1, 0x00DF, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4, 0x03A6, 0x0398, 0x03A9, 0x03B4, 0x221E, 0x03C6, 0x03B5, 0x2229,
        0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248, 0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x25A0, 0x00A0};
    const unsigned char *q = (const unsigned char *)*p;
    unsigned int u = *q, n = 0, k;
    if (u >= 0xF0)
        u &= 0x07, n = 3;
    else if (u >= 0xE0)
        u &= 0x0F, n = 2;
    else if (u >= 0xC0)
        u &= 0x1F, n = 1;
    q++;
    for (k = 0; k < n && (const char *)q < end && (*q & 0xC0) == 0x80; k++, q++)
        u = (u << 6) | (*q & 0x3F);
    *p = (const char *)q;
    if (u < 256)
        return (unsigned char)u;
    for (k = 0; k < 128; k++)
    {
        if (hi[k] == u)
            return (unsigned char)(128 + k);
    }
    return '?';
}

/*---------------------------------------------------------------------------*/

/*
 * Delphi's text over several lines: its lines are those between ''' and the line that ends it, whose
 * blanks are taken off every line; no line end after the last one
 */
static void i_block_text(Lexer *lx, Buf *b, int nq, Pos pos)
{
    static const char *const ends[] = {NULL, "\n", "\r", "\r\n"};
    Src *s = lx->src;
    const char *first = i_line_after(s->p, s->end), *p = first, *q = NULL, *eol = ends[lx->unit != NULL ? lx->unit->textblock : 0];
    size_t ind;
    if (eol == NULL)
        eol = i_defined(lx, "WINDOWS") || i_defined(lx, "MSWINDOWS") ? "\r\n" : "\n";
    while (p < s->end && (q = i_textblock_end(p, s->end, nq)) == NULL)
        p = i_line_after(p, s->end);
    if (q == NULL)
    {
        np_error(lx->np, pos, "the text over several lines is not closed: its quotes alone at a line's start");
        s->p = s->end;
        return;
    }
    ind = (size_t)(q - p);
    for (p = first; p < q - ind;)
    {
        const char *next = i_line_after(p, s->end), *e = next;
        size_t k = 0;
        s->line++;
        s->linestart = p;
        while (e > p && (e[-1] == '\n' || e[-1] == '\r'))
            e--;
        while (k < ind && p + k < e && p[k] == (q - ind)[k])
            k++;
        if (k < ind)
        {
            /* (a line of blanks may be shorter) */
            const char *z = p + k;
            while (z < e && (*z == ' ' || *z == '\t'))
                z++;
            if (z < e)
            {
                Pos at = pos;
                at.line = s->line;
                np_error(lx->np, at, "this line of the text begins before the quotes that close it");
            }
            k = (size_t)(e - p);
        }
        if (p != first)
            buf_add(b, eol);
        buf_addn(b, p + k, (size_t)(e - p) - k);
        p = next;
    }
    s->line++;
    s->linestart = q - ind;
    s->p = q + nq;
}

/*---------------------------------------------------------------------------*/

static void i_string(Lexer *lx, Token *t)
{
    Src *s = lx->src;
    Buf b = {0};
    for (;;)
    {
        int nq = s->p < s->end && *s->p == '\'' ? i_textblock(s) : 0;
        if (nq > 0)
            i_block_text(lx, &b, nq, i_pos(lx));
        else if (s->p < s->end && *s->p == '\'')
        {
            s->p++;
            for (;;)
            {
                if (s->p >= s->end || *s->p == '\n')
                {
                    np_error(lx->np, t->pos, "string not closed at the end of the line");
                    break;
                }
                if (*s->p == '\'')
                {
                    if (s->p + 1 < s->end && s->p[1] == '\'')
                    {
                        buf_addn(&b, "'", 1);
                        s->p += 2;
                        continue;
                    }
                    s->p++;
                    break;
                }
                if (lx->unit != NULL && lx->unit->cp437 && (unsigned char)*s->p >= 0x80)
                {
                    /* {$CODEPAGE CP437}: the character's byte in code page 437 (Free Vision's frames) */
                    char c = (char)i_cp437(&s->p, s->end);
                    buf_addn(&b, &c, 1);
                    continue;
                }
                buf_addn(&b, s->p, 1);
                s->p++;
            }
        }
        else if (s->p < s->end && *s->p == '#')
        {
            int64_t v = 0;
            s->p++;
            if (s->p < s->end && *s->p == '$')
            {
                s->p++;
                while (s->p < s->end && i_digit(*s->p, 16) >= 0)
                    v = v * 16 + i_digit(*s->p++, 16);
            }
            else
            {
                while (s->p < s->end && isdigit((unsigned char)*s->p))
                    v = v * 10 + (*s->p++ - '0');
            }
            if (v < 256)
            {
                char c = (char)v;
                buf_addn(&b, &c, 1);
            }
            else
            {
                /* #nnnn above 255: the character in UTF-8 */
                char u[4];
                int n;
                if (v < 0x800)
                {
                    u[0] = (char)(0xC0 | (v >> 6));
                    u[1] = (char)(0x80 | (v & 0x3F));
                    n = 2;
                }
                else if (v < 0x10000)
                {
                    u[0] = (char)(0xE0 | (v >> 12));
                    u[1] = (char)(0x80 | ((v >> 6) & 0x3F));
                    u[2] = (char)(0x80 | (v & 0x3F));
                    n = 3;
                }
                else
                {
                    u[0] = (char)(0xF0 | (v >> 18));
                    u[1] = (char)(0x80 | ((v >> 12) & 0x3F));
                    u[2] = (char)(0x80 | ((v >> 6) & 0x3F));
                    u[3] = (char)(0x80 | (v & 0x3F));
                    n = 4;
                }
                buf_addn(&b, u, (size_t)n);
            }
        }
        else if (s->p + 1 < s->end && *s->p == '^' && isalpha((unsigned char)s->p[1]))
        {
            char c = (char)(toupper((unsigned char)s->p[1]) - '@');
            buf_addn(&b, &c, 1);
            s->p += 2;
        }
        else
            break;
    }
    t->k = TK_STR;
    t->slen = (int)b.len;
    t->str = ar_strndup(lx->np, b.p ? b.p : "", b.len);
    buf_free(&b);
}

/*---------------------------------------------------------------------------*/

static void i_token(Lexer *lx, Token *t, Tok prev)
{
    Src *s;
    const char *p;
    memset(t, 0, sizeof(*t));
    i_skip_space(lx);
    s = lx->src;
    t->pos = i_pos(lx);
    t->at = s->p;
    if (s->p >= s->end)
    {
        t->k = TK_EOF;
        return;
    }
    p = s->p;
    /* ST Pascal and Personal Pascal: & is and, | is or */
    if ((*p == '&' || *p == '|') && MODE_ST(lx->unit != NULL ? lx->unit->mode : lx->np->mode))
    {
        s->p++;
        t->k = *p == '&' ? KW_AND : KW_OR;
        return;
    }
    if (isalpha((unsigned char)*p) || *p == '_' || (*p == '&' && p + 1 < s->end && isalpha((unsigned char)p[1])))
    {
        const char *start;
        int escaped = *p == '&';
        if (escaped)
            p++;
        start = p;
        while (p < s->end && (isalnum((unsigned char)*p) || *p == '_'))
            p++;
        s->p = p;
        t->text = ar_strndup(lx->np, start, (size_t)(p - start));
        t->key = np_lower(lx->np, t->text);
        /* (after a dot a word of the language is a member: TParallel.For) */
        t->k = escaped || prev == TK_DOT ? TK_ID : i_keyword(lx, t->key);
        return;
    }
    if (isdigit((unsigned char)*p) || (*p == '$' && p + 1 < s->end && i_digit(p[1], 16) >= 0) || (*p == '%' && p + 1 < s->end && (p[1] == '0' || p[1] == '1')) ||
        (*p == '&' && p + 1 < s->end && p[1] >= '0' && p[1] <= '7'))
    {
        int base = 10;
        uint64_t v = 0;
        if (*p == '$')
            base = 16, p++;
        else if (*p == '%')
            base = 2, p++;
        else if (*p == '&')
            base = 8, p++;
        while (p < s->end && (i_digit(*p, base) >= 0 || *p == '_'))
        {
            if (*p != '_')
                v = v * (uint64_t)base + (uint64_t)i_digit(*p, base);
            p++;
        }
        /* a real: digits '.' digits, or an exponent; not 1..2 */
        /* Free Pascal's 1. and 2.e10 (no digits after the point) too */
        if (base == 10 && p < s->end && ((*p == '.' && p + 1 < s->end && isdigit((unsigned char)p[1])) || *p == 'e' || *p == 'E' ||
                                         (*p == '.' && (p + 1 >= s->end || (p[1] != '.' && p[1] != '_' && !isalnum((unsigned char)p[1])))) ||
                                         (*p == '.' && p + 2 < s->end && (p[1] == 'e' || p[1] == 'E') &&
                                          (isdigit((unsigned char)p[2]) || p[2] == '+' || p[2] == '-'))))
        {
            char tmp[128];
            size_t n;
            const char *q = p;
            if (*q == '.')
            {
                q++;
                while (q < s->end && (isdigit((unsigned char)*q) || (*q == '_' && q + 1 < s->end && (isdigit((unsigned char)q[1]) || q[1] == '_'))))
                    q++;
            }
            if (q < s->end && (*q == 'e' || *q == 'E'))
            {
                const char *r = q + 1;
                if (r < s->end && (*r == '+' || *r == '-'))
                    r++;
                if (r < s->end && isdigit((unsigned char)*r))
                {
                    q = r;
                    while (q < s->end && isdigit((unsigned char)*q))
                        q++;
                }
            }
            /* (1_000.5: without the underscores) */
            for (n = 0, p = s->p; p < q && n < sizeof(tmp) - 1; p++)
            {
                if (*p != '_')
                    tmp[n++] = *p;
            }
            tmp[n] = '\0';
            t->k = TK_REAL;
            t->rval = strtod(tmp, NULL);
            s->p = q;
            return;
        }
        s->p = p;
        t->k = TK_INT;
        t->ival = (int64_t)v;
        t->ubig = base == 10 && v > (uint64_t)INT64_MAX;
        return;
    }
    if (*p == '\'' || *p == '#')
    {
        i_string(lx, t);
        return;
    }
    /* ^M: a character where a value goes, else a pointer's ^ */
    if (*p == '^' && p + 1 < s->end && isalpha((unsigned char)p[1]) && (p + 2 >= s->end || !isalnum((unsigned char)p[2]) || p[2] == '\'') &&
        (prev == TK_ASSIGN || prev == TK_COMMA || prev == TK_LPAREN || prev == TK_PLUS || prev == TK_STR || (p + 2 < s->end && (p[2] == '\'' || p[2] == '#' || p[2] == '^'))))
    {
        i_string(lx, t);
        return;
    }
    s->p++;
    switch (*p)
    {
    case '+':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_PLUSEQ;
        else
            t->k = TK_PLUS;
        return;
    case '-':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_MINUSEQ;
        else
            t->k = TK_MINUS;
        return;
    /* Free Pascal's C operators: += -= *= /= (statements) and << >> (shl, shr) */
    case '*':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_STAREQ;
        else
            t->k = TK_STAR;
        return;
    case '/':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_SLASHEQ;
        else
            t->k = TK_SLASH;
        return;
    case '=':
        t->k = TK_EQ;
        return;
    case '<':
        if (s->p < s->end && *s->p == '>')
            s->p++, t->k = TK_NE;
        else if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_LE;
        else if (s->p < s->end && *s->p == '<')
            s->p++, t->k = KW_SHL;
        else
            t->k = TK_LT;
        return;
    case '>':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_GE;
        else if (s->p < s->end && *s->p == '>')
            s->p++, t->k = KW_SHR;
        else
            t->k = TK_GT;
        return;
    case '(':
        /* (. .) are [ ] in ISO Pascal */
        if (s->p < s->end && *s->p == '.')
            s->p++, t->k = TK_LBRACK;
        else
            t->k = TK_LPAREN;
        return;
    case ')':
        t->k = TK_RPAREN;
        return;
    case '[':
        t->k = TK_LBRACK;
        return;
    case ']':
        t->k = TK_RBRACK;
        return;
    case ',':
        t->k = TK_COMMA;
        return;
    case ';':
        t->k = TK_SEMI;
        return;
    case ':':
        if (s->p < s->end && *s->p == '=')
            s->p++, t->k = TK_ASSIGN;
        else
            t->k = TK_COLON;
        return;
    case '.':
        if (s->p < s->end && *s->p == '.')
            s->p++, t->k = TK_DOTDOT;
        else if (s->p < s->end && *s->p == ')')
            s->p++, t->k = TK_RBRACK;
        else
            t->k = TK_DOT;
        return;
    case '^':
        t->k = TK_CARET;
        return;
    case '@':
        t->k = TK_AT;
        return;
    default:
        break;
    }
    np_error(lx->np, t->pos, "unexpected character '%c' (%d)", *p >= 32 && *p < 127 ? *p : '?', (unsigned char)*p);
    i_token(lx, t, prev);
}

/*---------------------------------------------------------------------------*/

void lex_open(Lexer *lx, NPascal *np, Unit *u, const char *path, const char *text, size_t size)
{
    Src *s = ar_alloc(np, sizeof(Src));
    memset(lx, 0, sizeof(*lx));
    lx->np = np;
    lx->unit = u;
    s->path = path;
    s->text = text;
    s->p = text;
    s->end = text + size;
    s->line = 1;
    s->linestart = text;
    /* a UTF-8 byte order mark */
    if (size >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF)
        s->p += 3, s->linestart += 3;
    lx->src = s;
    lex_next(lx);
}

/*---------------------------------------------------------------------------*/

void lex_next(Lexer *lx)
{
    Tok prev = lx->tok.k;
    if (lx->havepeek)
    {
        lx->tok = lx->peek;
        lx->havepeek = 0;
        return;
    }
    i_token(lx, &lx->tok, prev);
}

/*---------------------------------------------------------------------------*/

Token *lex_peek(Lexer *lx)
{
    if (!lx->havepeek)
    {
        i_token(lx, &lx->peek, lx->tok.k);
        lx->havepeek = 1;
    }
    return &lx->peek;
}

/*---------------------------------------------------------------------------*/

int lex_dots(Lexer *lx, const char **start, const char **ends, int max)
{
    const char *p = lx->src->p, *end = lx->src->end;
    int n = 0;
    if (lx->tok.k != TK_ID || lex_peek(lx)->k != TK_DOT)
        return 0;
    p = lx->src->p;
    *start = p;
    while (n < max && p < end && (isalpha((unsigned char)*p) || *p == '_'))
    {
        while (p < end && (isalnum((unsigned char)*p) || *p == '_'))
            p++;
        ends[n++] = p;
        if (p >= end || *p != '.')
            break;
        p++;
    }
    return n;
}

/*---------------------------------------------------------------------------*/

void lex_rename(Lexer *lx, const char *text, const char *at)
{
    lx->tok.text = ar_strdup(lx->np, text);
    lx->tok.key = np_lower(lx->np, text);
    lx->src->p = at;
    lx->havepeek = 0;
}

/*---------------------------------------------------------------------------*/

void lex_open_range(Lexer *lx, NPascal *np, Unit *u, const char *path, const char *start, const char *end, int line, const char *linestart)
{
    Src *s = ar_alloc(np, sizeof(Src));
    memset(lx, 0, sizeof(*lx));
    lx->np = np;
    lx->unit = u;
    s->path = path;
    s->text = start;
    s->p = start;
    s->end = end;
    s->line = line;
    s->linestart = linestart;
    lx->src = s;
    lex_next(lx);
}
