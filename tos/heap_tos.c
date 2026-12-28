/* AES-X on Atari TOS: malloc and its family, instead of MiNTLib's (which looks through every block it has for each call:
 * 2 ms a call on a Falcon with some thousand blocks, and a string that grows to 31 KB took 8 MB).  Free blocks are
 * in lists by size, with the free neighbours joined; the system's memory is taken in pieces that grow with the
 * program, and a piece with nothing in it is given back.
 *
 *   a block      its size and three bits, then its bytes (at 8); the free one's size stands at its end too, which is
 *                the next block's first word: 4 bytes of the program's block, when it is in use
 *   a piece      (GEMDOS's Malloc, or the part of the program's own memory that _stksize < 0 leaves: sbrk) a Piece,
 *                blocks, and an end of size 0
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifndef HEAP_TEST
#include <osbind.h>
extern void *_heapbase;                     /* (MiNTLib's crtinit: set, the program has its own memory) */
void *__sbrk(intptr_t n);
#define SYSTEM_GET(n)   ((void *)Malloc(n))
#define SYSTEM_BACK(p)  Mfree(p)
#endif

int aesx_heap;                              /* (named by what every program has, so that this file is taken) */

typedef struct Block Block;
struct Block {
    uint32_t before;                        /* the block before's size, if that one is free */
    uint32_t head;                          /* the size (8's), and: */
    Block *next, *prev;                     /* free: its list's */
};
enum { USED = 1, BEFORE_USED = 2, FIRST = 4, BITS = 7 };       /* FIRST: its piece's */

typedef struct Piece {
    uint32_t size;                          /* the whole piece's */
    void *base;                             /* as the system gave it */
    uint32_t own;                           /* 1: sbrk's, never given back */
    uint32_t none;
} Piece;

#define HEAD        8                       /* before a block's bytes */
#define LEAST       ((uint32_t)((sizeof(Block) + 7) & ~7))
#define SMALL       64                      /* lists 2..63: sizes 16..504, one each */
#define LISTS       160                     /* then four to each power of two */
#define SIZE(b)     ((b)->head & ~(uint32_t)BITS)
#define AT(b, n)    ((Block *)((char *)(b) + (n)))
#define BYTES(b)    ((void *)((char *)(b) + HEAD))
#define OF(p)       ((Block *)((char *)(p) - HEAD))

static Block *g_list[LISTS];
static uint32_t g_some[LISTS / 32];         /* a bit for each list with something in it */
static uint32_t g_total;                    /* all pieces' bytes */
static uint32_t g_piece = 32768;            /* the least piece (_mallocChunkSize) */
static int g_empty;                         /* pieces with nothing in them that are kept: 0 or 1 */
static int g_zero;                          /* _malloczero */

/* the list for SIZE: above the small ones by its highest bit and the two under it */
static int bin(uint32_t size)
{
    if (size < SMALL * 8)
        return (int)(size >> 3);
    int k = SMALL;
    uint32_t v = size >> 7;                 /* (512: 4) */
    while (v >= 128)
        v >>= 4, k += 16;
    while (v >= 8)
        v >>= 1, k += 4;
    return k + (int)(v & 3);
}

static void put(Block *b, uint32_t size)    /* free, its head's other bits as they are */
{
    int k = bin(size);
    AT(b, size)->before = size;
    b->prev = NULL;
    b->next = g_list[k];
    if (b->next)
        b->next->prev = b;
    g_list[k] = b;
    g_some[k >> 5] |= (uint32_t)1 << (k & 31);
}

static void take(Block *b)
{
    if (b->next)
        b->next->prev = b->prev;
    if (b->prev)
        b->prev->next = b->next;
    else {
        int k = bin(SIZE(b));
        g_list[k] = b->next;
        if (!b->next)
            g_some[k >> 5] &= ~((uint32_t)1 << (k & 31));
    }
}

