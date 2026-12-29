/*
 * AES-X
 * gxrt: RegExp (A13 V6), VBScript's: Pattern, Global, IgnoreCase, MultiLine, Test, Replace,
 * Execute with its MatchCollection, Match and SubMatches
 *
 * The patterns are VBScript 5.5's (JavaScript's of that time: no look-behind, no named
 * groups), tested against Windows' own. As there: a group keeps what it matched in an earlier
 * round of its loop, \1 of a group that matched nothing yet takes nothing (but \2 before the
 * second '(' is a character's octal number), '.' takes all but a line feed, and $ is the text's
 * end alone (each line's with MultiLine). Positions count characters, as Mid$.
 *
 * A pattern becomes a small program, run by a loop with a stack of its own on the heap: no
 * text is too long for the program's stack.
 */

#include "gxrt.h"
#include "gxrt.inl"
#include <stdlib.h>
#include <string.h>

/* The program: an operation and its numbers; jumps are relative to their own operation */
enum
{
    OP_END,
    OP_CHAR,    /* c */
    OP_ANY,
    OP_SET,     /* set */
    OP_BOL,
    OP_EOL,
    OP_WORDB,
    OP_NOTWORDB,
    OP_SAVE,    /* register */
    OP_BACK,    /* group */
    OP_SPLIT,   /* the other way */
    OP_JMP,     /* to */
    OP_RUN,     /* min, max, greedy; then an OP_CHAR, OP_ANY or OP_SET */
    OP_INIT,    /* loop */
    OP_LOOP,    /* loop, min, max, greedy, its body */
    OP_LOOK,    /* look, negative, after it */
    OP_LOOKEND  /* look, negative */
};

#define i_MAX 0x3FFFFFFF
#define i_DEEP 200 /* groups in groups */

typedef struct
{
    int32_t neg;
    int32_t n;
    uint32_t *r;     /* n pairs: from, to */
    uint32_t bits[4]; /* the first 128 characters, neg and IgnoreCase done */
} i_Set;

typedef struct
{
    int32_t *code;
    int32_t n;
    int32_t cap;
    i_Set *sets;
    int32_t nsets;
    int32_t ngroups;
    int32_t nloops;
    int32_t nlooks;
    int icase;
    int multi;
} i_Prog;

typedef struct
{
    i_Prog *p;
    const uint32_t *s;
    int32_t n;
    int32_t at;
    int32_t depth;
    int err;       /* VBScript's number, 7 no memory; 0 fine */
} i_Comp;

/* What the match goes back to */
enum
{
    K_REG,  /* register, its value */
    K_ALT,  /* pc, position */
    K_ITER, /* pc of an OP_LOOP: one more round */
    K_MORE, /* pc of an OP_RUN (greedy), position, the least */
    K_LESS, /* pc of an OP_RUN (not greedy), position, how many more */
    K_LOOK  /* pc of an OP_LOOK, position */
};

typedef struct
{
    int32_t k, x, y, z;
} i_Back;

/* A text: its characters, one byte each when it is all ASCII */
typedef struct
{
    const unsigned char *b;
    uint32_t *c;
    int32_t *off; /* where each is in the string; NULL: ASCII */
    int32_t n;
} i_Text;

typedef struct
{
    const i_Prog *p;
    const i_Text *t;
    int32_t *reg;   /* 2 for each group, 2 for each loop, 1 for each group: where it began this time */
    int32_t *look;
    i_Back *st;
    int32_t sp;
    int32_t cap;
    int32_t live;   /* those on the stack that are no K_REG */
    int nomem;
} i_Run;

#define i_AT(t, i) ((t)->c != NULL ? (t)->c[i] : (uint32_t)(t)->b[i])

/*===========================================================================*/
/* The compiler                                                              */
/*===========================================================================*/

static void i_progfree(i_Prog *p)
{
    int32_t i;
    if (p == NULL)
        return;
    for (i = 0; i < p->nsets; ++i)
        free(p->sets[i].r);
    free(p->sets);
    free(p->code);
    free(p);
}

/*---------------------------------------------------------------------------*/

/* n numbers at at, those after it moved; NULL no memory */
static int32_t *i_insert(i_Comp *c, int32_t at, int32_t n)
{
    i_Prog *p = c->p;
    if (p->n + n > p->cap)
    {
        int32_t cap = (p->n + n) * 2 + 32;
        int32_t *more = realloc(p->code, sizeof(int32_t) * (size_t)cap);
        if (more == NULL)
        {
            c->err = 7;
            return NULL;
        }
        p->code = more;
        p->cap = cap;
    }
    memmove(p->code + at + n, p->code + at, sizeof(int32_t) * (size_t)(p->n - at));
    p->n += n;
    return p->code + at;
}

static void i_emit(i_Comp *c, int32_t op)
{
    int32_t *q = i_insert(c, c->p->n, 1);
    if (q != NULL)
        *q = op;
}

static void i_emit2(i_Comp *c, int32_t op, int32_t a)
{
    int32_t *q = i_insert(c, c->p->n, 2);
    if (q != NULL)
    {
        q[0] = op;
        q[1] = a;
    }
}

/*---------------------------------------------------------------------------*/

static uint32_t i_up(uint32_t c)
{
    if (c < 128)
        return c >= 'a' && c <= 'z' ? c - 32 : c;
    return i_case(c, 1);
}

static uint32_t i_low(uint32_t c)
{
    if (c < 128)
        return c >= 'A' && c <= 'Z' ? c + 32 : c;
    return i_case(c, 0);
}

