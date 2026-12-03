/*
 * AES Everywhere
 * rscconv.c: an Atari resource (.RSC, as Pure Pascal's {$L file.o} objects carry one) made into
 * one of a 64-bit GEM's layouts -- GemX's: the same 18-word header in this machine's byte order,
 * then objects of 32 bytes (ob_spec 64 bits), TEDINFOs of 40, ICONBLKs of 48, BITBLKs of 24, the
 * trees', free strings' and free images' tables of 64-bit entries, the strings, the images. Every
 * address is still an offset from the resource's start, as in the file: the program fixes them
 * itself, adding the resource's address (ObjectGEM's FixResource), or the AES does. The strings
 * are UTF-8, as GemX's AES takes them (an Atari's characters made so: its umlauts, ß; an edited
 * text keeps room for three bytes a character), the images' words in this machine's order (as
 * GemX's own rsrc_load has them). A resource of more than 64 KB this way is not made (the
 * header's offsets are words).
 */

#include "np.inl"
#include <stdlib.h>
#include <string.h>

/* The Atari ST's characters 80h-FFh (GemX's codepages.h, the bare-metal edition's table) */
static const uint16_t i_ATARI[128] = {
    0x00C7, 0x00FC, 0x00E9, 0x00E2, 0x00E4, 0x00E0, 0x00E5, 0x00E7, 0x00EA, 0x00EB, 0x00E8, 0x00EF, 0x00EE, 0x00EC, 0x00C4, 0x00C5,
    0x00C9, 0x00E6, 0x00C6, 0x00F4, 0x00F6, 0x00F2, 0x00FB, 0x00F9, 0x00FF, 0x00D6, 0x00DC, 0x00A2, 0x00A3, 0x00A5, 0x00DF, 0x0192,
    0x00E1, 0x00ED, 0x00F3, 0x00FA, 0x00F1, 0x00D1, 0x00AA, 0x00BA, 0x00BF, 0x2310, 0x00AC, 0x00BD, 0x00BC, 0x00A1, 0x00AB, 0x00BB,
    0x00E3, 0x00F5, 0x00D8, 0x00F8, 0x0153, 0x0152, 0x00C0, 0x00C3, 0x00D5, 0x00A8, 0x00B4, 0x2020, 0x00B6, 0x00A9, 0x00AE, 0x2122,
    0x0133, 0x0132, 0x05D0, 0x05D1, 0x05D2, 0x05D3, 0x05D4, 0x05D5, 0x05D6, 0x05D7, 0x05D8, 0x05D9, 0x05DB, 0x05DC, 0x05DE, 0x05E0,
    0x05E1, 0x05E2, 0x05E4, 0x05E6, 0x05E7, 0x05E8, 0x05E9, 0x05EA, 0x05DF, 0x05DA, 0x05DD, 0x05E3, 0x05E5, 0x00A7, 0x2227, 0x221E,
    0x03B1, 0x03B2, 0x0393, 0x03C0, 0x03A3, 0x03C3, 0x00B5, 0x03C4, 0x03A6, 0x0398, 0x03A9, 0x03B4, 0x222E, 0x03D5, 0x2208, 0x2229,
    0x2261, 0x00B1, 0x2265, 0x2264, 0x2320, 0x2321, 0x00F7, 0x2248, 0x00B0, 0x2219, 0x00B7, 0x221A, 0x207F, 0x00B2, 0x00B3, 0x00AF,
};

/* GEM's object types whose ob_spec is an offset */
#define G_BOXTEXT 22
#define G_IMAGE 23
#define G_BUTTON 26
#define G_TEXT 21
#define G_FTEXT 29
#define G_FBOXTEXT 30
#define G_ICON 31
#define G_TITLE 32
#define G_CICON 33
#define G_STRING 28

typedef struct
{
    const uint8_t *f; /* the file */
    size_t n;
    uint8_t *o; /* the image being made */
    size_t on, cap;
    size_t *smap; /* a string's or an image's offset in the file -> in the image (0: not yet) */
} i_Conv;

static unsigned i_w16(const uint8_t *p)
{
    return (unsigned)p[0] << 8 | p[1];
}

