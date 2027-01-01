/*
 * AES-X
 * gxPascal: types, the System unit's names, messages
 */

#include "np.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*---------------------------------------------------------------------------*/

static void i_message(NPascal *np, Pos pos, const char *kind, const char *fmt, va_list ap)
{
    char text[1024], *m;
    vsnprintf(text, sizeof(text), fmt, ap);
    if (pos.file != NULL)
        m = ar_printf(np, "%s:%d:%d: %s: %s", pos.file, pos.line, pos.col, kind, text);
    else
        m = ar_printf(np, "gxpascal: %s: %s", kind, text);
    vec_push(np, &np->messages, m);
}

/*---------------------------------------------------------------------------*/

void np_error(NPascal *np, Pos pos, const char *fmt, ...)
{
    va_list ap;
    if (np->quiet > 0)
        return;
    /* one message per place: what follows a mistake often repeats it */
    if (np->messages.n > 0 && pos.file != NULL)
    {
        char head[600];
        const char *last = np->messages.p[np->messages.n - 1];
        snprintf(head, sizeof(head), "%s:%d:%d: error:", pos.file, pos.line, pos.col);
        if (strncmp(last, head, strlen(head)) == 0)
            return;
    }
    if (np->nerrors >= 100 || np->fatal)
        return;
    va_start(ap, fmt);
    i_message(np, pos, "error", fmt, ap);
    va_end(ap);
    np->nerrors++;
}

/*---------------------------------------------------------------------------*/

void np_warning(NPascal *np, Pos pos, const char *fmt, ...)
{
    va_list ap;
    if (np->quiet > 0)
        return;
    va_start(ap, fmt);
    i_message(np, pos, "warning", fmt, ap);
    va_end(ap);
}

/*---------------------------------------------------------------------------*/

Type *type_new(NPascal *np, TKind k)
{
    Type *t = ar_alloc(np, sizeof(Type));
    t->k = k;
    t->id = ++np->typeid;
    vec_push(np, &np->alltypes, t);
    return t;
}

/*---------------------------------------------------------------------------*/

int type_ordinal(const Type *t)
{
    return t != NULL && (t->k == T_INT || t->k == T_BOOL || t->k == T_CHAR || t->k == T_WCHAR || t->k == T_ENUM);
}

/*---------------------------------------------------------------------------*/

int type_bits(const Type *t, int *issigned)
{
    int64_t lo = t->lo, hi = t->hi;
    int b = 1;
    *issigned = 0;
    if (t->k == T_BOOL)
        return 1;
    if (t->k == T_CHAR)
        return 8;
    if (t->k == T_WCHAR)
        return 16;
    if (t->k == T_INT && t->size == 8)
    {
        *issigned = !t->isunsigned;
        return 64;
    }
    if (lo < 0)
    {
        uint64_t m = (uint64_t)(-(lo + 1));
        if (hi > 0 && (uint64_t)hi > m)
            m = (uint64_t)hi;
        while (b < 63 && (m >> b) != 0)
            b++;
        *issigned = 1;
        return b + 1;
    }
    while (b < 64 && ((uint64_t)hi >> b) != 0)
        b++;
    return b;
}

int type_cp(const Type *t)
{
    if (t == NULL || t->k != T_STR || t->cp == 0)
        return 65001;
    return t->cp;
}

#ifdef _WIN32
__declspec(dllimport) int __stdcall MultiByteToWideChar(unsigned int, unsigned long, const char *, int, wchar_t *, int);
__declspec(dllimport) int __stdcall WideCharToMultiByte(unsigned int, unsigned long, const wchar_t *, int, char *, int, const char *, int *);
#endif

uint32_t np_u8next(const char *s, int len, int *i)
{
    const uint8_t *p = (const uint8_t *)s + *i;
    uint32_t c = p[0], v;
    int n = c >= 0xF0 && c < 0xF8 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0, k;
    v = c & (0x3Fu >> n);
    for (k = 1; k <= n; k++)
    {
        if (*i + k >= len || (p[k] & 0xC0) != 0x80)
            n = 0;
        else
            v = v << 6 | (p[k] & 0x3F);
    }
    *i += n + 1;
    return n == 0 ? c : v;
}

