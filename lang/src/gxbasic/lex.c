/*
 * AES-X
 * gxBasic: tokens
 */

#include "gxbasic.inl"
#include <stdlib.h>
#include <string.h>

static const char *i_KEYWORDS[KW_LAST - KW_AND] = {
    "And", "As", "Boolean", "ByRef", "Byte", "ByVal", "Call", "Case", "Const", "Currency", "Date", "Declare", "Dim", "Do",
    "Double", "Each", "Else", "ElseIf", "End", "Enum", "Eqv", "Erase", "Exit", "False", "For", "Friend", "Function",
    "Global", "GoSub", "GoTo", "If", "Imp", "In", "Integer", "Is", "Let", "Like", "Long", "LongLong", "Loop", "Me",
    "Mod", "New", "Next", "Not", "Nothing", "Object", "On", "Option", "Optional", "Or", "ParamArray", "Preserve",
    "Print", "Private", "Property", "Public", "ReDim", "Resume", "Return", "Select", "Set", "Single", "Static",
    "Step", "Stop", "String", "Sub", "Then", "To", "True", "Type", "Until", "Variant", "Wend", "While", "With", "Xor"};

/*---------------------------------------------------------------------------*/

const char *gx_kwname(int kind)
{
    if (kind >= KW_AND && kind < KW_LAST)
        return i_KEYWORDS[kind - KW_AND];
    switch (kind)
    {
    case TK_EOF:
        return "end of file";
    case TK_EOL:
        return "end of line";
    case TK_COLON:
        return "':'";
    case TK_ID:
        return "a name";
    case TK_INT:
    case TK_FLOAT:
        return "a number";
    case TK_STR:
        return "a string";
    case TK_LPAREN:
        return "'('";
    case TK_RPAREN:
        return "')'";
    case TK_COMMA:
        return "','";
    case TK_EQ:
        return "'='";
    default:
        return "an operator";
    }
}

/*---------------------------------------------------------------------------*/

static int i_keyword(const char *s, int len)
{
    int k;
    for (k = 0; k < KW_LAST - KW_AND; ++k)
    {
        const char *w = i_KEYWORDS[k];
        int j;
        for (j = 0; j < len && w[j] != '\0'; ++j)
        {
            char a = s[j], b = w[j];
            if (a >= 'A' && a <= 'Z')
                a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z')
                b = (char)(b - 'A' + 'a');
            if (a != b)
                break;
        }
        if (j == len && w[j] == '\0')
            return KW_AND + k;
    }
    return TK_ID;
}

/*---------------------------------------------------------------------------*/

static int i_idchar(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || (unsigned char)c >= 0x80;
}

/*---------------------------------------------------------------------------*/

