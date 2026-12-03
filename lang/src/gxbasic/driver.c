/*
 * AES Everywhere
 * gxBasic: the compiler's memory, messages and outputs; the API
 */

#include "gxbasic.inl"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define i_BLOCK (64 * 1024)

typedef struct _block_t Block;
struct _block_t
{
    Block *next;
    size_t used;
    size_t size;
    /* max_align_t data follows */
};

/*---------------------------------------------------------------------------*/

static void *i_malloc(size_t size)
{
    void *p = calloc(1, size);
    if (p == NULL)
    {
        fprintf(stderr, "gxbasic: out of memory\n");
        exit(3);
    }
    return p;
}

/*---------------------------------------------------------------------------*/

void *ar_alloc(NBasic *nb, size_t size)
{
    Block *b = nb->arena;
    size = (size + 15) & ~(size_t)15;
    if (b == NULL || b->used + size > b->size)
    {
        size_t bsize = size > i_BLOCK ? size : i_BLOCK;
        Block *nbk = i_malloc(sizeof(Block) + 16 + bsize);
        nbk->size = bsize;
        nbk->next = b;
        nb->arena = nbk;
        b = nbk;
    }
    {
        char *p = (char *)b + ((sizeof(Block) + 15) & ~(size_t)15) + b->used;
        b->used += size;
        return p;
    }
}

/*---------------------------------------------------------------------------*/

char *ar_strndup(NBasic *nb, const char *s, size_t n)
{
    char *p = ar_alloc(nb, n + 1);
    memcpy(p, s, n);
    p[n] = '\0';
    return p;
}

/*---------------------------------------------------------------------------*/