char *np_cpconv(NPascal *np, const char *s, int len, int from, int to, int *outlen)
{
    char *r;
#ifdef _WIN32
    if (from != to && len > 0 && to != 65535 && from != 65535)
    {
        int wn = MultiByteToWideChar((unsigned int)from, 0, s, len, NULL, 0), n;
        if (wn > 0)
        {
            wchar_t *w = malloc(sizeof(wchar_t) * (size_t)wn);
            MultiByteToWideChar((unsigned int)from, 0, s, len, w, wn);
            n = WideCharToMultiByte((unsigned int)to, 0, w, wn, NULL, 0, NULL, NULL);
            r = ar_alloc(np, (size_t)n + 1);
            WideCharToMultiByte((unsigned int)to, 0, w, wn, r, n, NULL, NULL);
            free(w);
            *outlen = n;
            return r;
        }
    }
#endif
    r = ar_alloc(np, (size_t)len + 1);
    memcpy(r, s, (size_t)len);
    *outlen = len;
    return r;
}

int type_integer(const Type *t)
{
    return t != NULL && t->k == T_INT;
}

/*---------------------------------------------------------------------------*/

int type_isstring(const Type *t)
{
    return t != NULL && (t->k == T_STR || t->k == T_SSTR);
}

/*---------------------------------------------------------------------------*/

/* A subrange's host type (Integer's for 1..10) */
Type *type_host(Type *t)
{
    while (t != NULL && type_ordinal(t) && t->base != NULL)
        t = t->base;
    return t;
}

/*---------------------------------------------------------------------------*/

int64_t type_count(const Type *t)
{
    return t->hi - t->lo + 1;
}

/*---------------------------------------------------------------------------*/

const char *type_name(NPascal *np, const Type *t)
{
    if (t == NULL)
        return "?";
    if (t->tsym != NULL)
        return t->tsym->name;
    switch (t->k)
    {
    case T_VOID:
        return "no value";
    case T_INT:
        return ar_printf(np, "%lld..%lld", (long long)t->lo, (long long)t->hi);
    case T_BOOL:
        return "Boolean";
    case T_CHAR:
        return "Char";
    case T_WCHAR:
        return "WideChar";
    case T_ENUM:
        return "enumeration";
    case T_REAL:
        return t->isreal32 ? "Single" : "Double";
    case T_STR:
        return "AnsiString";
    case T_SSTR:
        return t->sslen == 255 ? "ShortString" : ar_printf(np, "string[%d]", t->sslen);
    case T_PTR:
        return t->base ? ar_printf(np, "^%s", type_name(np, t->base)) : "Pointer";
    case T_NIL:
        return "nil";
    case T_ARRAY:
        return ar_printf(np, "array[%lld..%lld] of %s", (long long)t->lo, (long long)t->hi, type_name(np, t->base));
    case T_DYN:
        return ar_printf(np, "array of %s", type_name(np, t->base));
    case T_OPEN:
        return ar_printf(np, "open array of %s", type_name(np, t->base));
    case T_RECORD:
        return "record";
    case T_SET:
        return t->base ? ar_printf(np, "set of %s", type_name(np, t->base)) : "set";
    case T_FILE:
        return t->base ? ar_printf(np, "file of %s", type_name(np, t->base)) : "file";
    case T_TEXT:
        return "Text";
    case T_PROC:
        return t->result ? "function" : "procedure";
    case T_UNTYPED:
        return "untyped";
    case T_CLASS:
        return "class";
    case T_OBJECT:
        return "object";
    case T_CLASSREF:
        return t->base != NULL ? ar_printf(np, "class of %s", type_name(np, t->base)) : "class of";
    case T_INTF:
        return "interface";
    }
    return "?";
}

/*---------------------------------------------------------------------------*/

static Type *i_int(NPascal *np, int bits, int isunsigned, const char *cname)
{
    Type *t = type_new(np, T_INT);
    t->size = bits / 8;
    t->isunsigned = isunsigned;
    t->cname = cname;
    if (isunsigned)
    {
        t->lo = 0;
        t->hi = bits == 64 ? INT64_MAX : (int64_t)((((uint64_t)1) << bits) - 1);
    }
    else
    {
        t->lo = bits == 64 ? INT64_MIN : -(int64_t)(((uint64_t)1) << (bits - 1));
        t->hi = bits == 64 ? INT64_MAX : (int64_t)((((uint64_t)1) << (bits - 1)) - 1);
    }
    return t;
}

