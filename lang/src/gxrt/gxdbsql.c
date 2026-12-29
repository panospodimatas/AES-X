/*
 * AES-X
 * gxrt: the SQL of VB6's programs (Jet's) as SQLite's (A13 V6), and what a column's type is to DAO
 *
 * Changed: #12/31/2026# to a text as a column keeps a date; SELECT TOP n to LIMIT n; DISTINCTROW, DELETE * and PARAMETERS
 * go; a new table's COUNTER to INTEGER and MEMO to LONGTEXT. The operators bind and mean what Jet's do: & joins, Null as no text, + adds,
 * joins texts and moves a date (jet_add, gxdb.c's as LIKE's * ? # [a-z] and the functions are), 7 / 2 is 3.5, 7 \ 2 is 3.
 * The rest is SQLite's.
 */

#include "gxdb.inl"

#if !defined(__atarist__) && !defined(__MINT__)

#include <math.h>
#include <stdio.h>

/*---------------------------------------------------------------------------*/

void i_tadd(i_Text *t, const char *s, size_t n)
{
    if (t->n + n + 1 > t->cap)
    {
        size_t cap = (t->n + n + 1) * 2 + 32;
        char *p = i_alloc(cap);
        if (t->n > 0)
            memcpy(p, t->p, t->n);
        free(t->p);
        t->p = p;
        t->cap = cap;
    }
    memcpy(t->p + t->n, s, n);
    t->n += n;
    t->p[t->n] = '\0';
}

void i_tputs(i_Text *t, const char *s) { i_tadd(t, s, strlen(s)); }

void i_tname(i_Text *t, const char *name)
{
    i_tputs(t, "\"");
    for (; *name != '\0'; ++name)
    {
        if (*name == '"')
            i_tputs(t, "\"");
        i_tadd(t, name, 1);
    }
    i_tputs(t, "\"");
}

char *i_dup(const char *s)
{
    size_t n = s != NULL ? strlen(s) : 0;
    char *p = i_alloc(n + 1);
    if (n > 0)
        memcpy(p, s, n);
    return p;
}

/*---------------------------------------------------------------------------*/

void i_pfree(i_Params *p)
{
    int32_t i;
    for (i = 0; i < p->n; ++i)
    {
        free(p->p[i].name);
        gx_vfree(&p->p[i].v);
    }
    free(p->p);
    p->p = NULL;
    p->n = 0;
}

void i_pcopy(i_Params *dst, const i_Params *src)
{
    int32_t i;
    memset(dst, 0, sizeof(*dst));
    if (src == NULL || src->n == 0)
        return;
    dst->p = i_alloc(sizeof(i_Param) * (size_t)src->n);
    dst->n = src->n;
    for (i = 0; i < src->n; ++i)
    {
        dst->p[i].name = i_dup(src->p[i].name);
        dst->p[i].type = src->p[i].type;
        dst->p[i].set = src->p[i].set;
        gx_vset(&dst->p[i].v, src->p[i].v);
    }
}

/*---------------------------------------------------------------------------*/

typedef enum
{
    T_END,
    T_WORD, /* a bare name or keyword */
    T_NAME, /* [name], "name", `name` */
    T_TEXT, /* 'text' */
    T_DATE, /* #date# */
    T_NUM,
    T_SIGN,
    T_BLANK /* spaces, comments */
} i_Kind;

typedef struct
{
    i_Kind k;
    const char *s;
    size_t n;
} i_Tok;

static int i_wordchar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '$' || (unsigned char)c >= 0x80;
}

