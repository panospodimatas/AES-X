/*
 * AES-X
 * res.c: {$R file.res}, {$R file.rc} -- a unit's resources, its data put in its C as a table (nprt's npres.c finds
 * them there on every system). A .res is a resource compiler's (32-bit: brcc32's, windres's, rc's). An .rc is read here:
 * NAME TYPE "file" and NAME TYPE BEGIN data END (RCDATA, a type of one's own, BITMAP, ICON, CURSOR ...), STRINGTABLE,
 * #define with a number, #include, LANGUAGE; menus, dialogs, a version are passed over with a warning.
 */

#include "np.inl"
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
    char *type, *name;      /* NULL: its number */
    int typenum, namenum;
    unsigned lang;
    uint8_t *data;
    size_t size;
} Res;

typedef struct
{
    NPascal *np;
    Pos pos;
    Res *p;
    int n, cap;
    unsigned lang;
    int icons;              /* the numbers given to icons' and cursors' pictures */
    struct { int id; uint8_t *text; size_t n; } *str;   /* string tables' */
    int nstr, capstr;
    Vec names, values;      /* #define's */
    int depth;
    int warned;
} RC;

enum { R_CURSOR = 1, R_BITMAP, R_ICON, R_MENU, R_DIALOG, R_STRING, R_FONTDIR, R_FONT, R_ACCELERATOR, R_RCDATA, R_MESSAGETABLE,
       R_GROUP_CURSOR, R_GROUP_ICON = 14, R_VERSION = 16, R_ANICURSOR = 21, R_ANIICON, R_HTML, R_MANIFEST };

static unsigned i_w(const uint8_t *d) { return d[0] | (unsigned)d[1] << 8; }
static uint32_t i_l(const uint8_t *d) { return i_w(d) | (uint32_t)i_w(d + 2) << 16; }

static Res *i_add(RC *rc, const char *type, int typenum, const char *name, int namenum, const void *data, size_t size)
{
    Res *r;
    char *q;
    if (rc->n == rc->cap)
    {
        Res *p = ar_alloc(rc->np, (size_t)(rc->cap * 2 + 16) * sizeof(Res));
        if (rc->n > 0)
            memcpy(p, rc->p, (size_t)rc->n * sizeof(Res));
        rc->p = p;
        rc->cap = rc->cap * 2 + 16;
    }
    r = &rc->p[rc->n++];
    memset(r, 0, sizeof(*r));
    r->type = type != NULL ? ar_strdup(rc->np, type) : NULL;
    r->name = name != NULL ? ar_strdup(rc->np, name) : NULL;
    for (q = r->type; q != NULL && *q; q++)
        *q = (char)toupper((unsigned char)*q);
    for (q = r->name; q != NULL && *q; q++)
        *q = (char)toupper((unsigned char)*q);
    r->typenum = typenum;
    r->namenum = namenum;
    r->lang = rc->lang;
    r->size = size;
    r->data = ar_alloc(rc->np, size + 1);
    if (size > 0)
        memcpy(r->data, data, size);
    return r;
}

static uint8_t *i_file(NPascal *np, const char *path, size_t *size)
{
    FILE *fp = fopen(path, "rb");
    uint8_t *d;
    long n;
    if (fp == NULL)
        return NULL;
    fseek(fp, 0, SEEK_END);
    n = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    d = ar_alloc(np, (size_t)(n > 0 ? n : 0) + 1);
    *size = n > 0 ? fread(d, 1, (size_t)n, fp) : 0;
    d[*size] = '\0';
    fclose(fp);
    return d;
}

static const char *i_dirof(NPascal *np, const char *path)
{
    const char *c, *slash = NULL;
    for (c = path; *c != '\0'; c++)
        if (*c == '/' || *c == '\\')
            slash = c;
    return slash != NULL ? ar_strndup(np, path, (size_t)(slash - path + 1)) : "";
}