static int i_digit(char c, int radix)
{
    if (c >= '0' && c <= '9')
        return c - '0' < radix ? c - '0' : -1;
    if (radix == 16 && c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (radix == 16 && c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

/*---------------------------------------------------------------------------*/

typedef struct _lexer_t Lexer;
struct _lexer_t
{
    NBasic *nb;
    Module *mod;
    const char *p;
    const char *end;
    const char *linestart;
    int line;
    Vec toks;
    int ntoks;
    int cap;
    Tok *arr;
    int bol;        /* no token yet on this line */
    int dir;        /* lexing a #If line: its tokens from here */
    int ncond;      /* #If ... #End If, nested */
    uint8_t cond[32]; /* each level: 1 its code is in, 2 a branch was taken, 4 the outer code is in, 8 after #Else */
    Vec consts;     /* GxDefine: #Const of the module */
};

/*---------------------------------------------------------------------------*/

static Tok *i_tok(Lexer *lx, int kind, const char *at, int space)
{
    Tok *t;
    if (lx->ntoks == lx->cap)
    {
        int cap = lx->cap ? lx->cap * 2 : 1024;
        Tok *arr = ar_alloc(lx->nb, sizeof(Tok) * (size_t)cap);
        if (lx->ntoks > 0)
            memcpy(arr, lx->arr, sizeof(Tok) * (size_t)lx->ntoks);
        lx->arr = arr;
        lx->cap = cap;
    }
    t = &lx->arr[lx->ntoks++];
    memset(t, 0, sizeof(Tok));
    t->kind = kind;
    t->line = lx->line;
    t->col = (int)(at - lx->linestart) + 1;
    t->space = (uint8_t)space;
    lx->bol = 0;
    return t;
}

/*---------------------------------------------------------------------------*/

static int i_last_kind(const Lexer *lx)
{
    return lx->ntoks > 0 ? lx->arr[lx->ntoks - 1].kind : TK_EOL;
}

/*---------------------------------------------------------------------------*/

/* Integer literals: Integer when they fit, then Long, then Double, as VB6 types them */
static void i_number(Lexer *lx, int space)
{
    const char *s = lx->p;
    Tok *t;
    if (*s == '&')
    {
        int radix = 8;
        uint64_t u = 0;
        int digits = 0, over = 0;
        const char *q = s + 1;
        if (*q == 'H' || *q == 'h')
            radix = 16, ++q;
        else if (*q == 'O' || *q == 'o')
            ++q;
        while (i_digit(*q, radix) >= 0)
        {
            if (u >> 60)
                over = 1;
            u = u * (uint64_t)radix + (uint64_t)i_digit(*q, radix);
            digits++;
            ++q;
        }
        t = i_tok(lx, TK_INT, s, space);
        if (digits == 0 || over)
            gx_error(lx->nb, lx->mod, t->line, t->col, "invalid number");
        if (*q == '%' || *q == '&' || *q == '^')
            t->suffix = *q++;
        if (t->suffix == '^' || (t->suffix == 0 && u > 0xFFFFFFFFu))
            t->ty = TY_LONGLONG, t->i = (int64_t)u;
        else if (t->suffix == '&' || (t->suffix == 0 && u > 0xFFFF))
            t->ty = TY_LONG, t->i = (int32_t)(uint32_t)u;
        else
            t->ty = TY_INTEGER, t->i = (int16_t)(uint16_t)u;
        if ((t->ty == TY_INTEGER && u > 0xFFFF) || (t->ty == TY_LONG && u > 0xFFFFFFFFu))
            gx_error(lx->nb, lx->mod, t->line, t->col, "overflow");
        lx->p = q;
        return;
    }
    else
    {
        const char *q = s;
        int isfloat = 0;
        char buf[128];
        int n = 0;
        while (*q >= '0' && *q <= '9')
            ++q;
        if (*q == '.' && q[1] >= '0' && q[1] <= '9')
        {
            isfloat = 1;
            ++q;
            while (*q >= '0' && *q <= '9')
                ++q;
        }
        else if (*q == '.' && q > s)
        {
            isfloat = 1;
            ++q;
        }
        if ((*q == 'E' || *q == 'e' || *q == 'D' || *q == 'd') &&
            ((q[1] >= '0' && q[1] <= '9') || ((q[1] == '+' || q[1] == '-') && q[2] >= '0' && q[2] <= '9')))
        {
            isfloat = 1;
            q += 2;
            while (*q >= '0' && *q <= '9')
                ++q;
        }

        for (; s < q && n < (int)sizeof(buf) - 1; ++s)
            buf[n++] = (*s == 'D' || *s == 'd') ? 'E' : *s;
        buf[n] = '\0';
        t = i_tok(lx, TK_INT, lx->p, space);
        if (*q != '\0' && strchr("%&!#@^", *q) != NULL && !i_idchar(q[1]))
            t->suffix = *q++;

        t->d = strtod(buf, NULL);
        if (isfloat || t->suffix == '!' || t->suffix == '#' || t->suffix == '@' || t->d > 9.2e18)
        {
            t->kind = TK_FLOAT;
            t->ty = t->suffix == '!' ? TY_SINGLE : (t->suffix == '@' ? TY_CURRENCY : TY_DOUBLE);
            if (t->suffix == '%' || t->suffix == '&' || t->suffix == '^')
                gx_error(lx->nb, lx->mod, t->line, t->col, "a type character that does not match the number");
        }
        else
        {
            t->i = strtoll(buf, NULL, 10);
            if (t->suffix == '%')
                t->ty = TY_INTEGER;
            else if (t->suffix == '&')
                t->ty = TY_LONG;
            else if (t->suffix == '^')
                t->ty = TY_LONGLONG;
            else if (t->i <= 32767)
                t->ty = TY_INTEGER;
            else if (t->i <= 2147483647)
                t->ty = TY_LONG;
            else
                t->kind = TK_FLOAT, t->ty = TY_DOUBLE;
            if ((t->ty == TY_INTEGER && t->i > 32767) || (t->ty == TY_LONG && t->i > 2147483647))
                gx_error(lx->nb, lx->mod, t->line, t->col, "overflow");
        }
        lx->p = q;
    }
}

/*---------------------------------------------------------------------------*/

static long i_days(long y, int m, int d)
{
    long era;
    long yoe, doy, doe;
    y -= m <= 2;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

/*---------------------------------------------------------------------------*/

static int i_mdays(long y, int m)
{
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return days[m - 1];
}

/*---------------------------------------------------------------------------*/

/*
 * #m/d/yyyy#, #yyyy-mm-dd#, a time (h:mm[:ss] [AM|PM]) or both, as days since 30 December
 * 1899 (the fraction is the time). 0 when the text is not a date.
 */
static int i_date(const char *s, const char *e, double *out)
{
    long n[3] = {0, 0, 0}, t[3] = {0, 0, 0};
    int nd = 0, nt = 0, ndig0 = 0, pm = -1;
    double v = 0;
    while (s < e)
    {
        if (*s == ' ')
        {
            ++s;
        }
        else if (*s >= '0' && *s <= '9')
        {
            long x = 0;
            int digits = 0;
            while (s < e && *s >= '0' && *s <= '9')
                x = x * 10 + (*s++ - '0'), digits++;
            if (s < e && *s == ':')
            {
                if (nt != 0 || nd == 1 || nd == 2)
                    return 0;
                t[nt++] = x;
                while (s < e && *s == ':')
                {
                    ++s;
                    x = 0;
                    if (s >= e || *s < '0' || *s > '9' || nt == 3)
                        return 0;
                    while (s < e && *s >= '0' && *s <= '9')
                        x = x * 10 + (*s++ - '0');
                    t[nt++] = x;
                }
            }
            else
            {
                if (nd == 3 || nt != 0)
                    return 0;
                if (nd == 0)
                    ndig0 = digits;
                n[nd++] = x;
                if (nd < 3 && (s >= e || (*s != '/' && *s != '-')))
                    return 0;
                if (nd < 3)
                    ++s;
            }
        }
        else if ((s[0] == 'A' || s[0] == 'a' || s[0] == 'P' || s[0] == 'p') && s + 1 < e && (s[1] == 'M' || s[1] == 'm') && nt > 0)
        {
            pm = s[0] == 'P' || s[0] == 'p';
            s += 2;
        }
        else
        {
            return 0;
        }
    }
    if (nd != 0 && nd != 3)
        return 0;
    if (nd == 0 && nt == 0)
        return 0;
    if (nd == 3)
    {
        long y, m, d;
        if (ndig0 >= 3 || n[0] > 31)
            y = n[0], m = n[1], d = n[2];
        else
            m = n[0], d = n[1], y = n[2];
        if (y < 30)
            y += 2000;
        else if (y < 100)
            y += 1900;
        if (m < 1 || m > 12 || d < 1 || d > i_mdays(y, (int)m) || y > 9999)
            return 0;
        v = (double)(i_days(y, (int)m, (int)d) - i_days(1899, 12, 30));
    }
    if (nt != 0)
    {
        double frac;
        if (pm >= 0)
        {
            if (t[0] < 1 || t[0] > 12)
                return 0;
            t[0] = t[0] % 12 + (pm ? 12 : 0);
        }
        if (nt == 1 || t[0] > 23 || t[1] > 59 || t[2] > 59)
            return 0;
        frac = (double)(t[0] * 3600 + t[1] * 60 + t[2]) / 86400.0;
        v = v < 0 ? v - frac : v + frac;
    }
    *out = v;
    return 1;
}

/*---------------------------------------------------------------------------*/

/* The code of every #If level is in */
static int i_active(const Lexer *lx)
{
    return lx->ncond == 0 || (lx->cond[lx->ncond - 1] & 5) == 5;
}

/*---------------------------------------------------------------------------*/

/* #If's constants: #Const of the module, then nbasic_define()'s; others are Empty (0) */
static int64_t i_const_value(Lexer *lx, const char *name)
{
    int i;
    for (i = lx->consts.n - 1; i >= 0; --i)
    {
        GxDefine *d = lx->consts.p[i];
        if (gx_eq(d->name, name))
            return d->value;
    }
    for (i = lx->nb->defines.n - 1; i >= 0; --i)
    {
        GxDefine *d = lx->nb->defines.p[i];
        if (gx_eq(d->name, name))
            return d->value;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/

typedef struct _cexpr_t CExpr;
struct _cexpr_t
{
    Lexer *lx;
    Tok *t;
    Tok *end;
    int bad;
};

static int64_t i_cexpr(CExpr *ce, int level);

/*---------------------------------------------------------------------------*/

static int64_t i_cprimary(CExpr *ce)
{
    Tok *t = ce->t;
    if (t >= ce->end)
    {
        ce->bad = 1;
        return 0;
    }
    ce->t++;
    switch (t->kind)
    {
    case TK_INT:
        return t->i;
    case TK_FLOAT:
        return (int64_t)t->d;
    case KW_TRUE:
        return -1;
    case KW_FALSE:
        return 0;
    case TK_ID:
        return i_const_value(ce->lx, t->text);
    case KW_NOT:
        return ~i_cprimary(ce);
    case TK_MINUS:
        return -i_cprimary(ce);
    case TK_PLUS:
        return i_cprimary(ce);
    case TK_LPAREN:
    {
        int64_t v = i_cexpr(ce, 0);
        if (ce->t < ce->end && ce->t->kind == TK_RPAREN)
            ce->t++;
        else
            ce->bad = 1;
        return v;
    }
    default:
        ce->bad = 1;
        return 0;
    }
}

/*---------------------------------------------------------------------------*/

/* Levels: 0 Imp, Eqv, Xor, Or; 1 And; 2 comparisons; 3 + -; 4 * / \ Mod */
static int64_t i_cexpr(CExpr *ce, int level)
{
    int64_t a = level == 4 ? i_cprimary(ce) : i_cexpr(ce, level + 1);
    while (ce->t < ce->end && !ce->bad)
    {
        int k = ce->t->kind;
        int64_t b;
        if (level == 0 && (k == KW_OR || k == KW_XOR || k == KW_EQV || k == KW_IMP))
            ;
        else if (level == 1 && k == KW_AND)
            ;
        else if (level == 2 && k >= TK_EQ && k <= TK_GE)
            ;
        else if (level == 3 && (k == TK_PLUS || k == TK_MINUS))
            ;
        else if (level == 4 && (k == TK_STAR || k == TK_SLASH || k == TK_BSLASH || k == KW_MOD))
            ;
        else
            break;
        ce->t++;
        b = level == 4 ? i_cprimary(ce) : i_cexpr(ce, level + 1);
        switch (k)
        {
        case KW_OR:
            a = a | b;
            break;
        case KW_XOR:
            a = a ^ b;
            break;
        case KW_EQV:
            a = ~(a ^ b);
            break;
        case KW_IMP:
            a = ~a | b;
            break;
        case KW_AND:
            a = a & b;
            break;
        case TK_EQ:
            a = a == b ? -1 : 0;
            break;
        case TK_NE:
            a = a != b ? -1 : 0;
            break;
        case TK_LT:
            a = a < b ? -1 : 0;
            break;
        case TK_GT:
            a = a > b ? -1 : 0;
            break;
        case TK_LE:
            a = a <= b ? -1 : 0;
            break;
        case TK_GE:
            a = a >= b ? -1 : 0;
            break;
        case TK_PLUS:
            a = a + b;
            break;
        case TK_MINUS:
            a = a - b;
            break;
        case TK_STAR:
            a = a * b;
            break;
        default:
            if (b == 0)
                ce->bad = 1;
            else
                a = k == KW_MOD ? a % b : a / b;
            break;
        }
    }
    return a;
}

/*---------------------------------------------------------------------------*/

/* The value of the tokens from..end; 0 and an error when it is not a constant expression */
static int64_t i_cvalue(Lexer *lx, Tok *from, Tok *end, const Tok *at)
{
    CExpr ce;
    int64_t v;
    ce.lx = lx;
    ce.t = from;
    ce.end = end;
    ce.bad = 0;
    v = i_cexpr(&ce, 0);
    if (ce.bad || ce.t != end)
    {
        gx_error(lx->nb, lx->mod, at->line, at->col, "#If and #Const take an expression of numbers, True, False and #Const names");
        return 0;
    }
    return v;
}

/*---------------------------------------------------------------------------*/

/* A line of #If, #ElseIf, #Else, #End If or #Const: its tokens are from lx->dir on; none stays */
static void i_directive(Lexer *lx)
{
    Tok *t = &lx->arr[lx->dir], *end = &lx->arr[lx->ntoks];
    int n = lx->ncond;
    uint8_t *c = n > 0 ? &lx->cond[n - 1] : NULL;
    if (t->kind == KW_IF || t->kind == KW_ELSEIF)
    {
        Tok *then = end - 1;
        int64_t v = 0;
        if (then <= t || then->kind != KW_THEN)
        {
            gx_error(lx->nb, lx->mod, t->line, t->col, "expected Then at the end of #%s", gx_kwname(t->kind));
            then = end;
        }
        if (t->kind == KW_IF)
        {
            uint8_t outer = (uint8_t)(i_active(lx) ? 4 : 0);
            if (n == (int)sizeof(lx->cond))
            {
                gx_error(lx->nb, lx->mod, t->line, t->col, "#If nested too deep");
            }
            else
            {
                if (outer)
                    v = i_cvalue(lx, t + 1, then, t);
                lx->cond[lx->ncond++] = (uint8_t)(outer | (v != 0 ? 3 : 0));
            }
        }
        else if (c == NULL || (*c & 8))
        {
            gx_error(lx->nb, lx->mod, t->line, t->col, c == NULL ? "#ElseIf without #If" : "#ElseIf after #Else");
        }
        else if (*c & 2)
        {
            *c &= (uint8_t)~1;
        }
        else
        {
            if (*c & 4)
                v = i_cvalue(lx, t + 1, then, t);
            *c = (uint8_t)((*c & ~1) | (v != 0 ? 3 : 0));
        }
    }
    else if (t->kind == KW_ELSE)
    {
        if (c == NULL || (*c & 8))
            gx_error(lx->nb, lx->mod, t->line, t->col, c == NULL ? "#Else without #If" : "#Else twice");
        else
            *c = (uint8_t)((*c & 2) ? (*c & ~1) | 8 : *c | 1 | 2 | 8);
        if (t + 1 != end)
            gx_error(lx->nb, lx->mod, t[1].line, t[1].col, "expected the end of the line after #Else");
    }
    else if (t->kind == KW_END)
    {
        if (t + 1 >= end || t[1].kind != KW_IF || t + 2 != end)
            gx_error(lx->nb, lx->mod, t->line, t->col, "expected #End If");
        else if (n == 0)
            gx_error(lx->nb, lx->mod, t->line, t->col, "#End If without #If");
        else
            lx->ncond--;
    }
    else if (t->kind == KW_CONST)
    {
        if (t + 2 >= end || t[1].kind != TK_ID || t[2].kind != TK_EQ)
        {
            gx_error(lx->nb, lx->mod, t->line, t->col, "expected #Const name = value");
        }
        else if (i_active(lx))
        {
            GxDefine *d = ar_alloc(lx->nb, sizeof(GxDefine));
            d->name = t[1].text;
            d->value = i_cvalue(lx, t + 3, end, t);
            vec_push(lx->nb, &lx->consts, d);
        }
    }
    lx->ntoks = lx->dir;
    lx->dir = -1;
}

/*---------------------------------------------------------------------------*/

/* At the start of a line: "#If", "#ElseIf", "#Else", "#End" or "#Const" (p at the '#') */
static int i_is_directive(const char *p, const char *end)
{
    const char *q = p + 1, *e;
    int k;
    while (q < end && (*q == ' ' || *q == '\t'))
        ++q;
    for (e = q; e < end && i_idchar(*e); ++e)
        ;
    k = i_keyword(q, (int)(e - q));
    return k == KW_IF || k == KW_ELSEIF || k == KW_ELSE || k == KW_END || k == KW_CONST;
}

/*---------------------------------------------------------------------------*/

void gx_lex(NBasic *nb, Module *mod, const char *text, uint32_t size)
{
    Lexer lx;
    char *copy = ar_alloc(nb, (size_t)size + 4);
    int space = 0;
    memcpy(copy, text, size);
    memset(&lx, 0, sizeof(lx));
    lx.nb = nb;
    lx.mod = mod;
    lx.p = copy;
    lx.end = copy + size;
    lx.linestart = copy;
    lx.line = 1;
    lx.bol = 1;
    lx.dir = -1;
    /* A UTF-8 byte order mark */
    if (size >= 3 && (unsigned char)copy[0] == 0xEF && (unsigned char)copy[1] == 0xBB && (unsigned char)copy[2] == 0xBF)
        lx.p += 3, lx.linestart += 3;

    while (lx.p < lx.end)
    {
        char c = *lx.p;
        const char *at = lx.p;
        if (c == ' ' || c == '\t' || c == '\f')
        {
            ++lx.p;
            space = 1;
            continue;
        }

        if (c == '\r' || c == '\n')
        {
            if (lx.dir >= 0)
                i_directive(&lx);
            i_tok(&lx, TK_EOL, at, space);
            if (c == '\r' && lx.p[1] == '\n')
                ++lx.p;
            ++lx.p;
            lx.line++;
            lx.linestart = lx.p;
            lx.bol = 1;
            space = 0;
            continue;
        }

        /* #If, #ElseIf, #Else, #End If, #Const: the line's tokens go to i_directive() */
        if (lx.bol && lx.dir < 0 && c == '#' && i_is_directive(lx.p, lx.end))
        {
            lx.dir = lx.ntoks;
            ++lx.p;
            continue;
        }

        /* A line #If leaves out */
        if (lx.bol && lx.dir < 0 && !i_active(&lx))
        {
            while (lx.p < lx.end && *lx.p != '\r' && *lx.p != '\n')
                ++lx.p;
            continue;
        }

        /* A comment; " _" at its end takes the next line into it, as VB6 does */
        if (c == '\'')
        {
            for (;;)
            {
                const char *e;
                while (lx.p < lx.end && *lx.p != '\r' && *lx.p != '\n')
                    ++lx.p;
                for (e = lx.p; e > at && (e[-1] == ' ' || e[-1] == '\t'); --e)
                    ;
                if (lx.p >= lx.end || e - at < 2 || e[-1] != '_' || (e[-2] != ' ' && e[-2] != '\t'))
                    break;
                if (*lx.p == '\r' && lx.p[1] == '\n')
                    ++lx.p;
                ++lx.p;
                lx.line++;
                lx.linestart = lx.p;
                at = lx.p;
            }
            continue;
        }

        /* [name]: any text as a name, keywords too */
        if (c == '[')
        {
            const char *q = lx.p + 1;
            while (q < lx.end && *q != ']' && *q != '\r' && *q != '\n')
                ++q;
            if (q < lx.end && *q == ']' && q > lx.p + 1)
            {
                Tok *t = i_tok(&lx, TK_ID, at, space);
                t->text = ar_strndup(nb, lx.p + 1, (size_t)(q - lx.p - 1));
                t->len = (int)(q - lx.p - 1);
                lx.p = q + 1;
                space = 0;
                continue;
            }
        }

        /* " _" at the end of a line goes on with the next */
        if (c == '_' && (space || lx.p == lx.linestart) && !i_idchar(lx.p[1]))
        {
            const char *q = lx.p + 1;
            while (*q == ' ' || *q == '\t')
                ++q;
            if (*q == '\r' || *q == '\n' || q >= lx.end)
            {
                if (*q == '\r' && q[1] == '\n')
                    ++q;
                if (q < lx.end)
                    ++q;
                lx.p = q;
                lx.line++;
                lx.linestart = q;
                space = 1;
                continue;
            }
        }

        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (unsigned char)c >= 0x80)
        {
            const char *q = lx.p;
            int kind, len;
            char suffix = 0;
            Tok *t;
            while (i_idchar(*q))
                ++q;
            len = (int)(q - lx.p);
            if (*q != '\0' && strchr("%&!#$@^", *q) != NULL && !i_idchar(q[1]) && !(*q == '!' && q[1] == '['))
                suffix = *q;
            kind = suffix ? TK_ID : i_keyword(lx.p, len);
            /* Rem starts a comment where a statement could */
            if (kind == TK_ID && suffix == 0 && len == 3 && (lx.p[0] | 0x20) == 'r' && (lx.p[1] | 0x20) == 'e' && (lx.p[2] | 0x20) == 'm' &&
                (i_last_kind(&lx) == TK_EOL || i_last_kind(&lx) == TK_COLON))
            {
                while (lx.p < lx.end && *lx.p != '\r' && *lx.p != '\n')
                    ++lx.p;
                continue;
            }
            t = i_tok(&lx, kind, at, space);
            t->text = ar_strndup(nb, lx.p, (size_t)len);
            t->len = len;
            t->suffix = suffix;
            lx.p = q + (suffix ? 1 : 0);
            space = 0;
            continue;
        }

        if ((c >= '0' && c <= '9') || (c == '.' && lx.p[1] >= '0' && lx.p[1] <= '9') ||
            (c == '&' && (lx.p[1] == 'H' || lx.p[1] == 'h' || lx.p[1] == 'O' || lx.p[1] == 'o' || (lx.p[1] >= '0' && lx.p[1] <= '7'))))
        {
            i_number(&lx, space);
            space = 0;
            continue;
        }

        /* A date literal, not a file number (#1) */
        if (c == '#')
        {
            const char *q = lx.p + 1;
            double d;
            while (q < lx.end && *q != '#' && *q != '\r' && *q != '\n' && *q != ',' && *q != ';' && *q != '\'')
                ++q;
            if (q < lx.end && *q == '#' && q > lx.p + 1 && i_date(lx.p + 1, q, &d))
            {
                Tok *t = i_tok(&lx, TK_DATE, at, space);
                t->d = d;
                t->ty = TY_DATE;
                lx.p = q + 1;
                space = 0;
                continue;
            }
        }

        if (c == '"')
        {
            Buf b = {NULL, 0, 0};
            Tok *t = i_tok(&lx, TK_STR, at, space);
            ++lx.p;
            for (;;)
            {
                if (lx.p >= lx.end || *lx.p == '\r' || *lx.p == '\n')
                {
                    gx_error(nb, mod, t->line, t->col, "a string without its closing quote");
                    break;
                }
                if (*lx.p == '"')
                {
                    if (lx.p[1] == '"')
                    {
                        buf_addn(&b, "\"", 1);
                        lx.p += 2;
                        continue;
                    }
                    ++lx.p;
                    break;
                }
                buf_addn(&b, lx.p, 1);
                ++lx.p;
            }
            t->text = ar_strndup(nb, b.p != NULL ? b.p : "", b.len);
            t->len = (int)b.len;
            buf_free(&b);
            space = 0;
            continue;
        }

        {
            int kind = -1, n = 1;
            char d = lx.p[1];
            switch (c)
            {
            case '+':
                kind = TK_PLUS;
                break;
            case '-':
                kind = TK_MINUS;
                break;
            case '*':
                kind = TK_STAR;
                break;
            case '/':
                kind = TK_SLASH;
                break;
            case '\\':
                kind = TK_BSLASH;
                break;
            case '^':
                kind = TK_CARET;
                break;
            case '&':
                kind = TK_AMP;
                break;
            case '=':
                kind = TK_EQ;
                break;
            case '<':
                kind = d == '>' ? (n = 2, TK_NE) : (d == '=' ? (n = 2, TK_LE) : TK_LT);
                break;
            case '>':
                kind = d == '=' ? (n = 2, TK_GE) : TK_GT;
                break;
            case '(':
                kind = TK_LPAREN;
                break;
            case ')':
                kind = TK_RPAREN;
                break;
            case ',':
                kind = TK_COMMA;
                break;
            case ';':
                kind = TK_SEMI;
                break;
            case '.':
                kind = TK_DOT;
                break;
            case '#':
                kind = TK_HASH;
                break;
            case '!':
                kind = TK_BANG;
                break;
            case ':':
                kind = d == '=' ? (n = 2, TK_COLONEQ) : TK_COLON;
                break;
            default:
                break;
            }

            if (kind < 0)
            {
                Tok *t = i_tok(&lx, TK_EOL, at, space);
                gx_error(nb, mod, t->line, t->col, "unexpected character '%c'", c);
                lx.ntoks--;
                ++lx.p;
                continue;
            }

            i_tok(&lx, kind, at, space);
            lx.p += n;
            space = 0;
        }
    }

    if (lx.dir >= 0)
        i_directive(&lx);
    if (lx.ncond > 0)
        gx_error(nb, mod, lx.line, 1, "#If without #End If");
    i_tok(&lx, TK_EOL, lx.p, 0);
    i_tok(&lx, TK_EOF, lx.p, 0);
    mod->toks = lx.arr;
    mod->ntoks = lx.ntoks;
}
