/*
 * AES-X
 * nprt (and gxrt, gxrt/gxatomic8.c): the 64-bit atomics where the CPU has none -- 32-bit RISC-V, the 68000s (A12)
 *
 * clang calls libatomic's __atomic_*_8 for an 8-byte atomic the CPU cannot do (rv32's A extension is 32-bit only), and
 * the systems' C libraries (NetBSD's, Buildroot's) give only the 1-, 2- and 4-byte ones.  These do it under one of 16
 * spin locks, chosen by the address, taken with the CPU's own 4-byte atomics.  Each function is in this object alone,
 * with nothing else, so a program with both libraries links the first one's.
 */

typedef int npatomic8_unit;          /* (ISO C: not an empty unit elsewhere) */

#if ((defined(__riscv) && __riscv_xlen == 32) || defined(__m68k__)) && !defined(__GCC_HAVE_SYNC_COMPARE_AND_SWAP_8)

#include <stdint.h>

static volatile int i_locks[16];

static volatile int *i_lock(const volatile void *p)
{
    volatile int *l = &i_locks[((uintptr_t)p >> 3) & 15];
    while (__atomic_exchange_n(l, 1, __ATOMIC_ACQUIRE) != 0)
        while (__atomic_load_n(l, __ATOMIC_RELAXED) != 0)
            ;
    return l;
}

static void i_unlock(volatile int *l)
{
    __atomic_store_n(l, 0, __ATOMIC_RELEASE);
}

uint64_t __atomic_load_8(const volatile void *p, int model)
{
    volatile int *l = i_lock(p);
    uint64_t v = *(const volatile uint64_t *)p;
    (void)model;
    i_unlock(l);
    return v;
}

void __atomic_store_8(volatile void *p, uint64_t v, int model)
{
    volatile int *l = i_lock(p);
    (void)model;
    *(volatile uint64_t *)p = v;
    i_unlock(l);
}

uint64_t __atomic_exchange_8(volatile void *p, uint64_t v, int model)
{
    volatile int *l = i_lock(p);
    uint64_t old = *(volatile uint64_t *)p;
    (void)model;
    *(volatile uint64_t *)p = v;
    i_unlock(l);
    return old;
}

_Bool __atomic_compare_exchange_8(volatile void *p, void *expected, uint64_t desired, int success, int failure)
{
    volatile int *l = i_lock(p);
    uint64_t old = *(volatile uint64_t *)p;
    _Bool same = old == *(uint64_t *)expected;
    (void)success;
    (void)failure;
    if (same)
        *(volatile uint64_t *)p = desired;
    else
        *(uint64_t *)expected = old;
    i_unlock(l);
    return same;
}

#define I_FETCH(name, op)                                                                                             \
    uint64_t __atomic_fetch_##name##_8(volatile void *p, uint64_t v, int model)                                       \
    {                                                                                                                 \
        volatile int *l = i_lock(p);                                                                                  \
        uint64_t old = *(volatile uint64_t *)p;                                                                       \
        (void)model;                                                                                                  \
        *(volatile uint64_t *)p = old op v;                                                                           \
        i_unlock(l);                                                                                                  \
        return old;                                                                                                   \
    }                                                                                                                 \
    uint64_t __atomic_##name##_fetch_8(volatile void *p, uint64_t v, int model)                                       \
    {                                                                                                                 \
        return __atomic_fetch_##name##_8(p, v, model) op v;                                                           \
    }

I_FETCH(add, +)
I_FETCH(sub, -)
I_FETCH(and, &)
I_FETCH(or, |)
I_FETCH(xor, ^)

#endif