/* The token at s */
static i_Tok i_tok(const char *s)
{
    i_Tok t = {T_END, s, 0};
    const char *p = s;
    if (*p == '\0')
        return t;
    if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '\f')
    {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == '\f')
            ++p;
        t.k = T_BLANK;
    }
    else if (p[0] == '-' && p[1] == '-')
    {
        while (*p != '\0' && *p != '\n')
            ++p;
        t.k = T_BLANK;
    }
    else if (p[0] == '/' && p[1] == '*')
    {
        const char *e = strstr(p + 2, "*/");
        p = e != NULL ? e + 2 : p + strlen(p);
        t.k = T_BLANK;
    }
    else if (*p == '\'' || *p == '"' || *p == '`' || *p == '[')
    {
        char q = *p == '[' ? ']' : *p;
        ++p;
        while (*p != '\0' && (*p != q || (q != ']' && p[1] == q)))
            p += *p == q ? 2 : 1;
        if (*p != '\0')
            ++p;
        t.k = q == '\'' ? T_TEXT : T_NAME;
    }
    else if (*p == '#')
    {
        ++p;
        while (*p != '\0' && *p != '#' && *p != '\n')
            ++p;
        if (*p == '#')
        {
            ++p;
            t.k = T_DATE;
        }
        else
        {
            p = s + 1;
            t.k = T_SIGN;
        }
    }
    else if ((*p >= '0' && *p <= '9') || (*p == '.' && p[1] >= '0' && p[1] <= '9'))
    {
        while (i_wordchar(*p) || *p == '.' || ((*p == '+' || *p == '-') && (p[-1] == 'e' || p[-1] == 'E')))
            ++p;
        t.k = T_NUM;
    }
    else if (i_wordchar(*p) || ((*p == ':' || *p == '@') && i_wordchar(p[1])))
    {
        ++p;
        while (i_wordchar(*p))
            ++p;
        t.k = T_WORD;
    }
    else
    {
        ++p;
        t.k = T_SIGN;
    }
    t.n = (size_t)(p - s);
    return t;
}

/* The next one that is no blank, from *s, which goes behind it */
static i_Tok i_next(const char **s)
{
    i_Tok t;
    do
    {
        t = i_tok(*s);
        *s = t.s + t.n;
    } while (t.k == T_BLANK);
    return t;
}

static int i_eq(const char *a, size_t n, const char *b)
{
    size_t i;
    if (strlen(b) != n)
        return 0;
    for (i = 0; i < n; ++i)
    {
        char c = a[i], d = b[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 32);
        if (d >= 'a' && d <= 'z')
            d = (char)(d - 32);
        if (c != d)
            return 0;
    }
    return 1;
}

static int i_word(i_Tok t, const char *w) { return t.k == T_WORD && i_eq(t.s, t.n, w); }

static int i_sign(i_Tok t, char c) { return t.k == T_SIGN && *t.s == c; }

int i_firstword(const char *sql, const char *word)
{
    return i_word(i_next(&sql), word);
}

int i_twowords(const char *sql, const char *word, const char *word2)
{
    i_Tok t = i_next(&sql), u = i_next(&sql);
    if (word2 == NULL)
        return (t.k == T_WORD || t.k == T_NAME) && u.k == T_END;
    return i_word(t, word) && i_word(u, word2);
}

/*---------------------------------------------------------------------------*/

