/*
 * AES-X
 * npres.c: the resources in a program, {$R file.res} and {$R file.rc}: gxpascal puts a unit's in its C (res.c) as a
 * table, which the unit gives here before the program's body; found by type and name as Windows's FindResource does, on
 * every system. On Windows what is not among them is looked for in the .exe itself.
 */

#include "nprt.h"
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static np_resset_t *i_SETS;

void np_res_add(np_resset_t *set)
{
    np_resset_t **at = &i_SETS;
    while (*at != NULL)
        at = &(*at)->next;
    *at = set;
}

/* a name's or a type's number: below 65536 it is one (Windows's MAKEINTRESOURCE), "#123" too; -1 a name */
static int32_t i_hash(const char *s)
{
    if (*s == '#' && s[1] >= '0' && s[1] <= '9')
        return (int32_t)(strtoul(s + 1, NULL, 10) & 65535);
    return -1;
}

static int32_t i_number(const char *s)
{
    return (uintptr_t)s < 65536 ? (int32_t)(uintptr_t)s : i_hash(s);
}

static int i_same(const char *a, int32_t an, const char *b, int32_t bn)
{
    if (an >= 0 || b == NULL)
        return b == NULL && an == bn;
    while (*a != '\0' && *b != '\0')
    {
        int x = (uint8_t)*a++, y = (uint8_t)*b++;
        if (x >= 'a' && x <= 'z')
            x -= 32;
        if (y >= 'a' && y <= 'z')
            y -= 32;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

static const np_resource_t *i_look(const char *name, int32_t n, const char *type, int32_t t)
{
    int32_t i;
    const np_resset_t *s;
    for (s = i_SETS; s != NULL; s = s->next)
        for (i = 0; i < s->n; i++)
            if (i_same(type, t, s->tab[i].type, s->tab[i].typenum) && i_same(name, n, s->tab[i].name, s->tab[i].namenum))
                return &s->tab[i];
    return NULL;
}

static const np_resource_t *i_find(const char *name, const char *type)
{
    int32_t n = i_number(name), t = i_number(type);
    const np_resource_t *r = i_look(name, n, type, t);
#ifdef __wasm__
    /* a page's memory begins at 0, its constants at 1024: a text of the program can have an address below 65536. What is
       no resource's number is looked for as that text */
    int nlow = (uintptr_t)name >= 1024 && (uintptr_t)name < 65536, tlow = (uintptr_t)type >= 1024 && (uintptr_t)type < 65536;
    if (r == NULL && nlow)
        r = i_look(name, i_hash(name), type, t);
    if (r == NULL && tlow)
        r = i_look(name, n, type, i_hash(type));
    if (r == NULL && nlow && tlow)
        r = i_look(name, i_hash(name), type, i_hash(type));
#endif
    return r;
}

/* one of the program's own, not a handle of Windows's */
static const np_resource_t *i_own(NPUPtr h)
{
    const np_resset_t *s;
    for (s = i_SETS; s != NULL; s = s->next)
        if (h >= (uintptr_t)s->tab && h < (uintptr_t)(s->tab + s->n))
            return (const np_resource_t *)(uintptr_t)h;
    return NULL;
}

NPUPtr np_res_find(NPUPtr module, uint8_t *name, uint8_t *type)
{
    const np_resource_t *r = module == 0 || module == np_hinstance() || module == np_maininstance() ? i_find((const char *)name, (const char *)type) : NULL;
#ifdef _WIN32
    if (r == NULL)
        return (uintptr_t)FindResourceA((HMODULE)(uintptr_t)module, (const char *)name, (const char *)type);
#endif
    return (uintptr_t)r;
}

uint32_t np_res_size(NPUPtr module, NPUPtr res)
{
    const np_resource_t *r = i_own(res);
#ifdef _WIN32
    if (r == NULL && res != 0)
        return SizeofResource((HMODULE)(uintptr_t)module, (HRSRC)(uintptr_t)res);
#endif
    (void)module;
    return r != NULL ? r->size : 0;
}

/* (its handle is its address, as on Windows) */
NPUPtr np_res_load(NPUPtr module, NPUPtr res)
{
    const np_resource_t *r = i_own(res);
#ifdef _WIN32
    if (r == NULL && res != 0)
        return (uintptr_t)LoadResource((HMODULE)(uintptr_t)module, (HRSRC)(uintptr_t)res);
#endif
    (void)module;
    return r != NULL ? (uintptr_t)r->data : 0;
}

void *np_res_lock(NPUPtr data)
{
    return (void *)(uintptr_t)data;
}

/* string ID of the string tables, in UTF-8 into TEXT (NULL: its length alone); its length, 0 there is none */
int32_t np_res_string(uint32_t id, uint8_t *text)
{
    NPUPtr h = np_res_find(0, (uint8_t *)(uintptr_t)((id & 65535) / 16 + 1), (uint8_t *)6);
    const uint8_t *p = (const uint8_t *)(uintptr_t)np_res_load(0, h);
    uint32_t left = np_res_size(0, h) / 2, i, n = 0, len = 0;
    if (p == NULL)
        return 0;
    for (i = 0; left > 0; i++)
    {
        n = p[0] | (uint32_t)p[1] << 8;
        p += 2, left--;
        if (n > left)
            n = left;
        if (i == id % 16)
            break;
        p += 2 * n, left -= n;
        n = 0;
    }
    for (i = 0; i < n; i++)
    {
        uint32_t c = p[2 * i] | (uint32_t)p[2 * i + 1] << 8;
        char u[4];
        int k = 0;
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n)
        {
            uint32_t d = p[2 * i + 2] | (uint32_t)p[2 * i + 3] << 8;
            if (d >= 0xDC00 && d < 0xE000)
                c = 0x10000 + ((c - 0xD800) << 10) + (d - 0xDC00), i++;
        }
        if (c < 0x80)
            u[k++] = (char)c;
        else if (c < 0x800)
            u[k++] = (char)(0xC0 | c >> 6), u[k++] = (char)(0x80 | (c & 63));
        else if (c < 0x10000)
            u[k++] = (char)(0xE0 | c >> 12), u[k++] = (char)(0x80 | (c >> 6 & 63)), u[k++] = (char)(0x80 | (c & 63));
        else
            u[k++] = (char)(0xF0 | c >> 18), u[k++] = (char)(0x80 | (c >> 12 & 63)), u[k++] = (char)(0x80 | (c >> 6 & 63)),
            u[k++] = (char)(0x80 | (c & 63));
        if (text != NULL)
            memcpy(text + len, u, (size_t)k);
        len += (uint32_t)k;
    }
    return (int32_t)len;
}