/*---------------------------------------------------------------------------*/

static Sym *i_sym(NPascal *np, Scope *s, SKind k, const char *name)
{
    Sym *sym = ar_alloc(np, sizeof(Sym));
    sym->k = k;
    sym->name = name;
    sym->key = np_lower(np, name);
    sym->unit = np->system;
    sym->next = s->first;
    s->first = sym;
    return sym;
}

/*---------------------------------------------------------------------------*/

static void i_type(NPascal *np, Scope *s, const char *name, Type *t)
{
    Sym *sym = i_sym(np, s, SK_TYPE, name);
    sym->ty = t;
    if (t->tsym == NULL)
        t->tsym = sym;
}

/*---------------------------------------------------------------------------*/

static void i_iconst(NPascal *np, Scope *s, const char *name, Type *t, int64_t v)
{
    Sym *sym = i_sym(np, s, SK_CONST, name);
    sym->ty = t;
    sym->v.k = V_INT;
    sym->v.i = v;
}

/*---------------------------------------------------------------------------*/

static void i_builtin(NPascal *np, Scope *s, const char *name, Builtin b)
{
    Sym *sym = i_sym(np, s, SK_BUILTIN, name);
    sym->builtin = b;
}

/*---------------------------------------------------------------------------*/

#define INDEX_SIZE 4096

static unsigned i_hash(const char *key)
{
    unsigned h = 5381;
    while (*key)
        h = h * 33 ^ (unsigned char)*key++;
    return h % INDEX_SIZE;
}

/* The names from sym up to the ones the index has, the oldest first: a newer one is found before it */
static void i_index(Scope *s)
{
    Vec v = {0};
    Sym *sym;
    int i;
    for (sym = s->first; sym != s->indexed && sym != NULL; sym = sym->next)
        vec_push(s->np, &v, sym);
    for (i = v.n - 1; i >= 0; i--)
    {
        unsigned h;
        sym = v.p[i];
        h = i_hash(sym->key);
        sym->inext = s->index[h];
        s->index[h] = sym;
    }
    s->indexed = s->first;
}

