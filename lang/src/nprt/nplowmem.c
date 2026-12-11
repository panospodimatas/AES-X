/*
 * AES-X
 * nplowmem.c: the Atari's system variables ($0..$1FFF), for its Pascals' programs (var hz200:
 * LongInt absolute $4BA; ObjectGEM reads them through Supexec): a page of them, made when first
 * read. Its addresses fit in 32 bits where the system can place it there (GemX, Linux x86-64:
 * MAP_32BIT), since those programs keep addresses in LongInts (_sysbase's OS header). The values
 * are this machine's byte order, as the programs read them here.
 *
 *   $462 _vbclock, $466 _frclock   vertical blanks, 50 a second
 *   $484 conterm                   7: key click, key repeat, bell
 *   $4BA _hz_200                   the 200 Hz timer, since the program began
 *   $4F2 _sysbase                  the OS header at $800: TOS 4.04, its country USA
 *   $42E phystop, $432 _membot, $436 _memtop, $44C sshiftmd (2: high), $446 _bootdev (2: C:)
 *
 * And those programs' heap: New and GetMem below 4 GB (np_lowheap, which an Atari Pascal's
 * program's main calls first; GemX links such a program low too, not as PIE), since they keep
 * pointers in LongInts and pass them to the AES as two words (ObjectGEM's wind_set titles). An
 * area reserved at once (its pages the system's when first touched), blocks by powers of two from
 * 32 bytes, each size's freed blocks kept for the next of that size. Elsewhere (Windows, a
 * system with no MAP_32BIT) np_lowheap does nothing: the heap is malloc's.
 */

#include "nprt.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#include <sys/mman.h>
#if !defined(MAP_NORESERVE)
#define MAP_NORESERVE 0                     /* (FreeBSD: none; its pages are the system's when first touched anyway) */
#endif
#endif

int np_lowheap_on = 0;

#define i_CLASSES 30 /* 32 bytes .. 16 GB, the area's size the limit */

typedef struct i_block_t
{
    uint64_t cls; /* its size class: 1 << cls bytes, this header included */
    uint64_t magic;
} i_Block;

#define i_MAGIC 0x4E504C4F57484541ULL /* NPLOWHEA */

static uint8_t *i_area = NULL, *i_top = NULL, *i_end = NULL;
static void *i_free[i_CLASSES];
#if !defined(_WIN32)
static pthread_mutex_t i_lock = PTHREAD_MUTEX_INITIALIZER;
#endif

void np_lowheap(void)
{
#if !defined(_WIN32) && defined(MAP_32BIT)
    static const size_t sizes[] = {(size_t)1 << 30, (size_t)512 << 20, (size_t)256 << 20, (size_t)64 << 20};
    size_t i;
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]) && i_area == NULL; i++)
    {
        void *p = mmap(NULL, sizes[i], PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_32BIT, -1, 0);
        if (p != MAP_FAILED)
        {
            i_area = i_top = p;
            i_end = i_area + sizes[i];
        }
    }
    np_lowheap_on = i_area != NULL;
#endif
}

int np_is_low(const void *p)
{
    return p != NULL && i_area != NULL && (const uint8_t *)p >= i_area && (const uint8_t *)p < i_end;
}

void *np_low_alloc(size_t size)
{
    uint64_t cls = 5;
    i_Block *b = NULL;
    while (((uint64_t)1 << cls) < size + sizeof(i_Block) && cls < i_CLASSES - 1)
        cls++;
    if (((uint64_t)1 << cls) < size + sizeof(i_Block))
        return NULL;
#if !defined(_WIN32)
    pthread_mutex_lock(&i_lock);
#endif
    if (i_free[cls] != NULL)
    {
        b = (i_Block *)i_free[cls] - 1;
        i_free[cls] = *(void **)i_free[cls];
    }
    else if (i_top != NULL && (size_t)(i_end - i_top) >= ((size_t)1 << cls))
    {
        b = (i_Block *)i_top;
        i_top += (size_t)1 << cls;
    }
#if !defined(_WIN32)
    pthread_mutex_unlock(&i_lock);
#endif
    if (b == NULL)
        return NULL;
    b->cls = cls;
    b->magic = i_MAGIC;
    memset(b + 1, 0, ((size_t)1 << cls) - sizeof(i_Block));
    return b + 1;
}

