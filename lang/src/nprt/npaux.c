/*
 * AES Everywhere
 * npaux.c: Personal Pascal's AUXSUBS (PASAUX) and ST Pascal Plus's TRIXSUBS (PASTRIX) routines
 * the program declares EXTERNAL, by their names (EXTERNAL's are the C names, as written):
 * rtl/auxsubs.pas declares them, as a program may itself (ST-Computer's Knigge: LPeek, WPoke,
 * LPoke). Addresses are Long_Integers, as those programs keep them: the Atari's system
 * variables ($0-$1FFF) are nprt's page of them (nplowmem.c), anything else the program's own
 * memory, which an Atari Pascal's program has below 4 GB (its globals and heap; not its
 * locals, on the stack: Addr_Integer of a local doesn't fit).
 */

#include "nprt.h"
#include <string.h>
#include <time.h>

static void *i_at(int32_t address)
{
    uint32_t a = (uint32_t)address;
    if (a < 0x2000)
        return np_lowmem(a);
    return (void *)(uintptr_t)a;
}

static int32_t i_addr(const void *p)
{
    return (int32_t)(uint32_t)(uintptr_t)p;
}

/* memory */
uint8_t Peek(int32_t address)
{
    return *(uint8_t *)i_at(address);
}

void Poke(int32_t address, uint8_t value)
{
    *(uint8_t *)i_at(address) = value;
}

int16_t WPeek(int32_t address)
{
    int16_t v;
    memcpy(&v, i_at(address), 2);
    return v;
}

void WPoke(int32_t address, int16_t value)
{
    memcpy(i_at(address), &value, 2);
}

int32_t LPeek(int32_t address)
{
    int32_t v;
    memcpy(&v, i_at(address), 4);
    return v;
}

void LPoke(int32_t address, int32_t value)
{
    memcpy(i_at(address), &value, 4);
}

/* the manual's spellings too */
int16_t Wpeek(int32_t address) __attribute__((alias("WPeek")));
void Wpoke(int32_t address, int16_t value) __attribute__((alias("WPoke")));
int32_t Lpeek(int32_t address) __attribute__((alias("LPeek")));
void Lpoke(int32_t address, int32_t value) __attribute__((alias("LPoke")));

void Move_Byte(int32_t source, int32_t dest, int32_t count)
{
    if (count > 0)
        memmove(i_at(dest), i_at(source), (size_t)count);
}

void Move_Word(int32_t source, int32_t dest, int32_t count)
{
    if (count > 0)
        memmove(i_at(dest), i_at(source), (size_t)count * 2);
}

void Move_Long(int32_t source, int32_t dest, int32_t count)
{
    if (count > 0)
        memmove(i_at(dest), i_at(source), (size_t)count * 4);
}

/* an address as a pointer, a variable's address */
void *Ptr_Byte(int32_t where)
{
    return i_at(where);
}

void *Ptr_Char(int32_t where) __attribute__((alias("Ptr_Byte")));
void *Ptr_Integer(int32_t where) __attribute__((alias("Ptr_Byte")));
void *Ptr_Long_Integer(int32_t where) __attribute__((alias("Ptr_Byte")));

int32_t Addr_Byte(void *v)
{
    return i_addr(v);
}

int32_t Addr_Char(void *v) __attribute__((alias("Addr_Byte")));
int32_t Addr_Integer(void *v) __attribute__((alias("Addr_Byte")));
int32_t Addr_Long_Integer(void *v) __attribute__((alias("Addr_Byte")));

/* I/O: IO_Check(False) leaves an error to IO_Result */
void IO_Check(uint8_t on)
{
    np_iochecking = on != 0;
}

uint8_t IO_State(void)
{
    return np_ioerror() != 0;
}

int16_t IO_Result(void)
{
    return (int16_t)np_ioresult();
}

/* the clock; setting it is the system's, not a program's */
void Get_Time(int16_t *hour, int16_t *minute, int16_t *second)
{
    time_t t = time(NULL);
    struct tm tm;
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    *hour = (int16_t)tm.tm_hour;
    *minute = (int16_t)tm.tm_min;
    *second = (int16_t)tm.tm_sec;
}

void Get_Date(int16_t *month, int16_t *day, int16_t *year)
{
    time_t t = time(NULL);
    struct tm tm;
#if defined(_WIN32)
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    *month = (int16_t)(tm.tm_mon + 1);
    *day = (int16_t)tm.tm_mday;
    *year = (int16_t)(tm.tm_year + 1900);
}

void Set_Time(int16_t hour, int16_t minute, int16_t second)
{
    (void)hour, (void)minute, (void)second;
}

void Set_Date(int16_t month, int16_t day, int16_t year)
{
    (void)month, (void)day, (void)year;
}