static int i_word(uint32_t c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

/*---------------------------------------------------------------------------*/

static int32_t i_newset(i_Comp *c)
{
    i_Set *more = realloc(c->p->sets, sizeof(i_Set) * (size_t)(c->p->nsets + 1));
    if (more == NULL)
    {
        c->err = 7;
        return -1;
    }
    c->p->sets = more;
    memset(&more[c->p->nsets], 0, sizeof(i_Set));
    return c->p->nsets++;
}

static void i_range(i_Comp *c, int32_t set, uint32_t lo, uint32_t hi)
{
    i_Set *s;
    uint32_t *more;
    if (c->err)
        return;
    s = &c->p->sets[set];
    if ((s->n & 7) == 0)
    {
        more = realloc(s->r, sizeof(uint32_t) * 2 * (size_t)(s->n + 8));
        if (more == NULL)
        {
            c->err = 7;
            return;
        }
        s->r = more;
    }
    s->r[s->n * 2] = lo;
    s->r[s->n * 2 + 1] = hi;
    s->n++;
}

/* \d \w \s, and \D \W \S: all the others */
static void i_class(i_Comp *c, int32_t set, uint32_t which)
{
    static const uint32_t digit[] = {'0', '9', 0}, word[] = {'0', '9', 'A', 'Z', '_', '_', 'a', 'z', 0}, space[] = {9, 13, 32, 32, 0};
    const uint32_t *r = (which | 32) == 'd' ? digit : (which | 32) == 'w' ? word : space;
    uint32_t from = 0;
    if (which >= 'a')
    {
        for (; r[0] != 0; r += 2)
            i_range(c, set, r[0], r[1]);
        return;
    }
    for (; r[0] != 0; r += 2)
    {
        i_range(c, set, from, r[0] - 1);
        from = r[1] + 1;
    }
    i_range(c, set, from, 0xFFFFFFFFu);
}

static int i_inranges(const i_Set *s, uint32_t ch)
{
    int32_t i;
    for (i = 0; i < s->n; ++i)
        if (ch >= s->r[i * 2] && ch <= s->r[i * 2 + 1])
            return 1;
    return 0;
}

static int i_inset(const i_Prog *p, const i_Set *s, uint32_t ch)
{
    int in = i_inranges(s, ch);
    if (!in && p->icase)
        in = i_inranges(s, i_up(ch)) || i_inranges(s, i_low(ch));
    return in != s->neg;
}

static void i_setdone(i_Comp *c, int32_t set)
{
    i_Set *s;
    uint32_t i;
    if (c->err)
        return;
    s = &c->p->sets[set];
    for (i = 0; i < 128; ++i)
        if (i_inset(c->p, s, i))
            s->bits[i >> 5] |= 1u << (i & 31);
}

/*---------------------------------------------------------------------------*/

static int i_more(const i_Comp *c)
{
    return c->at < c->n;
}

static uint32_t i_ch(const i_Comp *c, int32_t ahead)
{
    return c->at + ahead < c->n ? c->s[c->at + ahead] : 0;
}

static int i_hexval(uint32_t ch)
{
    if (ch >= '0' && ch <= '9')
        return (int)(ch - '0');
    ch |= 32;
    return ch >= 'a' && ch <= 'f' ? (int)(ch - 'a' + 10) : -1;
}

static int i_hex(i_Comp *c, int digits, uint32_t *v)
{
    int i;
    *v = 0;
    for (i = 0; i < digits; ++i)
    {
        int h = c->at + i < c->n ? i_hexval(c->s[c->at + i]) : -1;
        if (h < 0)
            return 0;
        *v = *v * 16 + (uint32_t)h;
    }
    c->at += digits;
    return 1;
}

/* After a '\': the character the escape is (a class's letter, \b and references are the caller's) */
static uint32_t i_escape(i_Comp *c)
{
    uint32_t ch = c->s[c->at++], v;
    int k;
    switch (ch)
    {
    case 'f':
        return 12;
    case 'n':
        return 10;
    case 'r':
        return 13;
    case 't':
        return 9;
    case 'v':
        return 11;
    case 'x':
        return i_hex(c, 2, &v) ? v : ch;
    case 'u':
        return i_hex(c, 4, &v) ? v : ch;
    case 'c':
        v = i_ch(c, 0) | 32;
        if (v < 'a' || v > 'z')
            return ch;
        c->at++;
        return v & 31;
    default:
        if (ch < '0' || ch > '7')
            return ch;
        /* up to three octal digits, to 377 */
        v = ch - '0';
        for (k = 0; k < 2 && i_ch(c, 0) >= '0' && i_ch(c, 0) <= '7' && v * 8 + (i_ch(c, 0) - '0') <= 255; ++k)
            v = v * 8 + (c->s[c->at++] - '0');
        return v;
    }
}

/*---------------------------------------------------------------------------*/

static int i_isclass(uint32_t ch)
{
    ch |= 32;
    return ch == 'd' || ch == 'w' || ch == 's';
}

/* One of a set's: its character, or a class (then 1, its ranges in) */
static int i_setitem(i_Comp *c, int32_t set, uint32_t *ch)
{
    *ch = c->s[c->at++];
    if (*ch != '\\')
        return 0;
    if (!i_more(c))
    {
        c->err = 5017;
        return 0;
    }
    if (i_isclass(c->s[c->at]))
    {
        *ch = c->s[c->at++];
        i_class(c, set, *ch);
        return 1;
    }
    if (c->s[c->at] == 'b')
    {
        c->at++;
        *ch = 8;
        return 0;
    }
    *ch = i_escape(c);
    return 0;
}

static void i_bracket(i_Comp *c)
{
    int32_t set = i_newset(c), first;
    uint32_t lo, hi;
    if (c->err)
        return;
    if (i_ch(c, 0) == '^')
    {
        c->at++;
        c->p->sets[set].neg = 1;
    }
    for (first = c->at;;)
    {
        int cls;
        if (!i_more(c))
        {
            c->err = 5019;
            return;
        }
        if (c->s[c->at] == ']' && c->at > first)
            break;
        cls = i_setitem(c, set, &lo);
        if (c->err)
            return;
        if (cls)
            continue;
        hi = lo;
        if (i_ch(c, 0) == '-' && c->at + 1 < c->n && c->s[c->at + 1] != ']')
        {
            c->at++;
            if (i_setitem(c, set, &hi) || (!c->err && hi < lo))
                c->err = 5021;
            if (c->err)
                return;
        }
        i_range(c, set, lo, hi);
    }
    c->at++;
    i_setdone(c, set);
    i_emit2(c, OP_SET, set);
}

/*---------------------------------------------------------------------------*/

/* {n} {n,} {n,m} at at: its numbers, the place after it; 0 it is none (its '{' is a character) */
static int32_t i_braces(const i_Comp *c, int32_t *min, int32_t *max)
{
    int32_t at = c->at + 1, k, v[2] = {0, -1};
    for (k = 0; k < 2; ++k)
    {
        int32_t from = at, x = 0;
        while (at < c->n && c->s[at] >= '0' && c->s[at] <= '9')
        {
            if (x < i_MAX / 10 - 1)
                x = x * 10 + (int32_t)(c->s[at] - '0');
            ++at;
        }
        if (at > from)
            v[k] = x;
        else if (k == 0)
            return 0;
        if (at >= c->n)
            return 0;
        if (k == 0)
        {
            if (c->s[at] != ',')
            {
                v[1] = x;
                break;
            }
            ++at;
        }
    }
    if (c->s[at] != '}')
        return 0;
    *min = v[0];
    *max = v[1];
    return at + 1;
}

static void i_alternatives(i_Comp *c);

/*---------------------------------------------------------------------------*/

/* *, +, ? or {n,m} after what is from start on: around it */
static void i_quantifier(i_Comp *c, int32_t start)
{
    uint32_t ch = i_ch(c, 0);
    int32_t min = 0, max = -1, greedy = 1, op, len, *q;
    if (!i_more(c))
        return;
    if (ch == '{')
    {
        int32_t end = i_braces(c, &min, &max);
        if (end == 0)
            return;
        if (max >= 0 && max < min)
        {
            c->err = 5017;
            return;
        }
        c->at = end;
    }
    else if (ch == '*' || ch == '+' || ch == '?')
    {
        min = ch == '+';
        max = ch == '?' ? 1 : -1;
        c->at++;
    }
    else
        return;
    if (i_ch(c, 0) == '?')
    {
        greedy = 0;
        c->at++;
    }
    if (max < 0)
        max = i_MAX;
    len = c->p->n - start;
    op = len > 0 ? c->p->code[start] : OP_END;
    if ((len == 2 && (op == OP_CHAR || op == OP_SET)) || (len == 1 && op == OP_ANY))
    {
        q = i_insert(c, start, 4);
        if (q == NULL)
            return;
        q[0] = OP_RUN;
        q[1] = min;
        q[2] = max;
        q[3] = greedy;
        return;
    }
    q = i_insert(c, start, 4);
    if (q == NULL)
        return;
    q[0] = OP_INIT;
    q[1] = c->p->nloops;
    q[2] = OP_JMP;
    q[3] = 2 + len;
    q = i_insert(c, c->p->n, 6);
    if (q == NULL)
        return;
    q[0] = OP_LOOP;
    q[1] = c->p->nloops++;
    q[2] = min;
    q[3] = max;
    q[4] = greedy;
    q[5] = -len;
}

/*---------------------------------------------------------------------------*/

static void i_group(i_Comp *c)
{
    int32_t look = -1, neg = 0, at = 0, group = -1;
    if (++c->depth > i_DEEP)
    {
        c->err = 7;
        return;
    }
    if (i_ch(c, 0) == '?')
    {
        uint32_t k = i_ch(c, 1);
        if (k != ':' && k != '=' && k != '!')
        {
            c->err = 5017;
            return;
        }
        c->at += 2;
        if (k != ':')
        {
            int32_t *q;
            neg = k == '!';
            look = c->p->nlooks++;
            at = c->p->n;
            q = i_insert(c, at, 4);
            if (q == NULL)
                return;
            q[0] = OP_LOOK;
            q[1] = look;
            q[2] = neg;
            q[3] = 0;
        }
    }
    else
    {
        group = ++c->p->ngroups;
        i_emit2(c, OP_SAVE, group * 2);
    }
    i_alternatives(c);
    if (c->err)
        return;
    if (i_ch(c, 0) != ')')
    {
        c->err = 5020;
        return;
    }
    c->at++;
    if (group >= 0)
        i_emit2(c, OP_SAVE, group * 2 + 1);
    if (look >= 0)
    {
        int32_t *q = i_insert(c, c->p->n, 3);
        if (q == NULL)
            return;
        q[0] = OP_LOOKEND;
        q[1] = look;
        q[2] = neg;
        c->p->code[at + 3] = c->p->n - at;
    }
    c->depth--;
}

/*---------------------------------------------------------------------------*/

static void i_backslash(i_Comp *c)
{
    uint32_t ch;
    if (!i_more(c))
    {
        c->err = 5017;
        return;
    }
    ch = c->s[c->at];
    if (i_isclass(ch))
    {
        int32_t set = i_newset(c);
        c->at++;
        if (c->err)
            return;
        i_class(c, set, ch);
        i_setdone(c, set);
        i_emit2(c, OP_SET, set);
        return;
    }
    if (ch >= '1' && ch <= '9' && !(ch <= '3' && i_ch(c, 1) >= '0' && i_ch(c, 1) <= '7' && i_ch(c, 2) >= '0' && i_ch(c, 2) <= '7'))
    {
        /* a group's number: as many digits as groups have begun (\101 is an A whatever there are) */
        int32_t v = 0, at = c->at;
        while (at < c->n && c->s[at] >= '0' && c->s[at] <= '9' && v * 10 + (int32_t)(c->s[at] - '0') <= c->p->ngroups)
            v = v * 10 + (int32_t)(c->s[at++] - '0');
        if (v > 0)
        {
            c->at = at;
            i_emit2(c, OP_BACK, v);
            return;
        }
    }
    ch = i_escape(c);
    i_emit2(c, OP_CHAR, (int32_t)(c->p->icase ? i_up(ch) : ch));
}

/*---------------------------------------------------------------------------*/

static void i_sequence(i_Comp *c)
{
    while (!c->err && i_more(c))
    {
        uint32_t ch = c->s[c->at];
        int32_t start = c->p->n, x, y;
        if (ch == '|' || ch == ')')
            return;
        if (ch == '*' || ch == '+' || ch == '?' || (ch == '{' && i_braces(c, &x, &y) != 0))
        {
            c->err = ch == '{' && y >= 0 && y < x ? 5017 : 5018;
            return;
        }
        c->at++;
        if (ch == '^' || ch == '$')
        {
            i_emit(c, ch == '^' ? OP_BOL : OP_EOL);
            continue;
        }
        if (ch == '\\' && ((i_ch(c, 0) == 'b') || (i_ch(c, 0) == 'B')))
        {
            i_emit(c, i_ch(c, 0) == 'b' ? OP_WORDB : OP_NOTWORDB);
            c->at++;
            continue;
        }
        if (ch == '.')
            i_emit(c, OP_ANY);
        else if (ch == '[')
            i_bracket(c);
        else if (ch == '(')
            i_group(c);
        else if (ch == '\\')
            i_backslash(c);
        else
            i_emit2(c, OP_CHAR, (int32_t)(c->p->icase ? i_up(ch) : ch));
        if (!c->err)
            i_quantifier(c, start);
    }
}

/*---------------------------------------------------------------------------*/

/* a|b|c: SPLIT to b; a; JMP to the end; SPLIT to c; b; JMP to the end; c */
static void i_alternatives(i_Comp *c)
{
    int32_t start = c->p->n, last = -1;
    i_sequence(c);
    while (!c->err && i_ch(c, 0) == '|' && i_more(c))
    {
        int32_t *q = i_insert(c, start, 2);
        if (q == NULL)
            return;
        q[0] = OP_SPLIT;
        q[1] = c->p->n + 2 - start;
        i_emit2(c, OP_JMP, last); /* (till the end is known: the JMP before it) */
        if (c->err)
            return;
        last = c->p->n - 2;
        c->at++;
        start = c->p->n;
        i_sequence(c);
    }
    while (last >= 0 && !c->err)
    {
        int32_t before = c->p->code[last + 1];
        c->p->code[last + 1] = c->p->n - last;
        last = before;
    }
}

/*---------------------------------------------------------------------------*/

static i_Prog *i_compile(const uint32_t *s, int32_t n, int icase, int multi, int *err)
{
    i_Comp c;
    memset(&c, 0, sizeof(c));
    c.p = calloc(1, sizeof(i_Prog));
    if (c.p == NULL)
    {
        *err = 7;
        return NULL;
    }
    c.p->icase = icase;
    c.p->multi = multi;
    c.s = s;
    c.n = n;
    i_alternatives(&c);
    if (!c.err && i_more(&c))
        c.err = 5017; /* a ')' too many */
    i_emit(&c, OP_END);
    if (c.err)
    {
        i_progfree(c.p);
        c.p = NULL;
    }
    *err = c.err;
    return c.p;
}

/*===========================================================================*/
/* The match                                                                 */
/*===========================================================================*/

static void i_push(i_Run *r, int32_t k, int32_t x, int32_t y, int32_t z)
{
    i_Back *b;
    if (r->sp == r->cap)
    {
        int32_t cap = r->cap > 0 ? r->cap * 2 : 64;
        i_Back *more = cap < i_MAX / 8 ? realloc(r->st, sizeof(i_Back) * (size_t)cap) : NULL;
        if (more == NULL)
        {
            r->nomem = 1;
            return;
        }
        r->st = more;
        r->cap = cap;
    }
    b = &r->st[r->sp++];
    b->k = k;
    b->x = x;
    b->y = y;
    b->z = z;
    r->live += k != K_REG;
}

static void i_setreg(i_Run *r, int32_t reg, int32_t v)
{
    if (r->live > 0 && r->reg[reg] != v)
        i_push(r, K_REG, reg, r->reg[reg], 0);
    r->reg[reg] = v;
}

/*---------------------------------------------------------------------------*/

/* The character at i is what the one-character operation op takes */
static int i_one(const i_Prog *p, const i_Text *t, const int32_t *op, int32_t i)
{
    uint32_t ch = i_AT(t, i);
    switch (op[0])
    {
    case OP_CHAR:
        return ch == (uint32_t)op[1] || (p->icase && i_up(ch) == (uint32_t)op[1]);
    case OP_ANY:
        return ch != 10;
    default:
    {
        const i_Set *s = &p->sets[op[1]];
        return ch < 128 ? (int)((s->bits[ch >> 5] >> (ch & 31)) & 1) : i_inset(p, s, ch);
    }
    }
}

static int i_wordb(const i_Text *t, int32_t at)
{
    int a = at > 0 && i_word(i_AT(t, at - 1)), b = at < t->n && i_word(i_AT(t, at));
    return a != b;
}

/*---------------------------------------------------------------------------*/

/* The program from the text's position at: 1 it matches, its groups in the registers */
static int i_match(i_Run *r, int32_t at)
{
    const i_Prog *p = r->p;
    const i_Text *t = r->t;
    int32_t loops = (p->ngroups + 1) * 2, began = loops + p->nloops * 2, pc = 0, i;
    for (i = 0; i < loops; ++i)
        r->reg[i] = -1;
    r->sp = 0;
    r->live = 0;
    r->reg[0] = at;
    for (;;)
    {
        const int32_t *op = p->code + pc;
        if (r->nomem)
            return 0;
        switch (op[0])
        {
        case OP_END:
            r->reg[1] = at;
            return 1;
        case OP_CHAR:
        case OP_SET:
            if (at >= t->n || !i_one(p, t, op, at))
                goto back;
            ++at;
            pc += 2;
            continue;
        case OP_ANY:
            if (at >= t->n || !i_one(p, t, op, at))
                goto back;
            ++at;
            ++pc;
            continue;
        case OP_BOL:
            if (at > 0 && !(p->multi && (i_AT(t, at - 1) == 10 || i_AT(t, at - 1) == 13)))
                goto back;
            ++pc;
            continue;
        case OP_EOL:
            if (at < t->n && !(p->multi && (i_AT(t, at) == 10 || i_AT(t, at) == 13)))
                goto back;
            ++pc;
            continue;
        case OP_WORDB:
        case OP_NOTWORDB:
            if (i_wordb(t, at) != (op[0] == OP_WORDB))
                goto back;
            ++pc;
            continue;
        case OP_SAVE:
            if ((op[1] & 1) == 0)
                i_setreg(r, began + op[1] / 2, at);
            else
            {
                i_setreg(r, op[1] - 1, r->reg[began + op[1] / 2]);
                i_setreg(r, op[1], at);
            }
            pc += 2;
            continue;
        case OP_BACK:
        {
            int32_t from = r->reg[op[1] * 2], len = r->reg[op[1] * 2 + 1] - from;
            if (len > t->n - at)
                goto back;
            for (i = 0; i < len; ++i)
            {
                uint32_t a = i_AT(t, from + i), b = i_AT(t, at + i);
                if (a != b && !(p->icase && i_up(a) == i_up(b)))
                    goto back;
            }
            at += len;
            pc += 2;
            continue;
        }
        case OP_SPLIT:
            i_push(r, K_ALT, pc + op[1], at, 0);
            pc += 2;
            continue;
        case OP_JMP:
            pc += op[1];
            continue;
        case OP_RUN:
        {
            int32_t n = 0, min = op[1], most = op[2] < t->n - at ? op[2] : t->n - at, len = op[4] == OP_ANY ? 1 : 2;
            if (most < min)
                goto back;
            if (!op[3])
                most = min;
            while (n < most && i_one(p, t, op + 4, at + n))
                ++n;
            if (n < min)
                goto back;
            if (op[3])
            {
                if (n > min)
                    i_push(r, K_MORE, pc, at + n, at + min);
            }
            else if (op[2] > min)
                i_push(r, K_LESS, pc, at + n, op[2] - min);
            at += n;
            pc += 4 + len;
            continue;
        }
        case OP_INIT:
            i_setreg(r, loops + op[1] * 2, 0);
            pc += 2;
            continue;
        case OP_LOOP:
        {
            int32_t c = r->reg[loops + op[1] * 2];
            /* (a round that took nothing is the last) */
            if (c > 0 && r->reg[loops + op[1] * 2 + 1] == at)
                pc += 6;
            else if (c < op[2])
                goto round;
            else if (c >= op[3])
                pc += 6;
            else if (op[4])
            {
                i_push(r, K_ALT, pc + 6, at, 0);
                goto round;
            }
            else
            {
                i_push(r, K_ITER, pc, at, 0);
                pc += 6;
            }
            continue;
        }
        case OP_LOOK:
            r->look[op[1]] = r->sp;
            i_push(r, K_LOOK, pc, at, 0);
            pc += 4;
            continue;
        case OP_LOOKEND:
        {
            int32_t from = r->look[op[1]], k;
            at = r->st[from].y;
            if (op[2])
            {
                /* what must not be there is: back to before it, and further */
                while (r->sp > from)
                {
                    i_Back *b = &r->st[--r->sp];
                    if (b->k == K_REG)
                        r->reg[b->x] = b->y;
                    else
                        r->live--;
                }
                goto back;
            }
            /* found: no other way of finding it is tried, its groups stay */
            for (i = k = from; i < r->sp; ++i)
            {
                if (r->st[i].k == K_REG)
                    r->st[k++] = r->st[i];
                else
                    r->live--;
            }
            r->sp = k;
            pc += 3;
            continue;
        }
        }
    round:
        /* one more round of the loop at pc */
        op = p->code + pc;
        i_setreg(r, loops + op[1] * 2, r->reg[loops + op[1] * 2] + 1);
        i_setreg(r, loops + op[1] * 2 + 1, at);
        pc += op[5];
        continue;
    back:
        for (;;)
        {
            i_Back *b;
            if (r->sp == 0)
                return 0;
            b = &r->st[--r->sp];
            if (b->k == K_REG)
            {
                r->reg[b->x] = b->y;
                continue;
            }
            r->live--;
            pc = b->x;
            at = b->y;
            if (b->k == K_ALT)
                break;
            op = p->code + pc;
            if (b->k == K_ITER)
                goto round;
            if (b->k == K_LOOK)
            {
                if (!op[2])
                    continue;
                pc += op[3];
                break;
            }
            if (b->k == K_MORE)
            {
                int32_t least = b->z, next = pc + 4 + (op[4] == OP_ANY ? 1 : 2);
                --at;
                /* (a character that must follow: only where it does) */
                if (p->code[next] == OP_CHAR && !p->icase)
                {
                    while (at > least && (at >= t->n || i_AT(t, at) != (uint32_t)p->code[next + 1]))
                        --at;
                }
                if (at > least)
                    i_push(r, K_MORE, pc, at, least);
                pc = next;
                break;
            }
            /* K_LESS */
            if (at < t->n && i_one(p, t, op + 4, at))
            {
                int32_t left = b->z - 1;
                ++at;
                if (left > 0)
                    i_push(r, K_LESS, pc, at, left);
                pc += 4 + (op[4] == OP_ANY ? 1 : 2);
                break;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

/* The first match from from on: 1 there is one */
static int i_search(i_Run *r, int32_t from)
{
    const int32_t *code = r->p->code;
    int32_t at;
    for (at = from; at <= r->t->n; ++at)
    {
        if (code[0] == OP_CHAR)
        {
            while (at < r->t->n && !i_one(r->p, r->t, code, at))
                ++at;
            if (at >= r->t->n)
                return 0;
        }
        else if (code[0] == OP_BOL && !r->p->multi && at > 0)
            return 0;
        if (i_match(r, at))
            return 1;
        if (r->nomem)
            return 0;
    }
    return 0;
}

/*===========================================================================*/
/* The objects                                                               */
/*===========================================================================*/

typedef struct
{
    GxObj base;
    GxStr pattern;
    gxbool global;
    gxbool icase;
    gxbool multi;
    i_Prog *prog; /* the pattern's; NULL: to be made */
} i_Re;

typedef struct
{
    GxObj base;
    GxStr value;
    int32_t at;
    int32_t len;
    int32_t n;
    GxVar *sub; /* n of them: a String, or Empty for a group that took no part */
} i_Match;

typedef struct
{
    GxObj base;
    int32_t n;
    GxVar *m; /* the i_Match'es */
} i_Matches;

typedef struct
{
    GxObj base;
    GxObj *match;
} i_Subs;

/*---------------------------------------------------------------------------*/

static int i_text(i_Text *t, GxStr s)
{
    const char *p = gx_cstr(s);
    int32_t len = s != NULL ? s->len : 0, i;
    memset(t, 0, sizeof(*t));
    t->b = (const unsigned char *)p;
    t->n = len;
    for (i = 0; i < len && t->b[i] < 128; ++i)
        ;
    if (i == len)
        return 1;
    t->c = malloc(sizeof(uint32_t) * (size_t)len);
    t->off = malloc(sizeof(int32_t) * ((size_t)len + 1));
    if (t->c == NULL || t->off == NULL)
    {
        free(t->c);
        free(t->off);
        return 0;
    }
    for (i = 0, t->n = 0; i < len; ++t->n)
    {
        t->off[t->n] = i;
        i += i_decode(p + i, &t->c[t->n]);
    }
    t->off[t->n] = len;
    return 1;
}

static void i_textfree(i_Text *t)
{
    free(t->c);
    free(t->off);
}

static int32_t i_byte(const i_Text *t, int32_t at)
{
    return t->off != NULL ? t->off[at] : at;
}

static GxStr i_part(const i_Text *t, int32_t from, int32_t to)
{
    int32_t a = i_byte(t, from), b = i_byte(t, to);
    return b > a ? gx_snew((const char *)t->b + a, b - a) : NULL;
}

/*---------------------------------------------------------------------------*/

GX_NORETURN static void i_fail(int err)
{
    switch (err)
    {
    case 5018:
        gx_errtext(err, "Unexpected quantifier");
    case 5019:
        gx_errtext(err, "Expected ']' in regular expression");
    case 5020:
        gx_errtext(err, "Expected ')' in regular expression");
    case 5021:
        gx_errtext(err, "Invalid range in character set");
    case 5017:
        gx_errtext(err, "Syntax error in regular expression");
    default:
        gx_err(err);
    }
}

static void i_dirty(i_Re *re)
{
    i_progfree(re->prog);
    re->prog = NULL;
}

/* The pattern made, a text ready for it */
static void i_ready(i_Re *re, GxStr s, i_Text *t, i_Run *r)
{
    if (re->prog == NULL)
    {
        i_Text pt;
        uint32_t *c;
        int32_t i;
        int err;
        if (!i_text(&pt, re->pattern))
            gx_err(7);
        c = malloc(sizeof(uint32_t) * ((size_t)pt.n + 1));
        if (c == NULL)
        {
            i_textfree(&pt);
            gx_err(7);
        }
        for (i = 0; i < pt.n; ++i)
            c[i] = i_AT(&pt, i);
        re->prog = i_compile(c, pt.n, re->icase != 0, re->multi != 0, &err);
        free(c);
        i_textfree(&pt);
        if (re->prog == NULL)
            i_fail(err);
    }
    if (!i_text(t, s))
        gx_err(7);
    memset(r, 0, sizeof(*r));
    r->p = re->prog;
    r->t = t;
    r->reg = malloc(sizeof(int32_t) * (3 * (size_t)(re->prog->ngroups + 1) + 2 * (size_t)re->prog->nloops));
    r->look = malloc(sizeof(int32_t) * (size_t)(re->prog->nlooks + 1));
    if (r->reg == NULL || r->look == NULL)
    {
        free(r->reg);
        free(r->look);
        i_textfree(t);
        gx_err(7);
    }
}

static void i_done(i_Text *t, i_Run *r)
{
    int nomem = r->nomem;
    free(r->reg);
    free(r->look);
    free(r->st);
    i_textfree(t);
    if (nomem)
        gx_err(7);
}

/*---------------------------------------------------------------------------*/

static void i_match_fields(GxObj *o)
{
    i_Match *m = (i_Match *)o;
    int32_t i;
    gx_sfree(&m->value);
    for (i = 0; i < m->n; ++i)
        gx_vfree(&m->sub[i]);
    free(m->sub);
}

static void i_matches_fields(GxObj *o)
{
    i_Matches *m = (i_Matches *)o;
    int32_t i;
    for (i = 0; i < m->n; ++i)
        gx_vfree(&m->m[i]);
    free(m->m);
}

static void i_subs_fields(GxObj *o)
{
    gx_ofree(&((i_Subs *)o)->match);
}

/*---------------------------------------------------------------------------*/

/* Item(i), Count and For Each of n Variants, from 0 */
static int i_items(int32_t n, GxVar *v, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    if (!(kind & (GX_GET | GX_METHOD)))
        return 0;
    if (gx_ieq(name, "Item") && nargs == 1)
    {
        int64_t i = gx_v2ll(args[0]);
        if (i < 0 || i >= n)
            gx_err(5);
        gx_vset(result, v[i]);
        return 1;
    }
    if (gx_ieq(name, "Count") && nargs == 0)
    {
        *result = gx_vfromi(n, GXV_LONG);
        return 1;
    }
    if (gx_ieq(name, "_NewEnum") && nargs == 0)
    {
        result->vt = GXV_ARRAY | GXV_VARIANT;
        result->u.a = gx_varray(n, v);
        return 1;
    }
    return 0;
}

static int i_subs_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Match *m = (i_Match *)((i_Subs *)o)->match;
    return i_items(m->n, m->sub, name, kind, nargs, args, result);
}

static int i_matches_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Matches *m = (i_Matches *)o;
    return i_items(m->n, m->m, name, kind, nargs, args, result);
}

const GxClass gx_submatches_class = {"ISubMatches", sizeof(i_Subs), NULL, NULL, i_subs_fields, i_subs_invoke, NULL};

static int i_match_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Match *m = (i_Match *)o;
    (void)args;
    if (!(kind & (GX_GET | GX_METHOD)) || nargs != 0)
        return 0;
    if (gx_ieq(name, "Value"))
        *result = gx_vfroms(m->value);
    else if (gx_ieq(name, "FirstIndex"))
        *result = gx_vfromi(m->at, GXV_LONG);
    else if (gx_ieq(name, "Length"))
        *result = gx_vfromi(m->len, GXV_LONG);
    else if (gx_ieq(name, "SubMatches"))
    {
        i_Subs *s = (i_Subs *)gx_onew(&gx_submatches_class);
        s->match = gx_oref(o);
        result->vt = GXV_OBJECT;
        result->u.o = s;
    }
    else
        return 0;
    return 1;
}

const GxClass gx_match_class = {"IMatch2", sizeof(i_Match), NULL, NULL, i_match_fields, i_match_invoke, NULL};
const GxClass gx_matches_class = {"IMatchCollection2", sizeof(i_Matches), NULL, NULL, i_matches_fields, i_matches_invoke, NULL};

/*---------------------------------------------------------------------------*/

static GxObj *i_matchof(const i_Run *r)
{
    i_Match *m = (i_Match *)gx_onew(&gx_match_class);
    int32_t i;
    m->at = r->reg[0];
    m->len = r->reg[1] - r->reg[0];
    m->value = i_part(r->t, r->reg[0], r->reg[1]);
    m->n = r->p->ngroups;
    m->sub = i_alloc(sizeof(GxVar) * ((size_t)m->n + 1));
    memset(m->sub, 0, sizeof(GxVar) * ((size_t)m->n + 1));
    for (i = 0; i < m->n; ++i)
    {
        int32_t a = r->reg[i * 2 + 2], b = r->reg[i * 2 + 3];
        if (a >= 0 && b >= a)
        {
            m->sub[i].vt = GXV_STRING;
            m->sub[i].u.s = i_part(r->t, a, b);
        }
    }
    return (GxObj *)m;
}

/*---------------------------------------------------------------------------*/

static GxObj *i_execute(i_Re *re, GxStr s)
{
    i_Matches *all;
    i_Text t;
    i_Run r;
    int32_t at = 0, cap = 0;
    i_ready(re, s, &t, &r);
    all = (i_Matches *)gx_onew(&gx_matches_class);
    while (i_search(&r, at))
    {
        if (all->n == cap)
        {
            GxVar *more = realloc(all->m, sizeof(GxVar) * (size_t)(cap * 2 + 8));
            if (more == NULL)
            {
                r.nomem = 1;
                break;
            }
            all->m = more;
            cap = cap * 2 + 8;
        }
        memset(&all->m[all->n], 0, sizeof(GxVar));
        all->m[all->n].vt = GXV_OBJECT;
        all->m[all->n].u.o = i_matchof(&r);
        all->n++;
        at = r.reg[1] + (r.reg[1] == r.reg[0]);
        if (!re->global)
            break;
    }
    if (r.nomem)
    {
        GxObj *o = (GxObj *)all;
        gx_ofree(&o);
    }
    i_done(&t, &r);
    return (GxObj *)all;
}

/*---------------------------------------------------------------------------*/

typedef struct
{
    char *p;
    int32_t n;
    int32_t cap;
    int nomem;
} i_Out;

static void i_put(i_Out *o, const char *s, int32_t n)
{
    if (n <= 0 || o->nomem)
        return;
    if (o->n + n > o->cap)
    {
        int32_t cap = (o->n + n) * 2 + 64;
        char *more = realloc(o->p, (size_t)cap);
        if (more == NULL)
        {
            o->nomem = 1;
            return;
        }
        o->p = more;
        o->cap = cap;
    }
    memcpy(o->p + o->n, s, (size_t)n);
    o->n += n;
}

static void i_putpart(i_Out *o, const i_Text *t, int32_t from, int32_t to)
{
    if (from >= 0 && to > from)
        i_put(o, (const char *)t->b + i_byte(t, from), i_byte(t, to) - i_byte(t, from));
}

/* What stands for a match: with, its $1 to $99, $&, $`, $', $_, $+ and $$ replaced */
static void i_putwith(i_Out *o, const i_Run *r, const char *w, int32_t n)
{
    const i_Text *t = r->t;
    int32_t i, groups = r->p->ngroups;
    for (i = 0; i < n; ++i)
    {
        char c = i + 1 < n ? w[i + 1] : '\0';
        int32_t from = i, g = -1;
        if (w[i] != '$')
        {
            while (i + 1 < n && w[i + 1] != '$')
                ++i;
            i_put(o, w + from, i - from + 1);
            continue;
        }
        if (c >= '0' && c <= '9')
        {
            int32_t two = i + 2 < n && w[i + 2] >= '0' && w[i + 2] <= '9' ? (c - '0') * 10 + (w[i + 2] - '0') : 0;
            if (two > 0 && two <= groups)
            {
                g = two;
                i += 2;
            }
            else if (c > '0' && c - '0' <= groups)
            {
                g = c - '0';
                ++i;
            }
        }
        else if (c == '+')
        {
            g = groups;
            ++i;
        }
        if (g > 0)
            i_putpart(o, t, r->reg[g * 2], r->reg[g * 2 + 1]);
        else if (g == 0)
            i_putpart(o, t, r->reg[0], r->reg[1]); /* ($+ of a pattern with no groups) */
        else if (c == '&')
            i_putpart(o, t, r->reg[0], r->reg[1]), ++i;
        else if (c == '`')
            i_putpart(o, t, 0, r->reg[0]), ++i;
        else if (c == '\'')
            i_putpart(o, t, r->reg[1], t->n), ++i;
        else if (c == '_')
            i_putpart(o, t, 0, t->n), ++i;
        else
        {
            i_put(o, "$", 1);
            i += c == '$';
        }
    }
}

static GxStr i_replace(i_Re *re, GxStr s, GxStr with)
{
    i_Text t;
    i_Run r;
    i_Out o;
    int32_t at = 0, last = 0;
    GxStr res = NULL;
    memset(&o, 0, sizeof(o));
    i_ready(re, s, &t, &r);
    while (i_search(&r, at))
    {
        i_putpart(&o, &t, last, r.reg[0]);
        i_putwith(&o, &r, gx_cstr(with), with != NULL ? with->len : 0);
        last = r.reg[1];
        at = last + (r.reg[1] == r.reg[0]);
        if (!re->global)
            break;
    }
    i_putpart(&o, &t, last, t.n);
    if (o.nomem)
        r.nomem = 1;
    if (!r.nomem && o.n > 0)
        res = gx_snew(o.p, o.n);
    free(o.p);
    i_done(&t, &r);
    return res;
}

/*---------------------------------------------------------------------------*/

static void i_re_fields(GxObj *o)
{
    i_Re *re = (i_Re *)o;
    gx_sfree(&re->pattern);
    i_dirty(re);
}

static int i_re_invoke(GxObj *o, const char *name, int32_t kind, int32_t nargs, GxVar *args, GxVar *result)
{
    i_Re *re = (i_Re *)o;
    int get = (kind & (GX_GET | GX_METHOD)) != 0 && nargs == 0, let = (kind & GX_LET) != 0 && nargs == 1;
    gxbool *flag = gx_ieq(name, "Global") ? &re->global : gx_ieq(name, "IgnoreCase") ? &re->icase : gx_ieq(name, "MultiLine") ? &re->multi : NULL;
    if (flag != NULL)
    {
        if (get)
            *result = gx_vfromb(*flag);
        else if (let)
        {
            *flag = gx_v2b(args[0]);
            if (flag != &re->global)
                i_dirty(re);
        }
        return get || let;
    }
    if (gx_ieq(name, "Pattern"))
    {
        if (get)
            *result = gx_vfroms(re->pattern);
        else if (let)
        {
            GxStr s = gx_v2s(args[0]);
            gx_smove(&re->pattern, &s);
            i_dirty(re);
        }
        return get || let;
    }
    if (!(kind & GX_METHOD))
        return 0;
    if ((gx_ieq(name, "Test") || gx_ieq(name, "Execute")) && nargs == 1)
    {
        /* (the text's own reference: an error leaves none behind when it is a String already) */
        GxStr s = args[0].vt == GXV_STRING ? args[0].u.s : NULL, made = NULL;
        i_Text t;
        i_Run r;
        if (args[0].vt != GXV_STRING)
            s = made = gx_v2s(args[0]);
        if (gx_ieq(name, "Test"))
        {
            int found;
            i_ready(re, s, &t, &r);
            found = i_search(&r, 0);
            i_done(&t, &r);
            *result = gx_vfromb(GX_B(found));
        }
        else
        {
            GxObj *all = i_execute(re, s);
            result->vt = GXV_OBJECT;
            result->u.o = all;
        }
        gx_sfree(&made);
        return 1;
    }
    if (gx_ieq(name, "Replace") && nargs == 2)
    {
        GxStr s = gx_v2s(args[0]), with = NULL, res;
        with = gx_v2s(args[1]);
        res = i_replace(re, s, with);
        gx_sfree(&s);
        gx_sfree(&with);
        result->vt = GXV_STRING;
        result->u.s = res;
        return 1;
    }
    return 0;
}

const GxClass gx_regexp_class = {"IRegExp2", sizeof(i_Re), NULL, NULL, i_re_fields, i_re_invoke, NULL};