/* the first list from K on with something in it, -1 none */
static int some_from(int k)
{
    int w = k >> 5;
    if (k >= LISTS)
        return -1;
    uint32_t m = g_some[w] & (~(uint32_t)0 << (k & 31));
    while (!m) {
        if (++w >= LISTS / 32)
            return -1;
        m = g_some[w];
    }
    k = w << 5;
    if (!(m & 0xFFFF))
        m >>= 16, k += 16;
    if (!(m & 0xFF))
        m >>= 8, k += 8;
    while (!(m & 1))
        m >>= 1, k++;
    return k;
}

static Block *find(uint32_t size)
{
    int k = bin(size);
    if (k >= SMALL) {                       /* (its own list has smaller ones too) */
        for (Block *b = g_list[k]; b; b = b->next)
            if (SIZE(b) >= size)
                return b;
        k++;
    }
    k = some_from(k);
    return k < 0 ? NULL : g_list[k];
}

/* a piece of the system's memory with room for SIZE: its one free block (in no list) */
static Block *more(uint32_t size)
{
    uint32_t need = size + sizeof(Piece) + HEAD + 8, want = g_total / 4;
    void *p = NULL;
    int own = 0;
    if (need < size)
        return NULL;
    if (want > 524288)
        want = 524288;
    if (want < g_piece)
        want = g_piece;
    if (want < need || size >= 32768)       /* (a large block: its own piece, given back with it) */
        want = need;
    want = (want + 8191) & ~(uint32_t)8191; /* (MiNT's pages) */
    if (want < need)
        return NULL;
#ifndef HEAP_TEST
    if (_heapbase) {
        want = (need + 1023) & ~(uint32_t)1023;
        p = __sbrk((intptr_t)want), own = 1;
        if (p == (void *)-1)
            p = NULL;
    }
#endif
    if (!p && !own) {
        p = SYSTEM_GET(want);
        if (!p && want > need)              /* (little left: what is needed) */
            p = SYSTEM_GET(want = need);
    }
    if (!p)
        return NULL;
    Piece *at = (Piece *)(((uintptr_t)p + 7) & ~(uintptr_t)7);
    uint32_t in = (want - (uint32_t)((char *)at - (char *)p)) & ~(uint32_t)7;
    at->size = want, at->base = p, at->own = own;
    g_total += want;
    Block *b = (Block *)(at + 1);
    in -= sizeof(Piece) + HEAD;
    b->head = in | BEFORE_USED | FIRST;
    AT(b, in)->head = USED;                 /* the end: size 0 */
    AT(b, in)->before = in;
    return b;
}

/* SIZE of the free block B, in no list: used; the rest free */
static void *use(Block *b, uint32_t size)
{
    uint32_t have = SIZE(b);
    if (have - size >= LEAST) {
        Block *rest = AT(b, size);
        rest->head = (have - size) | BEFORE_USED;
        b->head = size | (b->head & BITS) | USED;
        put(rest, have - size);
    } else {
        b->head |= USED;
        AT(b, have)->head |= BEFORE_USED;
    }
    return BYTES(b);
}

static uint32_t size_for(size_t n)          /* 0: too large */
{
    if (n > 0x7FFFFF00UL)
        return 0;
    uint32_t s = ((uint32_t)n + 4 + 7) & ~(uint32_t)7;         /* (4: the next block's first word is this one's) */
    return s < LEAST ? LEAST : s;
}

/* B alone in its piece */
static int alone(const Block *b) { return (b->head & FIRST) && SIZE(AT(b, SIZE(b))) == 0; }

void *__malloc(size_t n)
{
    uint32_t size = size_for(n);
    Block *b = size ? find(size) : NULL;
    if (b) {
        if (g_empty && alone(b))
            g_empty = 0;
        take(b);
    } else if (!size || !(b = more(size))) {
        errno = ENOMEM;
        return NULL;
    }
    void *p = use(b, size);
    if (g_zero)
        memset(p, 0, n);
    return p;
}