int32_t i_dbtype(const char *decl, int32_t *size)
{
    char b[64];
    int n = 0;
    const char *p;
    int32_t len = 0;
    if (decl == NULL)
        decl = "";
    for (p = decl; *p != '\0' && *p != '(' && n < 63; ++p)
        if (*p != ' ')
            b[n++] = (char)(*p >= 'a' && *p <= 'z' ? *p - 32 : *p);
    b[n] = '\0';
    if (*p == '(')
        len = atoi(p + 1);
#define HAS(w) (strstr(b, w) != NULL)
#define IS(w) (strcmp(b, w) == 0)
    if (size != NULL)
        *size = 0;
    if (n == 0)
        return D_ANY;
    if (HAS("BOOL") || IS("BIT") || HAS("LOGICAL") || IS("YESNO"))
        return size != NULL ? (*size = 1), D_BOOLEAN : D_BOOLEAN;
    if (HAS("GUID"))
        return size != NULL ? (*size = 16), D_GUID : D_GUID;
    if (HAS("CHAR") || HAS("STRING") || IS("TEXT"))
    {
        if (size != NULL)
            *size = len;
        return D_TEXT;
    }
    if (HAS("TEXT") || HAS("MEMO") || HAS("CLOB") || IS("NOTE"))
        return D_MEMO;
    if (HAS("BLOB") || HAS("BINARY") || HAS("OLEOBJECT") || HAS("IMAGE") || IS("GENERAL"))
        return D_LONGBINARY;
    if (HAS("DATE") || HAS("TIME"))
        return size != NULL ? (*size = 8), D_DATE : D_DATE;
    if (HAS("CURRENCY") || HAS("MONEY"))
        return size != NULL ? (*size = 8), D_CURRENCY : D_CURRENCY;
    if (HAS("SINGLE") || IS("FLOAT4"))
        return size != NULL ? (*size = 4), D_SINGLE : D_SINGLE;
    if (HAS("DOUBLE") || HAS("REAL") || HAS("FLOAT") || HAS("NUMERIC") || HAS("DECIMAL") || IS("NUMBER") || IS("DEC"))
        return size != NULL ? (*size = 8), D_DOUBLE : D_DOUBLE;
    if (HAS("BYTE") || IS("TINYINT"))
        return size != NULL ? (*size = 1), D_BYTE : D_BYTE;
    if (HAS("SMALLINT") || HAS("SHORT") || IS("INT2"))
        return size != NULL ? (*size = 2), D_INTEGER : D_INTEGER;
    if (HAS("BIGINT") || HAS("LONGLONG") || IS("INT8"))
        return size != NULL ? (*size = 8), D_BIGINT : D_BIGINT;
    if (HAS("INT") || HAS("LONG") || HAS("COUNTER") || HAS("AUTOINC") || HAS("IDENTITY"))
        return size != NULL ? (*size = 4), D_LONG : D_LONG;
#undef HAS
#undef IS
    return D_ANY;
}

/*---------------------------------------------------------------------------*/

/* A number of at most max digits at *p; -1 none */
static int i_digits(const char **p, const char *e, int max)
{
    int v = 0, n = 0;
    while (*p < e && n < max && **p >= '0' && **p <= '9')
    {
        v = v * 10 + (**p - '0');
        ++*p;
        ++n;
    }
    return n > 0 ? v : -1;
}

/* h:n[:s[.f]] [AM|PM] at p, all of it to e; -1 it is not */
static double i_timeof(const char *p, const char *e)
{
    int h, m, s = 0;
    double f = 0;
    h = i_digits(&p, e, 2);
    if (h < 0 || p >= e || *p != ':')
        return -1;
    ++p;
    m = i_digits(&p, e, 2);
    if (m < 0)
        return -1;
    if (p < e && *p == ':')
    {
        ++p;
        s = i_digits(&p, e, 2);
        if (s < 0)
            return -1;
        if (p < e && *p == '.')
        {
            double u = 0.1;
            for (++p; p < e && *p >= '0' && *p <= '9'; ++p, u /= 10)
                f += u * (*p - '0');
        }
    }
    while (p < e && *p == ' ')
        ++p;
    if (e - p >= 2 && (p[1] == 'm' || p[1] == 'M') && (*p == 'a' || *p == 'A' || *p == 'p' || *p == 'P'))
    {
        if (h > 12 || h == 0)
            return -1;
        h = h % 12 + (*p == 'p' || *p == 'P' ? 12 : 0);
        p += 2;
    }
    else if (p < e && *p == 'Z')
        ++p;
    if (p != e || h > 23 || m > 59 || s > 59)
        return -1;
    return (h * 3600 + m * 60 + s + f) / 86400.0;
}

/* A date and a time of day as VB6 has them: before 1899-12-30 the time counts away from 0 */
static double i_join(double day, double time) { return day < 0 ? day - time : day + time; }

static int i_ymd(int y, int m, int d, double *r)
{
    static const int days[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 100 || y > 9999 || m < 1 || m > 12 || d < 1 || d > days[m - 1] || (m == 2 && d == 29 && (y % 4 != 0 || (y % 100 == 0 && y % 400 != 0))))
        return 0;
    *r = gx_dateserial(y, m, d);
    return 1;
}