static unsigned long i_w32(const uint8_t *p)
{
    return (unsigned long)i_w16(p) << 16 | i_w16(p + 2);
}

static void i_put16(i_Conv *c, size_t at, unsigned v)
{
    c->o[at] = (uint8_t)v;
    c->o[at + 1] = (uint8_t)(v >> 8);
}

static void i_put64(i_Conv *c, size_t at, uint64_t v)
{
    int k;
    for (k = 0; k < 8; k++)
        c->o[at + (size_t)k] = (uint8_t)(v >> (8 * k));
}

static int i_room(i_Conv *c, size_t more)
{
    if (c->on + more > c->cap)
    {
        size_t cap = (c->on + more) * 2 + 256;
        uint8_t *o = realloc(c->o, cap);
        if (o == NULL)
            return 0;
        memset(o + c->cap, 0, cap - c->cap);
        c->o = o;
        c->cap = cap;
    }
    return 1;
}

/* The header's sense, an ST's (big-endian) file's */
static int i_header_ok(const uint8_t *f, size_t n)
{
    unsigned obj, ted, ib, bb, frstr, frimg, tr, nobs, ntree, nted, nib, nbb, nstr, nimg, size;
    if (n < 36)
        return 0;
    obj = i_w16(f + 2), ted = i_w16(f + 4), ib = i_w16(f + 6), bb = i_w16(f + 8);
    frstr = i_w16(f + 10), frimg = i_w16(f + 16), tr = i_w16(f + 18);
    nobs = i_w16(f + 20), ntree = i_w16(f + 22), nted = i_w16(f + 24), nib = i_w16(f + 26);
    nbb = i_w16(f + 28), nstr = i_w16(f + 30), nimg = i_w16(f + 32), size = i_w16(f + 34);
    return size <= n && size >= 36 && obj + nobs * 24u <= size && ted + nted * 28u <= size && ib + nib * 34u <= size &&
           bb + nbb * 14u <= size && tr + ntree * 4u <= size && frstr + nstr * 4u <= size && frimg + nimg * 4u <= size &&
           ntree <= nobs && nobs < 8192;
}

/* A string of the file (at off) in the image, UTF-8, room bytes at least: its offset there; 0 for none */
static size_t i_string(i_Conv *c, unsigned long off, size_t room)
{
    const uint8_t *s;
    size_t len = 0, k, at, need;
    int utf8 = 1;
    if (off == 0 || off >= c->n)
        return 0;
    if (c->smap[off] != 0)
        return c->smap[off];
    s = c->f + off;
    while (off + len < c->n && s[len] != 0)
        len++;
    for (k = 0; k < len && utf8;)
    {
        unsigned ch = s[k];
        int more = ch < 0x80 ? 0 : ch >= 0xC2 && ch < 0xE0 ? 1 : ch >= 0xE0 && ch < 0xF0 ? 2 : ch >= 0xF0 && ch < 0xF5 ? 3 : -1, j;
        if (more < 0)
        {
            utf8 = 0;
            break;
        }
        k++;
        for (j = 0; j < more; j++, k++)
            if (k >= len || (s[k] & 0xC0) != 0x80)
                utf8 = 0;
    }
    need = (utf8 ? len : 3 * len) + 1;
    if (room > need)
        need = room;
    if (!i_room(c, need))
        return 0;
    at = c->on;
    if (utf8)
        memcpy(c->o + at, s, len);
    else
    {
        size_t o = at;
        for (k = 0; k < len; k++)
        {
            uint32_t u = s[k] < 0x80 ? s[k] : i_ATARI[s[k] - 0x80];
            if (u < 0x80)
                c->o[o++] = (uint8_t)u;
            else if (u < 0x800)
            {
                c->o[o++] = (uint8_t)(0xC0 | u >> 6);
                c->o[o++] = (uint8_t)(0x80 | (u & 0x3F));
            }
            else
            {
                c->o[o++] = (uint8_t)(0xE0 | u >> 12);
                c->o[o++] = (uint8_t)(0x80 | (u >> 6 & 0x3F));
                c->o[o++] = (uint8_t)(0x80 | (u & 0x3F));
            }
        }
    }
    c->on += need;
    c->smap[off] = at;
    return at;
}