char *ar_printf(NBasic *nb, const char *fmt, ...)
{
    va_list ap;
    int n;
    char *p;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    p = ar_alloc(nb, (size_t)n + 1);
    va_start(ap, fmt);
    vsnprintf(p, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return p;
}

/*---------------------------------------------------------------------------*/

void buf_addn(Buf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap)
    {
        size_t cap = b->cap ? b->cap * 2 : 1024;
        while (cap < b->len + n + 1)
            cap *= 2;
        b->p = realloc(b->p, cap);
        if (b->p == NULL)
        {
            fprintf(stderr, "gxbasic: out of memory\n");
            exit(3);
        }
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
    char small[512];
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vsnprintf(small, sizeof(small), fmt, ap);
    va_end(ap);
    if (n < (int)sizeof(small))
    {
        buf_addn(b, small, (size_t)n);
    }
    else
    {
        char *big = i_malloc((size_t)n + 1);
        va_start(ap, fmt);
        vsnprintf(big, (size_t)n + 1, fmt, ap);
        va_end(ap);
        buf_addn(b, big, (size_t)n);
        free(big);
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

void vec_push(NBasic *nb, Vec *v, void *x)
{
    if (v->n == v->cap)
    {
        int cap = v->cap ? v->cap * 2 : 8;
        void **p = ar_alloc(nb, sizeof(void *) * (size_t)cap);
        if (v->n > 0)
            memcpy(p, v->p, sizeof(void *) * (size_t)v->n);
        v->p = p;
        v->cap = cap;
    }
    v->p[v->n++] = x;
}

/*---------------------------------------------------------------------------*/

static char i_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

/*---------------------------------------------------------------------------*/

int nb_eq(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; ++a, ++b)
    {
        if (i_lower(*a) != i_lower(*b))
            return 0;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

static unsigned i_hash(const char *s)
{
    unsigned h = 5381;
    for (; *s != '\0'; ++s)
        h = h * 33 + (unsigned char)i_lower(*s);
    return h % NB_BUCKETS;
}

/*---------------------------------------------------------------------------*/

Sym *scope_find(Scope *s, const char *name)
{
    Sym *sym = s->b[i_hash(name)];
    for (; sym != NULL; sym = sym->next)
    {
        if (nb_eq(sym->name, name))
            return sym;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

Sym *scope_next(Sym *from, const char *name)
{
    Sym *sym = from->next;
    for (; sym != NULL; sym = sym->next)
    {
        if (nb_eq(sym->name, name))
            return sym;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

void scope_add(Scope *s, Sym *sym)
{
    unsigned h = i_hash(sym->name);
    sym->next = s->b[h];
    s->b[h] = sym;
}

/*---------------------------------------------------------------------------*/

void nb_error(NBasic *nb, const Module *mod, int line, int col, const char *fmt, ...)
{
    char text[512];
    va_list ap;
    if (nb->errors >= 100)
        return;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    nb->errors++;
    vec_push(nb, &nb->messages, ar_printf(nb, "%s:%d:%d: error: %s", mod != NULL ? mod->path : "gxbasic", line, col, text));
    if (nb->errors == 100)
        vec_push(nb, &nb->messages, ar_printf(nb, "%s: error: too many errors", mod != NULL ? mod->path : "gxbasic"));
}

/*---------------------------------------------------------------------------*/

void nb_output(NBasic *nb, const char *name, Buf *text)
{
    vec_push(nb, &nb->out_names, ar_printf(nb, "%s", name));
    vec_push(nb, &nb->out_texts, ar_strndup(nb, text->p != NULL ? text->p : "", text->len));
    vec_push(nb, &nb->out_sizes, (void *)(uintptr_t)text->len);
}

/*---------------------------------------------------------------------------*/

NBasic *nbasic_create(void)
{
    NBasic *nb = i_malloc(sizeof(NBasic));
    /* What VBA 7 on 32-bit Windows says; nbasic_define("Win64", -1) for a 64-bit target */
    nbasic_define(nb, "Win16", 0);
    nbasic_define(nb, "Win32", -1);
    nbasic_define(nb, "Win64", 0);
    nbasic_define(nb, "Mac", 0);
    nbasic_define(nb, "VBA6", -1);
    nbasic_define(nb, "VBA7", -1);
    nbasic_define(nb, "gxBasic", -1);
    return nb;
}

/*---------------------------------------------------------------------------*/

void nbasic_define(NBasic *nb, const char *name, int64_t value)
{
    NBDefine *d = ar_alloc(nb, sizeof(NBDefine));
    d->name = ar_printf(nb, "%s", name);
    d->value = value;
    vec_push(nb, &nb->defines, d);
}

/*---------------------------------------------------------------------------*/

void nbasic_destroy(NBasic **nb)
{
    Block *b = (*nb)->arena;
    while (b != NULL)
    {
        Block *next = b->next;
        free(b);
        b = next;
    }
    free(*nb);
    *nb = NULL;
}

/*---------------------------------------------------------------------------*/

/* Module1.bas -> Module1 (Attribute VB_Name may rename it) */
static const char *i_basename(NBasic *nb, const char *path)
{
    const char *s = path, *e;
    const char *p;
    for (p = path; *p != '\0'; ++p)
    {
        if (*p == '/' || *p == '\\' || *p == ':')
            s = p + 1;
    }
    e = strrchr(s, '.');
    if (e == NULL)
        e = s + strlen(s);
    return ar_strndup(nb, s, (size_t)(e - s));
}

/*---------------------------------------------------------------------------*/

void nbasic_source(NBasic *nb, const char *pathname, const char *text, uint32_t size)
{
    Module *mod = ar_alloc(nb, sizeof(Module));
    char *file = ar_printf(nb, "%s", pathname), *p;
    for (p = file; *p != '\0'; ++p)
    {
        if (*p == '\\')
            *p = '/';
    }
    mod->path = ar_printf(nb, "%s", pathname);
    mod->file = file;
    mod->name = i_basename(nb, pathname);
    {
        size_t n = strlen(pathname);
        mod->is_class = n > 4 && (nb_eq(pathname + n - 4, ".cls") || nb_eq(pathname + n - 4, ".frm"));
        mod->is_form = n > 4 && nb_eq(pathname + n - 4, ".frm");
    }
    mod->scope = ar_alloc(nb, sizeof(Scope));
    vec_push(nb, &nb->modules, mod);
    nb_lex(nb, mod, text, size);
}

/*---------------------------------------------------------------------------*/

void nbasic_form(NBasic *nb, const char *pathname, const char *text, uint32_t size)
{
    const char *base = i_basename(nb, pathname);
    int i;
    for (i = nb->modules.n - 1; i >= 0; --i)
    {
        Module *mod = nb->modules.p[i];
        if (mod->is_form && mod->formname == NULL && nb_eq(i_basename(nb, mod->path), base))
        {
            nb_form_scan(nb, mod, pathname, text, size);
            return;
        }
    }
    {
        Module where;
        memset(&where, 0, sizeof(where));
        where.path = pathname;
        nb_error(nb, &where, 1, 1, "no form's code (%s.frm) for this .nform", base);
    }
}

/*---------------------------------------------------------------------------*/

uint32_t nbasic_compile(NBasic *nb)
{
    int i;
    if (!nb->parsed)
    {
        for (i = 0; i < nb->modules.n; ++i)
            nb_parse(nb, nb->modules.p[i]);
        nb->parsed = 1;
    }
    if (nb->errors == 0)
        nb_emit(nb);
    return nb->errors;
}

/*---------------------------------------------------------------------------*/

uint32_t nbasic_nmessages(const NBasic *nb)
{
    return (uint32_t)nb->messages.n;
}

/*---------------------------------------------------------------------------*/

const char *nbasic_message(const NBasic *nb, uint32_t index)
{
    return index < (uint32_t)nb->messages.n ? nb->messages.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

uint32_t nbasic_noutputs(const NBasic *nb)
{
    return (uint32_t)nb->out_names.n;
}

/*---------------------------------------------------------------------------*/

const char *nbasic_output_name(const NBasic *nb, uint32_t index)
{
    return index < (uint32_t)nb->out_names.n ? nb->out_names.p[index] : NULL;
}

/*---------------------------------------------------------------------------*/

const char *nbasic_output(const NBasic *nb, uint32_t index, uint32_t *size)
{
    if (index >= (uint32_t)nb->out_texts.n)
        return NULL;
    if (size != NULL)
        *size = (uint32_t)(uintptr_t)nb->out_sizes.p[index];
    return nb->out_texts.p[index];
}