int i_datefrom(const char *s, size_t n, double *r)
{
    const char *p = s, *e = s + n;
    int y, m, d;
    double day, t = 0;
    while (p < e && *p == ' ')
        ++p;
    while (e > p && e[-1] == ' ')
        --e;
    t = i_timeof(p, e);
    if (t >= 0)
    {
        *r = t;
        return 1;
    }
    y = i_digits(&p, e, 4);
    if (y < 0 || p >= e || *p != '-')
        return 0;
    ++p;
    m = i_digits(&p, e, 2);
    if (m < 0 || p >= e || *p != '-')
        return 0;
    ++p;
    d = i_digits(&p, e, 2);
    if (d < 0 || !i_ymd(y, m, d, &day))
        return 0;
    t = 0;
    if (p < e)
    {
        if (*p != ' ' && *p != 'T')
            return 0;
        t = i_timeof(p + 1, e);
        if (t < 0)
            return 0;
    }
    *r = i_join(day, t);
    return 1;
}

/* What is between a literal's #: 12/31/2026, 2026-12-31, with a time or a time alone */
static int i_datelit(const char *s, size_t n, double *r)
{
    const char *p = s, *e = s + n;
    int y, m, d;
    double day, t = 0;
    if (i_datefrom(s, n, r))
        return 1;
    while (p < e && *p == ' ')
        ++p;
    while (e > p && e[-1] == ' ')
        --e;
    m = i_digits(&p, e, 2);
    if (m < 0 || p >= e || (*p != '/' && *p != '-'))
        return 0;
    ++p;
    d = i_digits(&p, e, 2);
    if (d < 0 || p >= e || (*p != '/' && *p != '-'))
        return 0;
    ++p;
    y = i_digits(&p, e, 4);
    if (y >= 0 && y < 100)
        y += y < 30 ? 2000 : 1900;
    if (m > 12 && d <= 12)
    {
        /* (31/12/2026: Jet takes it so) */
        int k = m;
        m = d;
        d = k;
    }
    if (!i_ymd(y, m, d, &day))
        return 0;
    if (p < e)
    {
        if (*p != ' ')
            return 0;
        t = i_timeof(p + 1, e);
        if (t < 0)
            return 0;
    }
    *r = i_join(day, t);
    return 1;
}

void i_dbdate(char *b, size_t size, double d)
{
    snprintf(b, size, "%04d-%02d-%02d %02d:%02d:%02d", gx_year(d), gx_month(d), gx_day(d), gx_hour(d), gx_minute(d), gx_second(d));
}

/*---------------------------------------------------------------------------*/

/* A name's text without its brackets or quotes */
static char *i_plain(i_Tok t)
{
    char *r;
    if (t.k == T_NAME && t.n >= 2)
    {
        r = i_alloc(t.n);
        memcpy(r, t.s + 1, t.n - 2);
        return r;
    }
    r = i_alloc(t.n + 1);
    memcpy(r, t.s, t.n);
    return r;
}

void i_pdeclare(i_Params *pp, const char *name, int32_t type)
{
    i_Param *p;
    int32_t i;
    for (i = 0; i < pp->n; ++i)
        if (gx_ieq(pp->p[i].name, name))
            return;
    p = i_alloc(sizeof(i_Param) * (size_t)(pp->n + 1));
    if (pp->n > 0)
        memcpy(p, pp->p, sizeof(i_Param) * (size_t)pp->n);
    free(pp->p);
    pp->p = p;
    p[pp->n].name = i_dup(name);
    p[pp->n].type = type;
    pp->n++;
}

/* The parameter of that name, from 1; 0 none */
static int i_param(const i_Params *pp, i_Tok t)
{
    int32_t i;
    char *n;
    if (pp == NULL || pp->n == 0 || (t.k != T_NAME && t.k != T_WORD))
        return 0;
    n = i_plain(t);
    for (i = 0; i < pp->n; ++i)
        if (gx_ieq(pp->p[i].name, n))
            break;
    free(n);
    return i < pp->n ? i + 1 : 0;
}

