/* npwide.c: UTF-16 text (WideChar, PWideChar, arrays of WideChar) from and to the strings' UTF-8 */

#include "nprt.h"
#include <stdlib.h>

/*---------------------------------------------------------------------------*/

/* The character at s[*i], *i moved behind it; a byte that is no UTF-8 is the character of its number (Latin-1) */
static uint32_t i_u8next(const char *s, int64_t len, int64_t *i)
{
    const uint8_t *p = (const uint8_t *)s + *i;
    int64_t left = len - *i;
    uint32_t c = p[0], v;
    int n = c >= 0xF0 && c < 0xF8 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0, k;
    if (c < 0x80 || n == 0 || left <= n)
    {
        *i += 1;
        return c;
    }
    v = c & (0x3Fu >> n);
    for (k = 1; k <= n; k++)
    {
        if ((p[k] & 0xC0) != 0x80)
        {
            *i += 1;
            return c;
        }
        v = v << 6 | (p[k] & 0x3F);
    }
    if ((n == 2 && v < 0x800) || (n == 3 && (v < 0x10000 || v > 0x10FFFF)))
    {
        *i += 1;
        return c;
    }
    *i += n + 1;
    return v;
}

/*---------------------------------------------------------------------------*/

/* s as UTF-16, n units at most: how many (d NULL: only counted) */
static int64_t i_units(uint16_t *d, int64_t n, const char *s, int64_t len)
{
    int64_t i = 0, u = 0;
    while (i < len)
    {
        uint32_t c = i_u8next(s, len, &i);
        int k = c >= 0x10000 ? 2 : 1;
        if (u + k > n)
            break;
        if (d != NULL && k == 2)
        {
            d[u] = (uint16_t)(0xD800 | ((c - 0x10000) >> 10));
            d[u + 1] = (uint16_t)(0xDC00 | ((c - 0x10000) & 0x3FF));
        }
        else if (d != NULL)
            d[u] = (uint16_t)c;
        u += k;
    }
    return u;
}

/*---------------------------------------------------------------------------*/

GxStr np_w2s(const uint16_t *p, int64_t n)
{
    char small[256], *b = small;
    int64_t i, o = 0;
    GxStr r;
    if (p == NULL || n <= 0)
        return NULL;
    if (n * 3 > (int64_t)sizeof(small) && (b = malloc((size_t)n * 3)) == NULL)
        np_runerror(203);
    for (i = 0; i < n; i++)
    {
        uint32_t c = p[i];
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && p[i + 1] >= 0xDC00 && p[i + 1] < 0xE000)
            c = 0x10000 + ((c - 0xD800) << 10) + (p[++i] - 0xDC00u);
        else if (c >= 0xD800 && c < 0xE000)
            c = 0xFFFD; /* half a pair */
        if (c < 0x80)
            b[o++] = (char)c;
        else if (c < 0x800)
        {
            b[o++] = (char)(0xC0 | c >> 6);
            b[o++] = (char)(0x80 | (c & 0x3F));
        }
        else if (c < 0x10000)
        {
            b[o++] = (char)(0xE0 | c >> 12);
            b[o++] = (char)(0x80 | (c >> 6 & 0x3F));
            b[o++] = (char)(0x80 | (c & 0x3F));
        }
        else
        {
            b[o++] = (char)(0xF0 | c >> 18);
            b[o++] = (char)(0x80 | (c >> 12 & 0x3F));
            b[o++] = (char)(0x80 | (c >> 6 & 0x3F));
            b[o++] = (char)(0x80 | (c & 0x3F));
        }
    }
    r = gx_snew(b, (int32_t)o);
    if (b != small)
        free(b);
    return r;
}

/*---------------------------------------------------------------------------*/

GxStr np_wchar2s(uint16_t c)
{
    return np_w2s(&c, 1);
}

/*---------------------------------------------------------------------------*/

int64_t np_wlen(const uint16_t *p)
{
    int64_t n = 0;
    while (p != NULL && p[n] != 0)
        n++;
    return n;
}

/*---------------------------------------------------------------------------*/

GxStr np_pwchar2s(const uint16_t *p)
{
    return np_w2s(p, np_wlen(p));
}

/*---------------------------------------------------------------------------*/

GxStr np_wcarr2s(const uint16_t *a, int64_t n)
{
    int64_t len = 0;
    while (len < n && a[len] != 0)
        len++;
    return np_w2s(a, len);
}

/*---------------------------------------------------------------------------*/

GxStr np_s2w(GxStr s)
{
    const char *b = s != NULL ? s->s : "";
    int64_t len = np_slen(s), n = i_units(NULL, INT64_MAX, b, len);
    uint16_t *w = malloc((size_t)(n + 1) * 2);
    GxStr r;
    if (w == NULL)
        np_runerror(203);
    i_units(w, n, b, len);
    w[n] = 0;
    r = gx_snew((const char *)w, (int32_t)((n + 1) * 2));
    free(w);
    return r;
}

/*---------------------------------------------------------------------------*/

/* A string into a zero-based array of WideChar: its characters (n at most), then #0s */
void np_wchars(uint16_t *d, int64_t n, GxStr s)
{
    int64_t u = s != NULL ? i_units(d, n, s->s, s->len) : 0;
    for (; u < n; u++)
        d[u] = 0;
}