Sym *scope_find(Scope *s, const char *key)
{
    Sym *sym;
    int n = 0;
    if (s->index != NULL)
    {
        if (s->indexed != s->first)
            i_index(s);
        for (sym = s->index[i_hash(key)]; sym != NULL; sym = sym->inext)
            if (strcmp(sym->key, key) == 0)
                return sym;
        return NULL;
    }
    for (sym = s->first; s->np != NULL && sym != NULL && n < 128; sym = sym->next)
        n++;
    if (n == 128)
    {
        s->index = ar_alloc(s->np, sizeof(Sym *) * INDEX_SIZE);
        return scope_find(s, key);
    }
    for (sym = s->first; sym != NULL; sym = sym->next)
    {
        if (strcmp(sym->key, key) == 0)
            return sym;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

void np_system(NPascal *np)
{
    Unit *u = ar_alloc(np, sizeof(Unit));
    Scope *s, *old, *dl, *st;
    Type *t;
    int ptr64 = 1, i;
    for (i = 0; i < np->defines.n; i++)
    {
        if (strcmp(np->defines.p[i], "cpu32") == 0)
            ptr64 = 0;
    }
    u->name = "System";
    u->key = "system";
    u->cname = "System";
    u->issystem = 1;
    u->state = U_DONE;
    np->system = u;
    s = ar_alloc(np, sizeof(Scope));
    s->np = np;
    old = ar_alloc(np, sizeof(Scope));
    dl = ar_alloc(np, sizeof(Scope));
    st = ar_alloc(np, sizeof(Scope));
    s->unit = old->unit = dl->unit = st->unit = u;
    np->sysscope = s;
    np->sysold = old;
    np->sysdelphi = dl;
    np->sysst = st;
    u->iface = u->impl = s;

    np->t_void = type_new(np, T_VOID);
    np->t_void->cname = "void";
    np->t_int8 = i_int(np, 8, 0, "int8_t");
    np->t_uint8 = i_int(np, 8, 1, "uint8_t");
    np->t_int16 = i_int(np, 16, 0, "int16_t");
    np->t_uint16 = i_int(np, 16, 1, "uint16_t");
    np->t_int32 = i_int(np, 32, 0, "int32_t");
    np->t_uint32 = i_int(np, 32, 1, "uint32_t");
    np->t_int64 = i_int(np, 64, 0, "int64_t");
    np->t_uint64 = i_int(np, 64, 1, "uint64_t");
    np->t_nint = ptr64 ? np->t_int64 : np->t_int32;
    np->t_nuint = ptr64 ? np->t_uint64 : np->t_uint32;

    np->t_bool = type_new(np, T_BOOL);
    np->t_bool->size = 1;
    np->t_bool->lo = 0;
    np->t_bool->hi = 1;
    np->t_bool->cname = "uint8_t";
    np->t_char = type_new(np, T_CHAR);
    np->t_char->size = 1;
    np->t_char->lo = 0;
    np->t_char->hi = 255;
    np->t_char->cname = "uint8_t";
    np->t_wchar = type_new(np, T_WCHAR);
    np->t_wchar->size = 2;
    np->t_wchar->lo = 0;
    np->t_wchar->hi = 65535;
    np->t_wchar->cname = "uint16_t";
    np->t_real = type_new(np, T_REAL);
    np->t_real->size = 8;
    np->t_real->cname = "double";
    np->t_single = type_new(np, T_REAL);
    np->t_single->size = 4;
    np->t_single->isreal32 = 1;
    np->t_single->cname = "float";
    np->t_str = type_new(np, T_STR);
    np->t_str->size = ptr64 ? 8 : 4;
    np->t_str->managed = 1;
    np->t_str->cname = "GxStr";
    np->t_sstr = type_new(np, T_SSTR);
    np->t_sstr->sslen = 255;
    np->t_sstr->size = 256;
    np->t_ptr = type_new(np, T_PTR);
    np->t_ptr->size = ptr64 ? 8 : 4;
    np->t_ptr->cname = "void *";
    np->t_nil = type_new(np, T_NIL);
    np->t_nil->size = np->t_ptr->size;
    np->t_nil->cname = "void *";
    np->t_pchar = type_new(np, T_PTR);
    np->t_pchar->base = np->t_char;
    np->t_pchar->size = np->t_ptr->size;
    np->t_pchar->cname = "uint8_t *";
    np->t_text = type_new(np, T_TEXT);
    np->t_text->cname = "NPText";
    np->t_text->size = 600;
    np->t_file = type_new(np, T_FILE);
    np->t_file->cname = "NPFile";
    np->t_file->size = 600;
    np->t_untyped = type_new(np, T_UNTYPED);
    np->t_untyped->cname = "void";
    np->t_emptyset = type_new(np, T_SET);
    np->t_emptyset->size = 32;
    np->t_emptyset->cname = "NPSet";

    /* Every mode */
    i_type(np, s, "ShortInt", np->t_int8);
    i_type(np, s, "SmallInt", np->t_int16);
    i_type(np, s, "LongInt", np->t_int32);
    i_type(np, s, "Int64", np->t_int64);
    i_type(np, s, "Byte", np->t_uint8);
    i_type(np, s, "Word", np->t_uint16);
    i_type(np, s, "LongWord", np->t_uint32);
    i_type(np, s, "Cardinal", np->t_uint32);
    i_type(np, s, "DWord", np->t_uint32);
    i_type(np, s, "QWord", np->t_uint64);
    i_type(np, s, "UInt64", np->t_uint64);
    i_type(np, s, "NativeInt", np->t_nint);
    i_type(np, s, "NativeUInt", np->t_nuint);
    i_type(np, s, "PtrInt", np->t_nint);
    i_type(np, s, "PtrUInt", np->t_nuint);
    i_type(np, s, "Boolean", np->t_bool);
    t = type_new(np, T_BOOL);
    *t = *np->t_bool;
    t->id = ++np->typeid;
    t->tsym = NULL;
    np->t_bool8 = t;
    i_type(np, s, "Boolean8", t);
    {
        /* Free Pascal's Boolean16/32/64: Booleans of more bytes (True is 1) */
        static const char *const names[] = {"Boolean16", "Boolean32", "Boolean64"};
        static const char *const cnames[] = {"uint16_t", "uint32_t", "uint64_t"};
        int b;
        for (b = 0; b < 3; b++)
        {
            t = type_new(np, T_BOOL);
            *t = *np->t_bool;
            t->id = ++np->typeid;
            t->tsym = NULL;
            t->size = 2 << b;
            t->cname = cnames[b];
            i_type(np, s, names[b], t);
        }
    }
    {
        /* Windows' Booleans: ByteBool .. QWordBool, of their own sizes */
        static const char *const names[] = {"ByteBool", "WordBool", "LongBool", "QWordBool"};
        static const char *const cnames[] = {"uint8_t", "uint16_t", "uint32_t", "uint64_t"};
        int b;
        for (b = 0; b < 4; b++)
        {
            t = type_new(np, T_BOOL);
            *t = *np->t_bool;
            t->id = ++np->typeid;
            t->tsym = NULL;
            t->size = 1 << b;
            t->cname = cnames[b];
            t->winbool = 1;
            i_type(np, s, names[b], t);
        }
    }
    i_type(np, s, "Char", np->t_char);
    i_type(np, s, "AnsiChar", np->t_char);
    i_type(np, s, "WideChar", np->t_wchar);
    i_type(np, s, "Real", np->t_real);
    i_type(np, s, "Double", np->t_real);
    i_type(np, s, "Extended", np->t_real);
    i_type(np, s, "Single", np->t_single);
    i_type(np, s, "AnsiString", np->t_str);
    {
        /* AnsiString(CP_UTF8) and AnsiString(CP_NONE): strings of their own code pages (Free Pascal's) */
        static const int cps[2] = {65001, 65535};
        static const char *const names[2] = {"UTF8String", "RawByteString"};
        int k;
        for (k = 0; k < 2; k++)
        {
            Type *u = type_new(np, T_STR);
            int id = u->id;
            *u = *np->t_str;
            u->id = id;
            u->tsym = NULL;
            u->rttiid = 0;
            u->cp = cps[k];
            i_type(np, s, names[k], u);
        }
    }
    i_type(np, s, "ShortString", np->t_sstr);
    i_type(np, s, "Pointer", np->t_ptr);
    i_type(np, s, "PChar", np->t_pchar);
    i_type(np, s, "PAnsiChar", np->t_pchar);
    i_type(np, s, "Text", np->t_text);
    i_type(np, s, "TextFile", np->t_text);

    /* Input and Output: the run time's own (nprt.h's np_input, np_output) */
    {
        Sym *v = i_sym(np, s, SK_VAR, "Input");
        v->ty = np->t_text;
        v->cname = "np_input";
        v = i_sym(np, s, SK_VAR, "Output");
        v->ty = np->t_text;
        v->cname = "np_output";
        /* Free Pascal's StdOut, StdErr and Delphi's ErrOutput */
        v = i_sym(np, s, SK_VAR, "StdOut");
        v->ty = np->t_text;
        v->cname = "np_output";
        v = i_sym(np, s, SK_VAR, "StdErr");
        v->ty = np->t_text;
        v->cname = "np_errout";
        v = i_sym(np, s, SK_VAR, "ErrOutput");
        v->ty = np->t_text;
        v->cname = "np_errout";
    }

    i_iconst(np, s, "False", np->t_bool, 0);
    i_iconst(np, s, "True", np->t_bool, 1);
    i_iconst(np, s, "MaxLongInt", np->t_int32, 2147483647);
    i_iconst(np, s, "MaxSmallInt", np->t_int16, 32767);
    i_iconst(np, s, "MaxInt64", np->t_int64, INT64_MAX);

    i_builtin(np, s, "Write", B_WRITE);
    i_builtin(np, s, "WriteLn", B_WRITELN);
    i_builtin(np, s, "WriteStr", B_WRITESTR);
    i_builtin(np, s, "ReadStr", B_READSTR);
    i_builtin(np, s, "Read", B_READ);
    i_builtin(np, s, "ReadLn", B_READLN);
    i_builtin(np, s, "Length", B_LENGTH);
    i_builtin(np, s, "SetLength", B_SETLENGTH);
    i_builtin(np, s, "Copy", B_COPY);
    i_builtin(np, s, "Pos", B_POS);
    i_builtin(np, s, "Delete", B_DELETE);
    i_builtin(np, s, "Insert", B_INSERT);
    i_builtin(np, s, "Concat", B_CONCAT);
    i_builtin(np, s, "Chr", B_CHR);
    i_builtin(np, s, "Ord", B_ORD);
    i_builtin(np, s, "Succ", B_SUCC);
    i_builtin(np, s, "Pred", B_PRED);
    i_builtin(np, s, "Inc", B_INC);
    i_builtin(np, s, "Dec", B_DEC);
    i_builtin(np, s, "High", B_HIGH);
    i_builtin(np, s, "Low", B_LOW);
    i_builtin(np, s, "SizeOf", B_SIZEOF);
    i_builtin(np, s, "Default", B_DEFAULT);
    i_builtin(np, s, "Initialize", B_INITIALIZE);
    i_builtin(np, s, "Finalize", B_FINALIZE);
    i_builtin(np, s, "InitializeArray", B_INITARRAY);
    i_builtin(np, s, "FinalizeArray", B_FINIARRAY);
    i_builtin(np, s, "IsManagedType", B_ISMANAGED);
    i_builtin(np, s, "Pack", B_PACK);
    i_builtin(np, s, "BitSizeOf", B_BITSIZEOF);
    i_builtin(np, s, "Unpack", B_UNPACK);
    i_builtin(np, s, "DefaultCompare", B_DEFCOMPARE);
    i_builtin(np, s, "DefaultEquals", B_DEFEQUALS);
    i_builtin(np, s, "DefaultHash", B_DEFHASH);
    i_builtin(np, s, "Abs", B_ABS);
    i_builtin(np, s, "Sqr", B_SQR);
    i_builtin(np, s, "Sqrt", B_SQRT);
    i_builtin(np, s, "Sin", B_SIN);
    i_builtin(np, s, "Cos", B_COS);
    i_builtin(np, s, "ArcTan", B_ARCTAN);
    i_builtin(np, s, "Exp", B_EXP);
    i_builtin(np, s, "Ln", B_LN);
    i_builtin(np, s, "Trunc", B_TRUNC);
    i_builtin(np, s, "Round", B_ROUND);
    i_builtin(np, s, "Frac", B_FRAC);
    i_builtin(np, s, "Int", B_INT);
    i_builtin(np, s, "Odd", B_ODD);
    i_builtin(np, s, "Halt", B_HALT);
    i_builtin(np, s, "New", B_NEW);
    i_builtin(np, s, "Dispose", B_DISPOSE);
    i_builtin(np, s, "GetMem", B_GETMEM);
    i_builtin(np, s, "SarShortint", B_SAR8);
    i_builtin(np, s, "SarSmallint", B_SAR16);
    i_builtin(np, s, "SarLongint", B_SAR32);
    i_builtin(np, s, "SarInt64", B_SAR64);
    i_builtin(np, s, "FreeMem", B_FREEMEM);
    i_builtin(np, s, "Assigned", B_ASSIGNED);
    i_builtin(np, s, "NameOf", B_NAMEOF);
    i_builtin(np, s, "Assign", B_ASSIGN);
    i_builtin(np, s, "AssignFile", B_ASSIGN);
    i_builtin(np, s, "Reset", B_RESET);
    i_builtin(np, s, "Rewrite", B_REWRITE);
    i_builtin(np, s, "Append", B_APPEND);
    i_builtin(np, s, "Close", B_CLOSE);
    i_builtin(np, s, "CloseFile", B_CLOSE);
    i_builtin(np, s, "Flush", B_FLUSH);
    i_builtin(np, s, "SetTextBuf", B_SETTEXTBUF);
    i_builtin(np, s, "Eof", B_EOF);
    i_builtin(np, s, "Eoln", B_EOLN);
    i_builtin(np, s, "IOResult", B_IORESULT);
    i_builtin(np, s, "Str", B_STR);
    i_builtin(np, s, "Val", B_VAL);
    i_builtin(np, s, "UpCase", B_UPCASE);
    i_builtin(np, s, "Random", B_RANDOM);
    i_builtin(np, s, "Randomize", B_RANDOMIZE);
    i_builtin(np, s, "ParamCount", B_PARAMCOUNT);
    i_builtin(np, s, "ParamStr", B_PARAMSTR);
    i_builtin(np, s, "FillChar", B_FILLCHAR);
    i_builtin(np, s, "FillWord", B_FILLWORD);
    i_builtin(np, s, "ReAllocMem", B_REALLOCMEM);
    i_builtin(np, s, "Assert", B_ASSERT);
    i_builtin(np, s, "FillDWord", B_FILLDWORD);
    i_builtin(np, s, "Move", B_MOVE);
    i_builtin(np, s, "Include", B_INCLUDE);
    i_builtin(np, s, "Exclude", B_EXCLUDE);
    i_builtin(np, s, "Pi", B_PI);
    i_builtin(np, s, "Lo", B_LO);
    i_builtin(np, s, "Hi", B_HI);
    i_builtin(np, s, "Swap", B_SWAP);
    i_builtin(np, s, "StringOfChar", B_STRINGOFCHAR);
    i_builtin(np, s, "Seek", B_SEEK);
    i_builtin(np, s, "FilePos", B_FILEPOS);
    i_builtin(np, s, "FileSize", B_FILESIZE);
    i_builtin(np, s, "BlockRead", B_BLOCKREAD);
    i_builtin(np, s, "BlockWrite", B_BLOCKWRITE);
    i_builtin(np, s, "Erase", B_ERASE);
    i_builtin(np, s, "Rename", B_RENAME);
    i_builtin(np, s, "Ptr", B_PTR);
    i_builtin(np, s, "Addr", B_ADDR);
    i_builtin(np, s, "Exit", B_EXIT);
    i_builtin(np, s, "Break", B_BREAK);
    i_builtin(np, s, "Continue", B_CONTINUE);
    i_builtin(np, s, "Page", B_PAGE);
    i_builtin(np, s, "Get", B_GET);
    i_builtin(np, s, "Put", B_PUT);
    i_builtin(np, s, "LowerCase", B_LOWERCASE);
    i_builtin(np, s, "UpperCase", B_UPPERCASE);
    i_builtin(np, s, "Fail", B_FAIL);
    i_builtin(np, s, "Supports", B_SUPPORTS);
    /* Turbo Pascal's: an object type's VMT, an address's offset and segment */
    i_builtin(np, s, "TypeOf", B_TYPEOF);
    i_builtin(np, s, "Ofs", B_OFS);
    i_builtin(np, s, "Seg", B_SEG);
    /* Free Pascal's frame intrinsics (Objects' ForEach): nil here, nested routines carry their frame */
    i_builtin(np, s, "get_frame", B_GETFRAME);
    i_builtin(np, s, "get_caller_frame", B_GETFRAME);
    i_builtin(np, s, "get_pc_addr", B_GETFRAME);
    /* for the System unit's TObject */
    i_builtin(np, s, "_NPClassName", B_NPCLASSNAME);
    i_builtin(np, s, "_NPClassOf", B_NPCLASSOF);
    i_builtin(np, s, "_NPClassParent", B_NPCLASSPARENT);
    i_builtin(np, s, "_NPClassInfo", B_NPCLASSINFO);
    i_builtin(np, s, "TypeInfo", B_TYPEINFO);
    i_builtin(np, s, "_NPInherits", B_NPINHERITS);

    /* TVarRec, the elements of array of const (nprt.h's NPVarRec, Delphi's vt numbers) */
    {
        static const struct
        {
            const char *name;
            int code;
        } vf[] = {{"VInteger", 0}, {"VBoolean", 1}, {"VChar", 2}, {"VExtended", 3}, {"VString", 4}, {"VPointer", 5}, {"VPChar", 6}, {"VObject", 7},
                  {"VClass", 8}, {"VWideChar", 9}, {"VPWideChar", 10}, {"VAnsiString", 11}, {"VCurrency", 12}, {"VVariant", 13}, {"VInterface", 14},
                  {"VWideString", 15}, {"VInt64", 16}, {"VQWord", 17}, {"VUnicodeString", 18}};
        Type *vr = type_new(np, T_RECORD);
        Type *const ft[] = {np->t_int32, np->t_bool, np->t_char, np->t_real, np->t_ptr, np->t_ptr, np->t_pchar, np->t_ptr,
                            np->t_ptr, np->t_wchar, np->t_ptr, np->t_ptr, np->t_real, np->t_ptr, np->t_ptr,
                            np->t_ptr, np->t_int64, np->t_int64, np->t_ptr};
        int k, n = (int)(sizeof(vf) / sizeof(vf[0]));
        vr->fields = ar_alloc(np, sizeof(Sym *) * (size_t)(n + 1));
        vr->fields[0] = ar_alloc(np, sizeof(Sym));
        vr->fields[0]->k = SK_FIELD;
        vr->fields[0]->name = "VType";
        vr->fields[0]->key = "vtype";
        vr->fields[0]->ty = np->t_int32;
        for (k = 0; k < n; k++)
        {
            Sym *f = ar_alloc(np, sizeof(Sym));
            f->k = SK_FIELD;
            f->name = vf[k].name;
            f->key = np_lower(np, vf[k].name);
            f->ty = ft[k];
            f->typedconst = 1001 + k;
            vr->fields[k + 1] = f;
        }
        vr->nfields = n + 1;
        vr->size = 16;
        vr->cname = "NPVarRec";
        vr->emitted = 1; /* nprt.h defines it */
        np->t_varrec = vr;
        i_type(np, s, "TVarRec", vr);
        i_iconst(np, s, "vtInteger", np->t_int32, 0);
        i_iconst(np, s, "vtBoolean", np->t_int32, 1);
        i_iconst(np, s, "vtChar", np->t_int32, 2);
        i_iconst(np, s, "vtExtended", np->t_int32, 3);
        i_iconst(np, s, "vtString", np->t_int32, 4);
        i_iconst(np, s, "vtPointer", np->t_int32, 5);
        i_iconst(np, s, "vtPChar", np->t_int32, 6);
        i_iconst(np, s, "vtObject", np->t_int32, 7);
        i_iconst(np, s, "vtClass", np->t_int32, 8);
        i_iconst(np, s, "vtWideChar", np->t_int32, 9);
        i_iconst(np, s, "vtPWideChar", np->t_int32, 10);
        i_iconst(np, s, "vtAnsiString", np->t_int32, 11);
        i_iconst(np, s, "vtCurrency", np->t_int32, 12);
        i_iconst(np, s, "vtVariant", np->t_int32, 13);
        i_iconst(np, s, "vtInterface", np->t_int32, 14);
        i_iconst(np, s, "vtWideString", np->t_int32, 15);
        i_iconst(np, s, "vtInt64", np->t_int32, 16);
        i_iconst(np, s, "vtQWord", np->t_int32, 17);
        i_iconst(np, s, "vtUnicodeString", np->t_int32, 18);
        np->t_arrcons = type_new(np, T_OPEN);
        np->t_arrcons->base = NULL;
    }

    /* Turbo Pascal and the Atari compilers: 16-bit Integer, short String */
    i_type(np, old, "Integer", np->t_int16);
    i_iconst(np, old, "MaxInt", np->t_int16, 32767);
    /* Delphi */
    i_type(np, dl, "Integer", np->t_int32);
    /* messages say Integer, as Delphi's do */
    np->t_int32->tsym = scope_find(dl, "integer");
    i_iconst(np, dl, "MaxInt", np->t_int32, 2147483647);
    /* ST Pascal Plus and Personal Pascal's own names */
    i_type(np, st, "Long_Integer", np->t_int32);
    i_type(np, st, "Short_Integer", np->t_int16);
    i_builtin(np, st, "Shl", B_SHL);
    i_builtin(np, st, "Shr", B_SHR);
    /* their String: 80 characters (Personal Pascal's manual) */
    np->t_sstr80 = type_new(np, T_SSTR);
    np->t_sstr80->sslen = 80;
    np->t_sstr80->size = 81;
    i_type(np, st, "String", np->t_sstr80);
}