/* PARAMETERS [name] type [(n)], ...; */
static const char *i_parameters(const char *s, i_Params *pp)
{
    i_Tok t = i_next(&s);
    while (t.k == T_NAME || t.k == T_WORD)
    {
        char *name = i_plain(t);
        i_Text type = {NULL, 0, 0};
        t = i_next(&s);
        while (t.k == T_WORD || t.k == T_NUM || i_sign(t, '(') || i_sign(t, ')'))
        {
            i_tadd(&type, t.s, t.n);
            t = i_next(&s);
        }
        if (pp != NULL)
            i_pdeclare(pp, name, i_dbtype(type.p, NULL));
        free(name);
        free(type.p);
        if (!i_sign(t, ','))
            break;
        t = i_next(&s);
    }
    return i_sign(t, ';') ? s : t.s;
}

static int i_isin(i_Tok t, const char *const *words)
{
    for (; *words != NULL; ++words)
        if (i_word(t, *words))
            return 1;
    return 0;
}

/* The text being changed */
typedef struct
{
    i_Text o;
    const char *s;  /* what is left of it */
    i_Tok before;   /* the last one that was no blank */
    i_Params *pp;
    long top;
    int table;      /* it makes or alters a table */
    int depth;
} i_Change;

static int i_isvalue(const char *s);

/* The next token, changed where it stands alone */
static i_Tok i_step(i_Change *c)
{
    static const char *const texts[] = {"TEXT", "VARCHAR", "CHAR", "NVARCHAR", "NCHAR", "STRING", "MEMO", "NOTE", "LONGTEXT", "LONGCHAR", NULL};
    i_Text *o = &c->o;
    i_Tok t = i_tok(c->s), before = c->before;
    int p;
    c->s = t.s + t.n;
    if (t.k == T_END)
        return t;
    if (t.k == T_BLANK)
    {
        i_tadd(o, t.s, t.n);
        return t;
    }
    if (t.k == T_DATE)
    {
        double d;
        char b[40];
        if (i_datelit(t.s + 1, t.n - 2, &d))
        {
            i_dbdate(b, sizeof(b), d);
            i_tputs(o, "'");
            i_tputs(o, b);
            i_tputs(o, "'");
        }
        else
            i_tadd(o, t.s, t.n);
    }
    else if (i_sign(t, '*') && i_word(before, "DELETE"))
        t.k = T_SIGN;
    else if (i_word(t, "DISTINCTROW"))
        t.k = T_WORD;
    else if (i_word(t, "TOP") && i_word(before, "SELECT") && c->top < 0)
    {
        const char *q = c->s;
        i_Tok n = i_next(&q);
        if (n.k == T_NUM)
        {
            c->top = atol(n.s);
            c->s = q;
            return t;
        }
        i_tadd(o, t.s, t.n);
    }
    else if (c->table && (i_word(t, "COUNTER") || (i_word(t, "AUTOINCREMENT") && !i_word(before, "KEY") && !i_word(before, "ASC"))) &&
             (before.k == T_WORD || before.k == T_NAME))
        i_tputs(o, "INTEGER");
    else if (c->table && t.k == T_WORD && (before.k == T_WORD || before.k == T_NAME) && !i_word(before, "TABLE") && !i_word(before, "COLUMN") && !i_word(before, "ADD") &&
             i_isin(t, texts))
    {
        /* a text's column compares as Jet's do, A as a; (SQLite would take a MEMO's or a STRING's "007" for a number) */
        const char *q = c->s;
        i_Tok n = i_next(&q);
        if (i_word(t, "MEMO") || i_word(t, "NOTE") || i_word(t, "LONGCHAR"))
            i_tputs(o, "LONGTEXT");
        else if (i_word(t, "STRING"))
            i_tputs(o, "TEXT");
        else
            i_tadd(o, t.s, t.n);
        if (i_sign(n, '('))
        {
            while (n.k != T_END && !i_sign(n, ')'))
                n = i_next(&q);
            i_tadd(o, c->s, (size_t)(q - c->s));
            c->s = q;
        }
        i_tputs(o, " COLLATE NOCASE");
    }
    else if (!i_sign(before, '.') && i_isvalue(t.s) && (p = i_param(c->pp, t)) > 0)
    {
        const char *q = c->s;
        i_Tok n = i_next(&q);
        if (i_sign(n, '(') || i_sign(n, '.'))
            i_tadd(o, t.s, t.n);
        else
        {
            char b[24];
            snprintf(b, sizeof(b), "?%d", p);
            i_tputs(o, b);
        }
    }
    else
        i_tadd(o, t.s, t.n);
    c->before = t;
    return t;
}