/* a file named in a script or a directive: beside it, then in the search folders */
static uint8_t *i_open(NPascal *np, const char *dir, const char *name, size_t *size, char **found)
{
    int i;
    char *p, *q;
    uint8_t *d;
    char *nm = ar_strdup(np, name);
    for (q = nm; *q; q++)
        if (*q == '\\')
            *q = '/';
    if (nm[0] == '/' || (isalpha((unsigned char)nm[0]) && nm[1] == ':'))
        dir = "";
    for (i = -1; i < np->dirs.n + np->tpdirs.n; i++)
    {
        p = i < 0 ? ar_printf(np, "%s%s", dir, nm) : ar_printf(np, "%s/%s", (const char *)(i < np->dirs.n ? np->dirs.p[i] : np->tpdirs.p[i - np->dirs.n]), nm);
        d = i_file(np, p, size);
        if (d != NULL)
        {
            if (found != NULL)
                *found = p;
            return d;
        }
    }
    return NULL;
}

/* ---- .res ------------------------------------------------------------------------------------------------------- */

/* a type's or a name's: FFFF and its number, or its text; the bytes it took, 0 it is not one */
static size_t i_resname(RC *rc, const uint8_t *d, size_t left, char **text, int *num)
{
    size_t n = 0;
    Buf b = {0};
    *text = NULL;
    *num = 0;
    if (left >= 4 && i_w(d) == 0xFFFF)
    {
        *num = (int)i_w(d + 2);
        return 4;
    }
    for (;;)
    {
        unsigned c;
        if (n + 2 > left)
            return 0;
        c = i_w(d + n);
        n += 2;
        if (c == 0)
            break;
        if (c < 0x80)
            buf_printf(&b, "%c", (char)c);
        else if (c < 0x800)
            buf_printf(&b, "%c%c", (char)(0xC0 | c >> 6), (char)(0x80 | (c & 63)));
        else
            buf_printf(&b, "%c%c%c", (char)(0xE0 | c >> 12), (char)(0x80 | (c >> 6 & 63)), (char)(0x80 | (c & 63)));
    }
    *text = ar_strdup(rc->np, b.p != NULL ? b.p : "");
    buf_free(&b);
    return n;
}

static int i_res(RC *rc, const uint8_t *d, size_t size)
{
    size_t at = 0;
    if (size < 32 || i_l(d) != 0 || i_l(d + 4) != 32)
        return 0;
    while (at + 32 <= size)
    {
        uint32_t n = i_l(d + at), head = i_l(d + at + 4);
        size_t k = at + 8, one;
        char *type, *name;
        int tn, nn;
        if (head < 32 || head > size - at || n > size - at - head)
            return 0;
        if ((one = i_resname(rc, d + k, at + head - k, &type, &tn)) == 0)
            return 0;
        k += one;
        if ((one = i_resname(rc, d + k, at + head - k, &name, &nn)) == 0)
            return 0;
        if (n > 0 && (type != NULL || tn != 0))
            i_add(rc, type, tn, name, nn, d + at + head, n)->lang = i_w(d + at + head - 10);
        at = (at + head + n + 3) & ~(size_t)3;
    }
    return 1;
}

/* ---- .rc -------------------------------------------------------------------------------------------------------- */

enum { K_END, K_WORD, K_NUMBER, K_STRING, K_SIGN };

typedef struct
{
    const char *p;          /* the script from here */
    const char *dir;
    int line;
    int k;                  /* the token: its kind, its text (a string's bytes), its number */
    char *s;
    size_t n;
    int wide;               /* L"..." */
    int longnum;            /* 123L */
    long v;
} Scan;

static void i_warn(RC *rc, const char *fmt, const char *what)
{
    np_warning(rc->np, rc->pos, fmt, what);
}

static void i_rc(RC *rc, const char *text, const char *dir);