/* An image of the file (at off, bytes long) in the image, its words in this machine's order */
static size_t i_image(i_Conv *c, unsigned long off, size_t bytes)
{
    size_t at, k;
    if (off == 0 || off >= c->n)
        return 0;
    if (c->smap[off] != 0)
        return c->smap[off];
    if (off + bytes > c->n)
        bytes = c->n - off;
    c->on = (c->on + 1) & ~(size_t)1;
    if (!i_room(c, bytes + 2))
        return 0;
    at = c->on;
    for (k = 0; k + 1 < bytes; k += 2)
    {
        c->o[at + k] = c->f[off + k + 1];
        c->o[at + k + 1] = c->f[off + k];
    }
    c->on += bytes;
    c->smap[off] = at;
    return at;
}

/*
 * f, n bytes: an Atari's .RSC? Then *out (malloc's) the resource in the 64-bit layout, *outn its
 * bytes: 1. 0: not a resource (or too big this way).
 */
int np_rsc_native(const uint8_t *f, size_t n, uint8_t **out, size_t *outn)
{
    i_Conv cc, *c = &cc;
    unsigned o_obj, o_ted, o_ib, o_bb, o_frstr, o_frimg, o_tr, nobs, ntree, nted, nib, nbb, nstr, nimg, size;
    size_t a_obj, a_ted, a_ib, a_bb, a_tr, a_frstr, a_frimg, a_str;
    unsigned i;
    *out = NULL;
    *outn = 0;
    if (!i_header_ok(f, n))
        return 0;
    size = i_w16(f + 34);
    o_obj = i_w16(f + 2), o_ted = i_w16(f + 4), o_ib = i_w16(f + 6), o_bb = i_w16(f + 8);
    o_frstr = i_w16(f + 10), o_frimg = i_w16(f + 16), o_tr = i_w16(f + 18);
    nobs = i_w16(f + 20), ntree = i_w16(f + 22), nted = i_w16(f + 24), nib = i_w16(f + 26);
    nbb = i_w16(f + 28), nstr = i_w16(f + 30), nimg = i_w16(f + 32);
    memset(c, 0, sizeof(*c));
    c->f = f;
    c->n = size;
    c->smap = calloc(size + 1, sizeof(size_t));
    if (c->smap == NULL)
        return 0;
    /* the fixed parts, in order */
    a_obj = 40;
    a_ted = a_obj + (size_t)nobs * 32;
    a_ib = a_ted + (size_t)nted * 40;
    a_bb = a_ib + (size_t)nib * 48;
    a_tr = a_bb + (size_t)nbb * 24;
    a_frstr = a_tr + (size_t)ntree * 8;
    a_frimg = a_frstr + (size_t)nstr * 8;
    a_str = a_frimg + (size_t)nimg * 8;
    c->on = a_str;
    if (!i_room(c, 0))
    {
        free(c->smap);
        return 0;
    }
    /* TEDINFOs: their strings (the text with room for its field), their words */
    for (i = 0; i < nted; i++)
    {
        const uint8_t *p = f + o_ted + i * 28;
        size_t at = a_ted + (size_t)i * 40;
        unsigned txtlen = i_w16(p + 24), k;
        size_t t = i_string(c, i_w32(p), txtlen > 0 ? 3 * (size_t)txtlen + 1 : 0);
        size_t m = i_string(c, i_w32(p + 4), 0), v = i_string(c, i_w32(p + 8), 0);
        i_put64(c, at, t);
        i_put64(c, at + 8, m);
        i_put64(c, at + 16, v);
        for (k = 0; k < 8; k++)
            i_put16(c, at + 24 + 2 * k, i_w16(p + 12 + 2 * k));
    }
    /* ICONBLKs: their mask, data and text */
    for (i = 0; i < nib; i++)
    {
        const uint8_t *p = f + o_ib + i * 34;
        size_t at = a_ib + (size_t)i * 48, bytes;
        unsigned k, w = i_w16(p + 22), h = i_w16(p + 24);
        bytes = (size_t)((w + 15) / 16 * 2) * h;
        i_put64(c, at, i_image(c, i_w32(p), bytes));
        i_put64(c, at + 8, i_image(c, i_w32(p + 4), bytes));
        i_put64(c, at + 16, i_string(c, i_w32(p + 8), 0));
        for (k = 0; k < 11; k++)
            i_put16(c, at + 24 + 2 * k, i_w16(p + 12 + 2 * k));
    }
    /* BITBLKs */
    for (i = 0; i < nbb; i++)
    {
        const uint8_t *p = f + o_bb + i * 14;
        size_t at = a_bb + (size_t)i * 24;
        unsigned k, wb = i_w16(p + 4), hl = i_w16(p + 6);
        i_put64(c, at, i_image(c, i_w32(p), (size_t)wb * hl));
        for (k = 0; k < 5; k++)
            i_put16(c, at + 8 + 2 * k, i_w16(p + 4 + 2 * k));
    }
    /* the objects: ob_spec an offset into the image where it is one */
    for (i = 0; i < nobs; i++)
    {
        const uint8_t *p = f + o_obj + i * 24;
        size_t at = a_obj + (size_t)i * 32;
        unsigned k, type = i_w16(p + 6) & 0xFF;
        unsigned long spec = i_w32(p + 12);
        uint64_t ns = spec;
        for (k = 0; k < 6; k++)
            i_put16(c, at + 2 * k, i_w16(p + 2 * k));
        if (type == G_TEXT || type == G_BOXTEXT || type == G_FTEXT || type == G_FBOXTEXT)
            ns = spec >= o_ted && spec < o_ted + nted * 28u ? a_ted + (spec - o_ted) / 28 * 40 : 0;
        else if (type == G_ICON || type == G_CICON)
            ns = spec >= o_ib && spec < o_ib + nib * 34u ? a_ib + (spec - o_ib) / 34 * 48 : 0;
        else if (type == G_IMAGE)
            ns = spec >= o_bb && spec < o_bb + nbb * 14u ? a_bb + (spec - o_bb) / 14 * 24 : 0;
        else if (type == G_STRING || type == G_TITLE || type == G_BUTTON)
            ns = i_string(c, spec, 0);
        i_put64(c, at + 16, ns);
        for (k = 0; k < 4; k++)
            i_put16(c, at + 24 + 2 * k, i_w16(p + 16 + 2 * k));
    }
    /* the tables */
    for (i = 0; i < ntree; i++)
    {
        unsigned long off = i_w32(f + o_tr + 4 * i);
        i_put64(c, a_tr + (size_t)i * 8, off >= o_obj && off < o_obj + nobs * 24u ? a_obj + (off - o_obj) / 24 * 32 : 0);
    }
    for (i = 0; i < nstr; i++)
        i_put64(c, a_frstr + (size_t)i * 8, i_string(c, i_w32(f + o_frstr + 4 * i), 0));
    for (i = 0; i < nimg; i++)
    {
        unsigned long off = i_w32(f + o_frimg + 4 * i);
        i_put64(c, a_frimg + (size_t)i * 8, off >= o_bb && off < o_bb + nbb * 14u ? a_bb + (off - o_bb) / 14 * 24 : 0);
    }
    free(c->smap);
    c->on = (c->on + 7) & ~(size_t)7;
    if (c->on > 0xFFFF || !i_room(c, 0))
    {
        free(c->o);
        return 0;
    }
    /* the header: the file's, its offsets the image's */
    i_put16(c, 0, i_w16(f));
    i_put16(c, 2, (unsigned)a_obj);
    i_put16(c, 4, (unsigned)a_ted);
    i_put16(c, 6, (unsigned)a_ib);
    i_put16(c, 8, (unsigned)a_bb);
    i_put16(c, 10, (unsigned)a_frstr);
    i_put16(c, 12, (unsigned)a_str);
    i_put16(c, 14, (unsigned)a_str);
    i_put16(c, 16, (unsigned)a_frimg);
    i_put16(c, 18, (unsigned)a_tr);
    for (i = 20; i < 34; i += 2)
        i_put16(c, i, i_w16(f + i));
    i_put16(c, 34, (unsigned)c->on);
    *out = c->o;
    *outn = c->on;
    return 1;
}