/* Jet's operators, the loosest first */
enum
{
    P_NONE,
    P_CAT,
    P_ADD,
    P_MOD,
    P_IDIV,
    P_MUL,
    P_NEG,
    P_POW
};

/* The operator at s, *e behind it */
static int i_operator(const char *s, const char **e, i_Tok *op)
{
    const char *q = s;
    i_Tok t = i_next(&q);
    int p = i_sign(t, '&') ? P_CAT : i_sign(t, '+') || i_sign(t, '-') ? P_ADD : i_word(t, "MOD") ? P_MOD : i_sign(t, '\\') ? P_IDIV
            : i_sign(t, '*') || i_sign(t, '/') ? P_MUL : i_sign(t, '^') ? P_POW : P_NONE;
    if (i_sign(t, '|') && *q == '|')
    {
        ++q;
        p = P_CAT;
    }
    *e = q;
    *op = t;
    return p;
}

static void i_insert(i_Text *o, size_t at, const char *s)
{
    size_t n = strlen(s);
    i_tputs(o, s);
    memmove(o->p + at + n, o->p + at, o->n - n - at);
    memcpy(o->p + at, s, n);
}

/* What stands at s is the start of a value: no keyword, no sign */
static int i_isvalue(const char *s)
{
    static const char *const words[] = {"SELECT", "FROM", "WHERE", "AND", "OR", "NOT", "IN", "LIKE", "BETWEEN", "BY", "ON", "THEN", "ELSE", "WHEN", "SET",
                                        "VALUES", "LIMIT", "OFFSET", "HAVING", "DISTINCT", "DISTINCTROW", "ALL", "IS", "AS", "GROUP", "ORDER", "UNION", "INNER",
                                        "JOIN", "INTO", "INSERT", "UPDATE", "DELETE", "TOP", "ASC", "DESC", "WITH", "EXCEPT", "INTERSECT", "EXISTS", "OUTER",
                                        "CROSS", "FULL", "NATURAL", "USING", "ESCAPE", "COLLATE", "GLOB", "REGEXP", "MATCH", "OVER", "PARTITION", "RECURSIVE",
                                        "RETURNING", "DEFAULT", "CONFLICT", "DO", "NOTHING", "END", "MOD", "XOR", NULL};
    i_Tok t = i_next(&s);
    if (i_word(t, "LEFT") || i_word(t, "RIGHT"))
        return i_sign(i_next(&s), '(');
    return t.k == T_WORD ? !i_isin(t, words) : t.k == T_NAME || t.k == T_TEXT || t.k == T_DATE || t.k == T_NUM || i_sign(t, '(');
}

static void i_blanks(i_Change *c)
{
    while (i_tok(c->s).k == T_BLANK)
        i_step(c);
}

static int i_values(i_Change *c, int prec);

/* Up to the ) or END that ends what has begun, and that one */
static void i_upto(i_Change *c, const char *end)
{
    for (;;)
    {
        i_Tok t;
        i_blanks(c);
        t = i_tok(c->s);
        if (t.k == T_END)
            return;
        if (*end == ')' ? i_sign(t, ')') : i_word(t, end))
        {
            i_step(c);
            return;
        }
        if (i_isvalue(c->s))
            i_values(c, P_CAT);
        else
            i_step(c);
    }
}