/* a #define's value: numbers and names of others with + - | between them, in parentheses or not; 0 it is no number */
static int i_value(RC *rc, const char **at, long *v)
{
    const char *p = *at;
    char op = '+';
    *v = 0;
    for (;;)
    {
        long x = 0;
        p += strspn(p, " \t");
        if (*p == '(')
        {
            p++;
            if (!i_value(rc, &p, &x) || *p != ')')
                return 0;
            p++;
        }
        else if (isdigit((unsigned char)*p) || (*p == '-' && isdigit((unsigned char)p[1])))
        {
            char *e;
            x = strtol(p, &e, 0);
            p = e + strspn(e, "uUlL");
        }
        else
        {
            size_t n = strspn(p, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_");
            int i;
            for (i = rc->names.n - 1; i >= 0; i--)
                if (strlen((const char *)rc->names.p[i]) == n && strncmp((const char *)rc->names.p[i], p, n) == 0)
                    break;
            if (n == 0 || i < 0)
                return 0;
            x = *(long *)rc->values.p[i];
            p += n;
        }
        *v = op == '-' ? *v - x : op == '|' ? (*v | x) : *v + x;
        p += strspn(p, " \t");
        if (*p != '+' && *p != '-' && *p != '|')
            break;
        op = *p++;
    }
    *at = p;
    return 1;
}

/* #define NAME 123, #include "file"; the others are passed over */
static const char *i_hash(RC *rc, const char *p, const char *dir)
{
    const char *e = p + strcspn(p, "\r\n");
    char *line = ar_strndup(rc->np, p, (size_t)(e - p)), a[128] = "";
    char *q = line + 1;
    int at = 0;
    while (*q == ' ' || *q == '\t')
        q++;
    if (strncmp(q, "define", 6) == 0 && sscanf(q + 6, " %127[A-Za-z0-9_]%n", a, &at) == 1)
    {
        long *v = ar_alloc(rc->np, sizeof(long));
        const char *t = q + 6 + at;
        if (i_value(rc, &t, v))
        {
            vec_push(rc->np, &rc->names, ar_strdup(rc->np, a));
            vec_push(rc->np, &rc->values, v);
        }
    }
    else if (strncmp(q, "include", 7) == 0 && sscanf(q + 7, " \"%127[^\"]\"", a) == 1 && rc->depth < 8)
    {
        size_t n;
        char *found;
        uint8_t *d = i_open(rc->np, dir, a, &n, &found);
        rc->depth++;
        if (d != NULL && strlen(a) > 2 && np_eq(a + strlen(a) - 2, ".h"))
        {
            /* a C header: its #define's alone */
            const char *l = (const char *)d;
            while (*l != '\0')
            {
                if (*l == '#')
                    l = i_hash(rc, l, i_dirof(rc->np, found));
                l += strcspn(l, "\n");
                l += *l == '\n';
            }
        }
        else if (d != NULL)
            i_rc(rc, (const char *)d, i_dirof(rc->np, found));
        rc->depth--;
    }
    return e;
}

static void i_next(RC *rc, Scan *s)
{
    const char *p = s->p;
    int start = p[-1] == '\n' || p[-1] == '\0';
    s->wide = 0;
    s->longnum = 0;
    for (;;)
    {
        while (isspace((unsigned char)*p))
        {
            if (*p == '\n')
                start = 1;
            p++;
        }
        if (*p == '#' && start)
            p = i_hash(rc, p, s->dir);
        else if (p[0] == '/' && p[1] == '/')
            p += strcspn(p, "\n");
        else if (p[0] == '/' && p[1] == '*')
        {
            const char *e = strstr(p + 2, "*/");
            p = e != NULL ? e + 2 : p + strlen(p);
        }
        else
            break;
    }
    if (*p == '\0')
        s->k = K_END;
    else if (*p == '"' || ((*p == 'L' || *p == 'l') && p[1] == '"'))
    {
        Buf b = {0};
        s->wide = *p != '"';
        p += s->wide ? 2 : 1;
        while (*p != '\0')
        {
            char c = *p++;
            if (c == '"')
            {
                if (*p != '"')
                    break;
                p++;
            }
            else if (c == '\\' && *p != '\0')
            {
                c = *p++;
                if (c == 'n')
                    c = '\n';
                else if (c == 'r')
                    c = '\r';
                else if (c == 't')
                    c = '\t';
                else if (c == 'x')
                {
                    char hex[3] = {0};
                    int k;
                    for (k = 0; k < 2 && isxdigit((unsigned char)*p); k++)
                        hex[k] = *p++;
                    c = (char)strtol(hex, NULL, 16);
                }
                else if (c >= '0' && c <= '7')
                {
                    int v = c - '0', k;
                    for (k = 0; k < 2 && *p >= '0' && *p <= '7'; k++)
                        v = v * 8 + *p++ - '0';
                    c = (char)v;
                }
                else if (c != '\\' && c != '"')
                    buf_addn(&b, "\\", 1);          /* (a path written with single ones) */
            }
            buf_addn(&b, &c, 1);
        }
        s->k = K_STRING;
        s->n = b.len;
        s->s = ar_alloc(rc->np, b.len + 1);
        if (b.len > 0)
            memcpy(s->s, b.p, b.len);
        s->s[b.len] = '\0';
        buf_free(&b);
    }
    else if (isdigit((unsigned char)*p) || (*p == '-' && isdigit((unsigned char)p[1])))
    {
        char *e;
        s->v = strtol(p, &e, 0);
        s->s = ar_strndup(rc->np, p, (size_t)(e - p));
        if (*e == 'L' || *e == 'l')
            s->longnum = 1, e++;
        s->k = K_NUMBER;
        p = e;
    }
    else if (strchr(",{}()|+=", *p) != NULL)
    {
        s->k = K_SIGN;
        s->s = ar_strndup(rc->np, p++, 1);
    }
    else
    {
        size_t n = strcspn(p, " \t\r\n,{}()|+=\"");
        int i;
        if (n == 0)
            n = 1;
        s->k = K_WORD;
        s->s = ar_strndup(rc->np, p, n);
        p += n;
        for (i = rc->names.n - 1; i >= 0; i--)
            if (strcmp((const char *)rc->names.p[i], s->s) == 0)
            {
                s->k = K_NUMBER;
                s->v = *(long *)rc->values.p[i];
                break;
            }
    }
    s->p = p;
}

static int i_is(const Scan *s, const char *word)
{
    return (s->k == K_WORD || s->k == K_SIGN) && np_eq(s->s, word);
}

static int i_begins(const Scan *s) { return i_is(s, "BEGIN") || i_is(s, "{"); }
static int i_ends(const Scan *s) { return i_is(s, "END") || i_is(s, "}"); }

/* from its BEGIN to its END, those in it too */
static void i_passblock(RC *rc, Scan *s)
{
    int depth = 0;
    do
    {
        if (i_begins(s))
            depth++;
        else if (i_ends(s))
            depth--;
        if (s->k == K_END)
            return;
        i_next(rc, s);
    } while (depth > 0);
}

/* UTF-8 (a byte that is none: Latin-1's) as UTF-16 */
static void i_utf16(Buf *b, const char *s, size_t n)
{
    size_t i = 0;
    while (i < n)
    {
        uint32_t c = (uint8_t)s[i++];
        int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC2 ? 1 : 0, k;
        char w[4];
        for (k = 0; k < more && i + (size_t)k < n && ((uint8_t)s[i + (size_t)k] & 0xC0) == 0x80; k++)
            ;
        if (more > 0 && k == more)
        {
            c &= 0x3Fu >> more;
            while (k-- > 0)
                c = c << 6 | ((uint8_t)s[i++] & 0x3F);
        }
        if (c >= 0x10000)
        {
            uint32_t h = 0xD800 + ((c - 0x10000) >> 10);
            w[0] = (char)h, w[1] = (char)(h >> 8);
            buf_addn(b, w, 2);
            c = 0xDC00 + ((c - 0x10000) & 0x3FF);
        }
        w[0] = (char)c, w[1] = (char)(c >> 8);
        buf_addn(b, w, 2);
    }
}

static void i_strings(RC *rc, Scan *s)
{
    while (s->k != K_END && !i_begins(s))
        i_next(rc, s);
    i_next(rc, s);
    while (s->k != K_END && !i_ends(s))
    {
        int id = s->k == K_NUMBER ? (int)(s->v & 65535) : -1;
        i_next(rc, s);
        if (i_is(s, ","))
            i_next(rc, s);
        if (id < 0 || s->k != K_STRING)
        {
            i_warn(rc, "a string table's line is not a number and a text: '%s'", s->s != NULL ? s->s : "");
            continue;
        }
        if (rc->nstr == rc->capstr)
        {
            void *p = ar_alloc(rc->np, (size_t)(rc->capstr * 2 + 32) * sizeof(*rc->str));
            if (rc->nstr > 0)
                memcpy(p, rc->str, (size_t)rc->nstr * sizeof(*rc->str));
            rc->str = p;
            rc->capstr = rc->capstr * 2 + 32;
        }
        {
            Buf b = {0};
            i_utf16(&b, s->s, s->n);
            rc->str[rc->nstr].id = id;
            rc->str[rc->nstr].n = b.len;
            rc->str[rc->nstr].text = ar_alloc(rc->np, b.len + 1);
            if (b.len > 0)
                memcpy(rc->str[rc->nstr].text, b.p, b.len);
            rc->nstr++;
            buf_free(&b);
        }
        i_next(rc, s);
    }
    i_next(rc, s);
}

/* the string tables' texts, in Windows's blocks of 16 */
static void i_stringblocks(RC *rc)
{
    int i, j, k;
    for (i = 0; i < rc->nstr; i++)
    {
        int block = rc->str[i].id / 16;
        Buf b = {0};
        for (j = 0; j < i && rc->str[j].id / 16 != block; j++)
            ;
        if (j < i)
            continue;
        for (k = 0; k < 16; k++)
        {
            char w[2] = {0, 0};
            int at = -1;
            for (j = 0; j < rc->nstr; j++)
                if (rc->str[j].id == block * 16 + k)
                    at = j;
            if (at >= 0)
                w[0] = (char)(rc->str[at].n / 2), w[1] = (char)(rc->str[at].n / 2 >> 8);
            buf_addn(&b, w, 2);
            if (at >= 0)
                buf_addn(&b, (const char *)rc->str[at].text, rc->str[at].n);
        }
        i_add(rc, NULL, R_STRING, NULL, block + 1, b.p, b.len);
        buf_free(&b);
    }
    rc->nstr = 0;
}

/* an .ico's, a .cur's: each picture a resource, and the group that lists them */
static int i_group(RC *rc, int cursor, const char *name, int num, const uint8_t *d, size_t size)
{
    int n, i;
    Buf g = {0};
    if (size < 6 || i_w(d) != 0 || i_w(d + 2) != (cursor ? 2u : 1u) || size < 6 + 16 * (size_t)(n = (int)i_w(d + 4)))
        return 0;
    buf_addn(&g, (const char *)d, 6);
    for (i = 0; i < n; i++)
    {
        const uint8_t *e = d + 6 + 16 * i;
        uint32_t len = i_l(e + 8), at = i_l(e + 12);
        uint8_t o[14];
        Buf pic = {0};
        if (at > size || len > size - at)
        {
            buf_free(&g);
            return 0;
        }
        if (cursor)
        {
            /* its size in words (a height of both masks), then the place that points before the picture */
            o[0] = e[0], o[1] = 0, o[2] = (uint8_t)(e[1] * 2), o[3] = (uint8_t)(e[1] >> 7);
            o[4] = 1, o[5] = 0, o[6] = len >= 16 ? d[at + 14] : 1, o[7] = 0;
            buf_addn(&pic, (const char *)e + 4, 4);
        }
        else
            memcpy(o, e, 8);
        buf_addn(&pic, (const char *)d + at, len);
        o[8] = (uint8_t)pic.len, o[9] = (uint8_t)(pic.len >> 8), o[10] = (uint8_t)(pic.len >> 16), o[11] = (uint8_t)(pic.len >> 24);
        rc->icons++;
        o[12] = (uint8_t)rc->icons, o[13] = (uint8_t)(rc->icons >> 8);
        buf_addn(&g, (const char *)o, 14);
        i_add(rc, NULL, cursor ? R_CURSOR : R_ICON, NULL, rc->icons, pic.p, pic.len);
        buf_free(&pic);
    }
    i_add(rc, NULL, cursor ? R_GROUP_CURSOR : R_GROUP_ICON, name, num, g.p, g.len);
    buf_free(&g);
    return 1;
}

static void i_rc(RC *rc, const char *text, const char *dir)
{
    static const struct { const char *word; int num; } types[] = {
        {"RCDATA", R_RCDATA}, {"BITMAP", R_BITMAP}, {"ICON", R_ICON}, {"CURSOR", R_CURSOR}, {"FONT", R_FONT}, {"HTML", R_HTML},
        {"ANICURSOR", R_ANICURSOR}, {"ANIICON", R_ANIICON}, {"MESSAGETABLE", R_MESSAGETABLE}, {"RT_MANIFEST", R_MANIFEST},
        {"RT_RCDATA", R_RCDATA}, {"RT_HTML", R_HTML}, {"RT_BITMAP", R_BITMAP},
        {"MENU", -1}, {"MENUEX", -1}, {"DIALOG", -1}, {"DIALOGEX", -1}, {"ACCELERATORS", -1}, {"VERSIONINFO", -1}};
    Scan s;
    char *own = ar_alloc(rc->np, strlen(text) + 2);     /* (a byte before it: i_next looks back) */
    own[0] = '\n';
    strcpy(own + 1, text);
    memset(&s, 0, sizeof(s));
    s.dir = dir;
    s.p = own + 1;
    if (strncmp(s.p, "\xEF\xBB\xBF", 3) == 0)
    {
        s.p += 3;
        own[3] = '\n';
    }
    i_next(rc, &s);
    while (s.k != K_END)
    {
        char *name, *type = NULL;
        int num = 0, tn = 0, i;
        if (i_is(&s, "STRINGTABLE"))
        {
            i_strings(rc, &s);
            continue;
        }
        if (i_is(&s, "LANGUAGE"))
        {
            long a = 0, b = 0;
            i_next(rc, &s);
            if (s.k == K_NUMBER)
                a = s.v;
            i_next(rc, &s);
            if (i_is(&s, ","))
                i_next(rc, &s);
            if (s.k == K_NUMBER)
                b = s.v;
            i_next(rc, &s);
            rc->lang = (unsigned)(b << 10 | (a & 0x3FF));
            continue;
        }
        if (s.k == K_SIGN)
        {
            i_warn(rc, "'%s' is not expected in a resource script", s.s);
            return;
        }
        name = s.k == K_NUMBER ? NULL : s.s;
        num = s.k == K_NUMBER ? (int)(s.v & 65535) : 0;
        i_next(rc, &s);
        if (s.k == K_NUMBER)
            tn = (int)(s.v & 65535);
        else if (s.k == K_WORD || s.k == K_STRING)
        {
            type = s.s;
            for (i = 0; i < (int)(sizeof(types) / sizeof(types[0])); i++)
                if (np_eq(type, types[i].word))
                {
                    tn = types[i].num;
                    type = NULL;
                    break;
                }
        }
        else
        {
            i_warn(rc, "a resource script's '%s' has no type", name != NULL ? name : "");
            return;
        }
        if (tn < 0)
        {
            i_warn(rc, "a resource script's %s is left out (RCDATA, pictures and string tables are taken)", s.s);
            while (s.k != K_END && !i_begins(&s))
                i_next(rc, &s);
            i_passblock(rc, &s);
            continue;
        }
        i_next(rc, &s);
        while (s.k == K_WORD && (np_eq(s.s, "MOVEABLE") || np_eq(s.s, "FIXED") || np_eq(s.s, "PURE") || np_eq(s.s, "IMPURE") || np_eq(s.s, "PRELOAD") ||
                                 np_eq(s.s, "LOADONCALL") || np_eq(s.s, "DISCARDABLE")))
            i_next(rc, &s);
        if (i_begins(&s))
        {
            Buf b = {0};
            i_next(rc, &s);
            while (s.k != K_END && !i_ends(&s))
            {
                if (s.k == K_STRING && s.wide)
                    i_utf16(&b, s.s, s.n);
                else if (s.k == K_STRING)
                    buf_addn(&b, s.s, s.n);
                else if (s.k == K_NUMBER)
                {
                    char w[4] = {(char)s.v, (char)(s.v >> 8), (char)(s.v >> 16), (char)(s.v >> 24)};
                    buf_addn(&b, w, s.longnum ? 4 : 2);
                }
                i_next(rc, &s);
            }
            i_next(rc, &s);
            i_add(rc, type, tn, name, num, b.p, b.len);
            buf_free(&b);
        }
        else if (s.k == K_STRING || s.k == K_WORD)
        {
            size_t n = 0;
            uint8_t *d = i_open(rc->np, dir, s.s, &n, NULL);
            if (d == NULL)
                np_error(rc->np, rc->pos, "the resource's file '%s' is not there", s.s);
            else if (type == NULL && tn == R_BITMAP)
            {
                if (n > 14 && d[0] == 'B' && d[1] == 'M')
                    i_add(rc, NULL, tn, name, num, d + 14, n - 14);
                else
                    np_error(rc->np, rc->pos, "'%s' is not a bitmap file", s.s);
            }
            else if (type == NULL && (tn == R_ICON || tn == R_CURSOR))
            {
                if (!i_group(rc, tn == R_CURSOR, name, num, d, n))
                    np_error(rc->np, rc->pos, tn == R_CURSOR ? "'%s' is not a .cur file" : "'%s' is not an .ico file", s.s);
            }
            else
                i_add(rc, type, tn, name, num, d, n);
            i_next(rc, &s);
        }
        else
        {
            i_warn(rc, "a resource script's '%s' has no data", name != NULL ? name : "");
            return;
        }
    }
}

/* ---- the C ------------------------------------------------------------------------------------------------------ */

static void i_bytes(Buf *b, const uint8_t *d, size_t n)
{
    size_t i, col = 0;
    buf_add(b, "\n    \"");
    for (i = 0; i < n; i++)
    {
        if (isalnum(d[i]) || (d[i] >= ' ' && d[i] < 0x7F && strchr("\"\\?%", d[i]) == NULL))
        {
            buf_addn(b, (const char *)d + i, 1);
            col++;
        }
        else
        {
            char o[5] = {'\\', (char)('0' + (d[i] >> 6)), (char)('0' + (d[i] >> 3 & 7)), (char)('0' + (d[i] & 7)), 0};
            buf_addn(b, o, 4);
            col += 4;
        }
        if (col > 120 && i + 1 < n)
        {
            buf_add(b, "\"\n    \"");
            col = 0;
        }
    }
    buf_add(b, "\"");
}

/* The unit's {$R}s, each found beside it or in the search folders; *.res is the unit's own name, and may be missing (an
 * IDE's, for its icon) */
void np_resources(NPascal *np, Unit *u, Buf *b)
{
    RC rc;
    int i;
    const char *dir = i_dirof(np, u->path), *base = u->path + strlen(dir), *dot = strrchr(base, '.');
    if (u->resfiles.n == 0)
        return;
    memset(&rc, 0, sizeof(rc));
    rc.np = np;
    rc.pos = u->respos;
    rc.lang = 1033;
    rc.icons = 0;
    for (i = 0; i < u->resfiles.n; i++)
    {
        const char *f = u->resfiles.p[i], *other = strchr(f, '\n');
        int star;
        size_t n = 0, k;
        char *found = NULL;
        uint8_t *d;
        if (other != NULL)
        {
            /* {$R 'a.res' 'a.rc'}: the script, or what was made of it */
            f = ar_strndup(np, f, (size_t)(other - f));
            f = i_open(np, dir, other + 1, &n, NULL) != NULL ? other + 1 : f;
        }
        star = f[0] == '*' && f[1] == '.';
        if (star)
            f = ar_printf(np, "%.*s%s", dot != NULL ? (int)(dot - base) : (int)strlen(base), base, f + 1);
        d = i_open(np, dir, f, &n, &found);
        if (d == NULL)
        {
            if (!star)
                np_warning(np, rc.pos, "the resource file '%s' is not there: its resources are not in the program", f);
            continue;
        }
        k = strlen(f);
        if (k > 3 && np_eq(f + k - 3, ".rc"))
        {
            i_rc(&rc, (const char *)d, i_dirof(np, found));
            i_stringblocks(&rc);
        }
        else if (!i_res(&rc, d, n))
            np_error(np, rc.pos, "'%s' is not a 32-bit resource file", f);
    }
    if (rc.n == 0)
        return;
    buf_add(b, "\n/* {$R}: the unit's resources */\n");
    for (i = 0; i < rc.n; i++)
    {
        buf_printf(b, "static const uint8_t np_res%d[%u] __attribute__((aligned(16))) =", i, (unsigned)(rc.p[i].size ? rc.p[i].size : 1));
        i_bytes(b, rc.p[i].data, rc.p[i].size);
        buf_add(b, ";\n");
    }
    buf_printf(b, "static const np_resource_t np_restab[%d] = {\n", rc.n);
    for (i = 0; i < rc.n; i++)
    {
        int k;
        buf_add(b, "    {");
        for (k = 0; k < 2; k++)
        {
            const char *t = k ? rc.p[i].name : rc.p[i].type;
            if (t != NULL)
                i_bytes(b, (const uint8_t *)t, strlen(t));
            else
                buf_add(b, "NULL");
            buf_printf(b, ", %d, ", t != NULL ? -1 : k ? rc.p[i].namenum : rc.p[i].typenum);
        }
        buf_printf(b, "%u, np_res%d, %u},\n", rc.p[i].lang, i, (unsigned)rc.p[i].size);
    }
    buf_printf(b, "};\nstatic np_resset_t np_resset = {np_restab, %d, NULL};\n__attribute__((constructor)) static void np_res_reg(void) { np_res_add(&np_resset); }\n\n", rc.n);
}