void np_low_free(void *p)
{
    i_Block *b;
    if (!np_is_low(p))
        return;
    b = (i_Block *)p - 1;
    if (b->magic != i_MAGIC || b->cls >= i_CLASSES)
        return;
#if !defined(_WIN32)
    pthread_mutex_lock(&i_lock);
#endif
    *(void **)p = i_free[b->cls];
    i_free[b->cls] = p;
#if !defined(_WIN32)
    pthread_mutex_unlock(&i_lock);
#endif
}

void *np_low_realloc(void *p, size_t size)
{
    void *q;
    size_t old;
    if (p == NULL)
        return np_lowheap_on ? np_low_alloc(size) : calloc(1, size);
    if (!np_is_low(p))
        return realloc(p, size);
    old = ((size_t)1 << ((i_Block *)p - 1)->cls) - sizeof(i_Block);
    if (size <= old)
        return p;
    q = np_low_alloc(size);
    if (q == NULL)
        return NULL;
    memcpy(q, p, old);
    np_low_free(p);
    return q;
}

#define i_SIZE 0x2000

static uint8_t *i_page = NULL;
static int64_t i_start = 0;

static int64_t i_ms(void)
{
#if defined(_WIN32)
    return (int64_t)GetTickCount64();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
#endif
}

static void i_put32(uint32_t at, uint32_t v)
{
    memcpy(i_page + at, &v, 4);
}

static void i_put16(uint32_t at, uint16_t v)
{
    memcpy(i_page + at, &v, 2);
}

static void i_init(void)
{
    uint32_t base, hdr = 0x800;
#if defined(_WIN32)
    i_page = VirtualAlloc(NULL, i_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
    void *p = MAP_FAILED;
#if defined(MAP_32BIT)
    p = mmap(NULL, i_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
#endif
    if (p == MAP_FAILED)
        p = mmap(NULL, i_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    i_page = p == MAP_FAILED ? NULL : p;
#endif
    if (i_page == NULL)
    {
        static uint8_t fallback[i_SIZE];
        i_page = fallback;
    }
    memset(i_page, 0, i_SIZE);
    i_start = i_ms();
    base = (uint32_t)(uintptr_t)i_page;
    i_put32(0x42E, 0x00E00000);   /* phystop: 14 MB */
    i_put32(0x432, 0x00010000);   /* _membot */
    i_put32(0x436, 0x00E00000);   /* _memtop */
    i_put16(0x446, 2);            /* _bootdev: C: */
    i_page[0x44C] = 2;            /* sshiftmd: high resolution */
    i_page[0x484] = 7;            /* conterm */
    i_put32(0x4F2, base + hdr);   /* _sysbase */
    /* the OS header */
    i_put16(hdr + 0, 0x602E);     /* os_entry: bra */
    i_put16(hdr + 2, 0x0404);     /* os_version: TOS 4.04 */
    i_put32(hdr + 8, base + hdr); /* os_beg */
    i_put32(hdr + 24, 0x03081993); /* os_date: 8 March 1993, BCD */
    i_put16(hdr + 28, 0);         /* os_conf: USA, NTSC */
    i_put16(hdr + 30, (uint16_t)(((1993 - 1980) << 9) | (3 << 5) | 8)); /* os_dosdate */
    i_put32(hdr + 36, base + 0x1000); /* pkbshift: a byte of the page, 0 */
    i_put32(hdr + 40, base + 0x1004); /* p_run: no basepage */
}

/* Pure Pascal's Test68881: no 68881 (the floating point is this machine's) */
int16_t np_test68881(void)
{
    return 0;
}

/* The address of system variable addr in the page; the clocks made current */
void *np_lowmem(int64_t addr)
{
    int64_t ms;
    if (i_page == NULL)
        i_init();
    ms = i_ms() - i_start;
    i_put32(0x4BA, (uint32_t)(ms / 5));
    i_put32(0x466, (uint32_t)(ms / 20));
    i_put32(0x462, (uint32_t)(ms / 20));
    return i_page + (addr & (i_SIZE - 1));
}