void __free(void *p)
{
    if (!p)
        return;
    Block *b = OF(p);
    uint32_t size = SIZE(b);
    if (!(b->head & USED))                  /* (freed twice) */
        return;
    Block *after = AT(b, size);
    if (!(b->head & BEFORE_USED)) {
        Block *was = AT(b, -(int32_t)b->before);
        take(was);
        size += SIZE(was);
        b->head = 0;                        /* (a second free of it is still seen) */
        b = was;
    }
    if (!(after->head & USED)) {
        take(after);
        size += SIZE(after);
        after = AT(b, size);
    }
    b->head = size | (b->head & (BEFORE_USED | FIRST));
    after->head &= ~(uint32_t)BEFORE_USED;
    if (alone(b)) {
        Piece *at = (Piece *)b - 1;
        if (!at->own && (g_empty || at->size > 65536)) {
            g_total -= at->size;
            SYSTEM_BACK(at->base);
            return;
        }
        if (!at->own)
            g_empty = 1;
    }
    put(b, size);
}

/* B's size made SIZE, what is left over free */
static void cut(Block *b, uint32_t size)
{
    uint32_t have = SIZE(b);
    if (have - size < LEAST)
        return;
    Block *rest = AT(b, size);
    rest->head = (have - size) | BEFORE_USED | USED;
    b->head = size | (b->head & BITS);
    __free(BYTES(rest));
}

void *__realloc(void *p, size_t n)
{
    if (!p)
        return __malloc(n);
    if (!n) {
        __free(p);
        return NULL;
    }
    uint32_t size = size_for(n);
    if (!size) {
        errno = ENOMEM;
        return NULL;
    }
    Block *b = OF(p);
    uint32_t have = SIZE(b);
    if (size > have) {
        Block *after = AT(b, have);
        uint32_t with = have + SIZE(after);
        if ((after->head & USED) || with < size) {
            void *q = __malloc(n);
            if (q) {
                memcpy(q, p, have - 4);
                __free(p);
            }
            return q;
        }
        take(after);
        b->head = with | (b->head & BITS);
        AT(b, with)->head |= BEFORE_USED;
    }
    cut(b, size);
    return p;
}

void *__calloc(size_t n, size_t each)
{
    unsigned long long all = (unsigned long long)n * each;
    void *p = all <= 0x7FFFFF00UL ? __malloc((size_t)all) : NULL;
    if (p)
        memset(p, 0, (size_t)all);
    else
        errno = ENOMEM;
    return p;
}

void *__memalign(size_t to, size_t n)
{
    if (to <= 8)
        return __malloc(n);
    if (n > 0x7FFFFF00UL - to - LEAST) {
        errno = ENOMEM;
        return NULL;
    }
    char *p = __malloc(n + to + LEAST);
    if (!p)
        return NULL;
    if ((uintptr_t)p % to) {
        char *q = p + LEAST;
        q += (to - (uintptr_t)q % to) % to;
        Block *b = OF(p), *c = OF(q);
        uint32_t have = SIZE(b), lead = (uint32_t)(q - p);
        c->head = (have - lead) | USED | BEFORE_USED;
        b->head = lead | (b->head & BITS);
        __free(p);
        p = q;
    }
    cut(OF(p), size_for(n));
    return p;
}

int __posix_memalign(void **p, size_t to, size_t n)
{
    if (to < sizeof(void *) || (to & (to - 1)))
        return EINVAL;
    void *q = __memalign(to, n);
    if (!q)
        return ENOMEM;
    *p = q;
    return 0;
}

void __mallocChunkSize(size_t n) { g_piece = n < 8192 ? 8192 : (uint32_t)n; }
void __malloczero(int on) { g_zero = on; }

#ifndef HEAP_TEST
void *malloc(size_t n) __attribute__((alias("__malloc")));
void free(void *p) __attribute__((alias("__free")));
void *realloc(void *p, size_t n) __attribute__((alias("__realloc")));
void *calloc(size_t n, size_t each) __attribute__((alias("__calloc")));
void *memalign(size_t to, size_t n) __attribute__((alias("__memalign")));
void *aligned_alloc(size_t to, size_t n) __attribute__((alias("__memalign")));
int posix_memalign(void **p, size_t to, size_t n) __attribute__((alias("__posix_memalign")));
void _mallocChunkSize(size_t n) __attribute__((alias("__mallocChunkSize")));
void _malloczero(int on) __attribute__((alias("__malloczero")));
#endif