/* One value: a literal, a name, a call, what is in parentheses, CASE ... END */
static void i_value1(i_Change *c)
{
    i_Tok t;
    i_blanks(c);
    t = i_step(c);
    if (i_sign(t, '('))
        i_upto(c, ")");
    else if (i_word(t, "CASE"))
        i_upto(c, "END");
    else if (t.k == T_NAME || t.k == T_WORD)
    {
        const char *q = c->s;
        i_Tok n = i_next(&q);
        while (i_sign(n, '.'))
        {
            i_blanks(c);
            i_step(c);
            i_blanks(c);
            i_step(c);
            q = c->s;
            n = i_next(&q);
        }
        if (i_sign(n, '('))
        {
            i_blanks(c);
            i_step(c);
            i_upto(c, ")");
        }
    }
}

/* Values and the operators between them that bind as PREC does or tighter: Jet's meaning, whatever SQLite's. 1: it has operators */
static int i_values(i_Change *c, int prec)
{
    size_t at, rhs;
    const char *q;
    i_Tok op;
    int p, some = 0, right;
    i_blanks(c);
    at = c->o.n;
    if (++c->depth > 200)
    {
        i_step(c);
        --c->depth;
        return 0;
    }
    op = i_tok(c->s);
    if (i_sign(op, '-') || i_sign(op, '+'))
    {
        i_step(c);
        i_values(c, P_NEG);
        some = 1;
    }
    else if (i_isvalue(c->s))
        i_value1(c);
    else
    {
        i_step(c);
        --c->depth;
        return 0;
    }
    while ((p = i_operator(c->s, &q, &op)) != P_NONE && p >= prec)
    {
        const char *fn = p == P_ADD ? (i_sign(op, '+') ? "jet_add(" : "jet_sub(") : p == P_MOD ? "jet_mod(" : p == P_IDIV ? "jet_div(" : p == P_POW ? "jet_pow(" : i_sign(op, '&') ? "jet_cat(" : NULL;
        i_blanks(c);
        c->s = q;
        c->before = op;
        if (fn != NULL)
        {
            i_insert(&c->o, at, fn);
            i_tputs(&c->o, ",");
        }
        else if (p == P_CAT)
        {
            if (some)
            {
                i_insert(&c->o, at, "(");
                i_tputs(&c->o, ")");
            }
            i_tputs(&c->o, "||");
        }
        else
            i_tputs(&c->o, i_sign(op, '/') ? "*1.0/" : "*");
        i_blanks(c);
        rhs = c->o.n;
        right = i_values(c, p + 1);
        if (fn != NULL)
            i_tputs(&c->o, ")");
        else if (right)
        {
            i_insert(&c->o, rhs, "(");
            i_tputs(&c->o, ")");
        }
        some = p != P_CAT && fn == NULL;    /* (a || b || c and jet_add(...): as they are) */
    }
    --c->depth;
    return some;
}

char *i_sql(const char *text, i_Params *pp)
{
    static const char *const plain[] = {"CREATE", "ALTER", "DROP", "PRAGMA", "ATTACH", "DETACH", "VACUUM", "REINDEX", "ANALYZE", NULL};
    i_Change c = {{NULL, 0, 0}, NULL, {T_END, NULL, 0}, NULL, -1, 0, 0};
    const char *s = text;
    i_Tok t = i_next(&s);
    int asis;
    if (i_word(t, "PARAMETERS"))
        text = i_parameters(s, pp);
    c.pp = pp;
    s = text;
    t = i_next(&s);
    asis = i_isin(t, plain);
    if (i_word(t, "CREATE") || i_word(t, "ALTER"))
    {
        i_Tok u = i_next(&s);
        c.table = i_word(u, "TABLE") || i_word(u, "TEMP") || i_word(u, "TEMPORARY");
    }
    i_tputs(&c.o, "");
    c.s = text;
    for (;;)
    {
        i_blanks(&c);
        if (*c.s == '\0')
            break;
        if (!asis && (i_isvalue(c.s) || ((*c.s == '-' || *c.s == '+') && i_isvalue(c.s + 1))))
            i_values(&c, P_CAT);
        else
            i_step(&c);
    }
    if (c.top >= 0)
    {
        char b[40];
        while (c.o.n > 0 && (c.o.p[c.o.n - 1] == ' ' || c.o.p[c.o.n - 1] == ';' || c.o.p[c.o.n - 1] == '\n' || c.o.p[c.o.n - 1] == '\r'))
            c.o.p[--c.o.n] = '\0';
        snprintf(b, sizeof(b), " LIMIT %ld", c.top);
        i_tputs(&c.o, b);
    }
    return c.o.p;
}

/* Jet's Yes, No, On and Off, which are True and False where no column is called so */
char *i_yesno(const char *sql, const char *word)
{
    i_Text o = {NULL, 0, 0};
    i_Tok t;
    const char *to = gx_ieq(word, "Yes") || gx_ieq(word, "On") ? "TRUE" : gx_ieq(word, "No") || gx_ieq(word, "Off") ? "FALSE" : NULL;
    if (to == NULL)
        return NULL;
    for (; (t = i_tok(sql)).k != T_END; sql = t.s + t.n)
    {
        const char *q = t.s + t.n;
        if (i_word(t, word) && !(i_word(t, "ON") && i_isvalue(q)) && !i_sign(i_next(&q), '.'))
            i_tputs(&o, to);
        else
            i_tadd(&o, t.s, t.n);
    }
    return o.p;
}

/* SELECT a INTO t FROM ...: t (free it), and *rest without INTO t; NULL: it is none */
char *i_into(const char *sql, char **rest)
{
    const char *s = sql, *was;
    int depth = 0;
    i_Tok t = i_next(&s);
    if (!i_word(t, "SELECT"))
        return NULL;
    for (was = s; (t = i_next(&s)).k != T_END; was = s)
    {
        depth += i_sign(t, '(') - i_sign(t, ')');
        if (depth == 0 && i_word(t, "INTO"))
        {
            i_Text o = {NULL, 0, 0};
            t = i_next(&s);
            if (t.k != T_NAME && t.k != T_WORD)
                return NULL;
            i_tadd(&o, sql, (size_t)(was - sql));
            i_tputs(&o, s);
            *rest = o.p;
            return i_plain(t);
        }
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

char *i_withrowid(const char *sql)
{
    static const char *const sums[] = {"count", "sum", "avg", "min", "max", "total", "group_concat", "string_agg", "first", "last", "stdev", "var", NULL};
    static const char *const no[] = {"UNION", "INTERSECT", "EXCEPT", "GROUP", "HAVING", "JOIN", "VALUES", "WINDOW", NULL};
    const char *s = sql, *q, *after;
    i_Tok t = i_next(&s);
    int depth = 0, from = 0, i;
    i_Text o = {NULL, 0, 0};
    if (!i_word(t, "SELECT"))
        return NULL;
    after = s;
    q = s;
    t = i_next(&q);
    if (i_word(t, "DISTINCT"))
        return NULL;
    for (t = i_next(&s); t.k != T_END; t = i_next(&s))
    {
        if (i_sign(t, '('))
            depth++;
        else if (i_sign(t, ')'))
            depth--;
        else if (from == 0 && t.k == T_WORD && !i_word(t, "FROM"))
        {
            q = s;
            for (i = 0; sums[i] != NULL; ++i)
                if (i_word(t, sums[i]) && i_sign(i_next(&q), '('))
                    return NULL;
        }
        if (depth > 0)
            continue;
        if (i_word(t, "FROM"))
        {
            from = 1;
            q = s;
            if (i_sign(i_next(&q), '('))
                return NULL;
        }
        else if (from == 1 && i_sign(t, ','))
            return NULL;
        else if (i_word(t, "WHERE") || i_word(t, "ORDER") || i_word(t, "LIMIT"))
            from = 2;
        for (i = 0; no[i] != NULL; ++i)
            if (i_word(t, no[i]))
                return NULL;
    }
    if (from == 0)
        return NULL;
    i_tputs(&o, "SELECT _rowid_,");
    i_tputs(&o, after);
    return o.p;
}

#endif
