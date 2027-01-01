/* AESXCL (A3d): TImageList -- pictures of one size, by index, read from files (stb_image: PNG, BMP, JPEG, GIF...)
 * or given as pixels, drawn with their transparency in the system's way (ax_look_image).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#include "stb_image.h"

struct imgdata {
    int w, h, n, cap;
    unsigned serial;                        /* another when its pictures are */
    uint32_t **px;                          /* each picture, w by h, 0xAARRGGBB */
    char **file;                            /* the file each came from; NULL made in code */
};

static struct imgdata *idt(const AxControl *c)
{
    return c && c->kind == AX_IMAGELIST ? c->ud : NULL;
}

void ax_images_init(AxControl *c)
{
    struct imgdata *d = calloc(1, sizeof(*d));
    d->w = d->h = 16;
    c->ud = d;
}

void ax_images_fini(AxControl *c)
{
    struct imgdata *d = c->ud;
    if (!d)
        return;
    for (int i = 0; i < d->n; i++)
        free(d->px[i]), free(d->file[i]);
    free(d->px), free(d->file);
    free(d);
    c->ud = NULL;
}

/* a picture scaled to the list's size: each pixel the average of the source's under it (smaller), or the
 * nearest (larger) */
uint32_t *ax_scale_argb(const uint32_t *src, int sw, int sh, int w, int h)
{
    uint32_t *out = malloc((size_t)w * h * sizeof(uint32_t));
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int x0 = x * sw / w, x1 = (x + 1) * sw / w, y0 = y * sh / h, y1 = (y + 1) * sh / h;
            if (x1 <= x0)
                x1 = x0 + 1;
            if (y1 <= y0)
                y1 = y0 + 1;
            unsigned long a = 0, r = 0, g = 0, b = 0, n = 0;
            for (int yy = y0; yy < y1 && yy < sh; yy++)
                for (int xx = x0; xx < x1 && xx < sw; xx++) {
                    uint32_t p = src[yy * sw + xx], pa = p >> 24;
                    a += pa, r += ((p >> 16) & 255) * pa, g += ((p >> 8) & 255) * pa, b += (p & 255) * pa, n++;
                }
            out[y * w + x] = a ? (uint32_t)(a / n) << 24 | (uint32_t)(r / a) << 16 | (uint32_t)(g / a) << 8 | (uint32_t)(b / a) : 0;
        }
    return out;
}

int ax_images_add_rgba(AxControl *c, const uint32_t *px, int w, int h)
{
    struct imgdata *d = idt(c);
    if (!d || !px || w <= 0 || h <= 0)
        return -1;
    if (d->n == d->cap) {
        d->cap = d->cap ? d->cap * 2 : 16;
        d->px = realloc(d->px, (size_t)d->cap * sizeof(*d->px));
        d->file = realloc(d->file, (size_t)d->cap * sizeof(*d->file));
    }
    d->px[d->n] = ax_scale_argb(px, w, h, d->w, d->h);
    d->file[d->n] = NULL;
    d->serial++;
    return d->n++;
}

/* (A13) an icon file (.ico): its largest picture of the most colours, as a PNG in it or a bitmap with a mask */
static unsigned le(const unsigned char *b, int n)
{
    unsigned v = 0;
    while (n--)
        v = v << 8 | b[n];
    return v;
}

/* ... and a pointer's (.cur): the one of 32 pixels, else its largest; what it would invert is black */
static uint32_t *icon_argb(const unsigned char *b, unsigned size, int *w, int *h, int *hotx, int *hoty)
{
    if (size < 22 || le(b, 2) != 0 || (le(b + 2, 2) != 1 && le(b + 2, 2) != 2) || !le(b + 4, 2))
        return NULL;
    int pointer = le(b + 2, 2) == 2;
    const unsigned char *best = NULL;
    unsigned n = le(b + 4, 2), top = 0;
    for (unsigned i = 0; i < n && 6 + 16 * (i + 1) <= size; i++) {
        const unsigned char *e = b + 6 + 16 * i;
        unsigned at = le(e + 12, 4), k = le(e + 8, 4);
        unsigned score = (e[0] ? e[0] : 256) * 256 + (pointer ? 0 : le(e + 6, 2));
        if (pointer && e[0] == 32)
            score = 1u << 20;
        if (at < size && k <= size - at && k >= 40 && score > top)
            top = score, best = e;
    }
    if (!best)
        return NULL;
    if (hotx)
        *hotx = pointer ? (int)le(best + 4, 2) : 0, *hoty = pointer ? (int)le(best + 6, 2) : 0;
    const unsigned char *d = b + le(best + 12, 4);
    unsigned room = le(best + 8, 4);
    if (d[0] == 0x89 && d[1] == 'P')
        return ax_decode_picture(d, (int)room, w, h);
    unsigned head = le(d, 4), iw = le(d + 4, 4), ih = le(d + 8, 4) / 2, bits = le(d + 14, 2), used = le(d + 32, 4);
    if (head < 40 || !iw || !ih || iw > 1024 || ih > 1024 || (bits != 1 && bits != 4 && bits != 8 && bits != 24 && bits != 32) ||
        le(d + 16, 4))
        return NULL;
    unsigned colors = bits > 8 ? 0 : used && used < 1u << bits ? used : 1u << bits;
    unsigned row = (iw * bits + 31) / 32 * 4, mrow = (iw + 31) / 32 * 4, pal = head, px = head + colors * 4;
    if (px + row * ih > room)
        return NULL;
    int masked = px + row * ih + mrow * ih <= room, alpha = 0;
    uint32_t *out = calloc((size_t)iw * ih, sizeof(*out));
    for (unsigned y = 0; y < ih; y++) {
        const unsigned char *s = d + px + row * (ih - 1 - y), *m = d + px + row * ih + mrow * (ih - 1 - y);
        for (unsigned x = 0; x < iw; x++) {
            uint32_t c;
            if (bits == 32)
                c = le(s + 4 * x, 4), alpha |= c >> 24 != 0;
            else if (bits == 24)
                c = le(s + 3 * x, 3);
            else {
                unsigned v = s[x * bits / 8] >> (8 - bits - x * bits % 8) & ((1u << bits) - 1);
                c = v < colors ? le(d + pal + 4 * v, 3) : 0;
            }
            if (bits != 32) {
                int out_of = masked && (m[x / 8] >> (7 - x % 8) & 1);
                c = !out_of ? c | 0xFF000000u : pointer && c ? 0xFF000000u : 0;
            }
            out[y * iw + x] = c;
        }
    }
    for (unsigned y = 0; bits == 32 && !alpha && y < ih; y++)   /* (32 bits without its alpha: the mask's) */
        for (unsigned x = 0; x < iw; x++)
            if (!masked || !(d[px + row * ih + mrow * (ih - 1 - y) + x / 8] >> (7 - x % 8) & 1))
                out[y * iw + x] |= 0xFF000000u;
    *w = (int)iw, *h = (int)ih;
    return out;
}

/* a picture file read as 0xAARRGGBB pixels (malloc'd), NULL when it cannot be */
uint32_t *ax_load_argb(const char *path, int *w, int *h)
{
    size_t k = path ? strlen(path) : 0;
    if (k > 4 && path[k - 4] == '.' && (path[k - 3] | 32) == 'i' && (path[k - 2] | 32) == 'c' && (path[k - 1] | 32) == 'o') {
        FILE *f = stbi__fopen(path, "rb");
        unsigned char *b = NULL;
        size_t have = 0, got;
        while (f && have < (16u << 20) && (b = realloc(b, have + 65536)) != NULL && (got = fread(b + have, 1, 65536, f)) > 0)
            have += got;
        if (f)
            fclose(f);
        uint32_t *px = b ? icon_argb(b, (unsigned)have, w, h, NULL, NULL) : NULL;
        free(b);
        if (px)
            return px;
    }
    int n;
    unsigned char *rgba = path ? stbi_load(path, w, h, &n, 4) : NULL;
    if (!rgba)
        return NULL;
    uint32_t *px = malloc((size_t)*w * *h * sizeof(uint32_t));
    for (int i = 0; i < *w * *h; i++)
        px[i] = (uint32_t)rgba[i * 4 + 3] << 24 | (uint32_t)rgba[i * 4] << 16 | (uint32_t)rgba[i * 4 + 1] << 8 | rgba[i * 4 + 2];
    stbi_image_free(rgba);
    return px;
}

/* a picture file's bytes in memory (a PNG, a BMP...: one a program carries) as 0xAARRGGBB pixels, malloc'd; NULL none */
uint32_t *ax_decode_picture(const void *data, int size, int *w, int *h)
{
    uint32_t *icon = data && size > 22 && !((const char *)data)[0] ? icon_argb(data, (unsigned)size, w, h, NULL, NULL) : NULL;
    if (icon)
        return icon;
    int n;
    unsigned char *rgba = data && size > 0 ? stbi_load_from_memory(data, size, w, h, &n, 4) : NULL;
    if (!rgba)
        return NULL;
    uint32_t *px = malloc((size_t)*w * *h * sizeof(uint32_t));
    for (int i = 0; i < *w * *h; i++)
        px[i] = (uint32_t)rgba[i * 4 + 3] << 24 | (uint32_t)rgba[i * 4] << 16 | (uint32_t)rgba[i * 4 + 1] << 8 | rgba[i * 4 + 2];
    stbi_image_free(rgba);
    return px;
}

/* (A13) where a pointer file's (.cur) points, in its picture that ax_decode_picture gives; 0: it is none */
int ax_decode_hot_spot(const void *data, int size, int *hotx, int *hoty)
{
    int w, h;
    *hotx = *hoty = 0;
    uint32_t *px = data && size > 22 && le((const unsigned char *)data + 2, 2) == 2
        ? icon_argb(data, (unsigned)size, &w, &h, hotx, hoty) : NULL;
    free(px);
    return px != NULL;
}

int ax_images_add_file(AxControl *c, const char *path)
{
    int w, h;
    uint32_t *px = ax_load_argb(path, &w, &h);
    if (!px)
        return -1;
    int k = ax_images_add_rgba(c, px, w, h);
    free(px);
    if (k >= 0)
        ((struct imgdata *)c->ud)->file[k] = ax_strdup(path);
    return k;
}

int ax_images_add_name(AxControl *c, const char *path)
{
    int k = ax_images_add_file(c, path);
    struct imgdata *d = idt(c);
    if (k >= 0 || !d)
        return k;
    int w = d->w > 0 ? d->w : 16, h = d->h > 0 ? d->h : 16;
    uint32_t *px = calloc((size_t)w * h, sizeof(*px));    /* (clear: nothing drawn) */
    k = px ? ax_images_add_rgba(c, px, w, h) : -1;
    free(px);
    if (k >= 0)
        d->file[k] = ax_strdup(path);
    return k;
}

int ax_images_count(const AxControl *c)
{
    struct imgdata *d = idt(c);
    return d ? d->n : 0;
}

void ax_images_delete(AxControl *c, int i)
{
    struct imgdata *d = idt(c);
    if (!d || i < 0 || i >= d->n)
        return;
    free(d->px[i]), free(d->file[i]);
    memmove(&d->px[i], &d->px[i + 1], (size_t)(d->n - i - 1) * sizeof(*d->px));
    memmove(&d->file[i], &d->file[i + 1], (size_t)(d->n - i - 1) * sizeof(*d->file));
    d->serial++;
    d->n--;
}

void ax_images_move(AxControl *c, int from, int to)
{
    struct imgdata *d = idt(c);
    if (!d || from < 0 || from >= d->n || to < 0 || to >= d->n || from == to)
        return;
    uint32_t *px = d->px[from];
    char *file = d->file[from];
    for (int i = from; i != to; i += to > from ? 1 : -1) {
        int k = to > from ? i + 1 : i - 1;
        d->px[i] = d->px[k], d->file[i] = d->file[k];
    }
    d->px[to] = px, d->file[to] = file;
    d->serial++;
}

void ax_images_clear(AxControl *c)
{
    struct imgdata *d = idt(c);
    while (d && d->n)
        ax_images_delete(c, d->n - 1);
}

void ax_set_image_size(AxControl *c, int w, int h)
{
    struct imgdata *d = idt(c);
    if (d && w > 0 && h > 0 && !d->n)       /* (the VCL's: changing it clears the list; here only an empty one) */
        d->w = w, d->h = h, d->serial++;
}

unsigned ax_images_serial(const AxControl *c)
{
    struct imgdata *d = idt(c);
    return d ? d->serial : 0;
}

void ax_images_size(const AxControl *c, int *w, int *h)
{
    struct imgdata *d = idt(c);
    *w = d ? d->w : 0, *h = d ? d->h : 0;
}

const uint32_t *ax_images_pixels(const AxControl *c, int i, int *w, int *h)
{
    struct imgdata *d = idt(c);
    if (!d || i < 0 || i >= d->n)
        return NULL;
    *w = d->w, *h = d->h;
    return d->px[i];
}

void ax_images_draw(AxControl *c, int i, short x, short y, int disabled)
{
    struct imgdata *d = idt(c);
    if (d && i >= 0 && i < d->n)
        ax_look_image(d->px[i], d->w, d->h, x, y, disabled);
}

void ax_set_images(AxControl *c, AxControl *list)
{
    if (c) {
        c->images = list && list->kind == AX_IMAGELIST ? list : NULL;
        if (c->kind == AX_BUTTON)           /* (its object another kind) */
            c->form->f->dirty = 1, ax_changed(c);
        if (c->kind == AX_MAINMENU || c->kind == AX_POPUPMENU)
            ax_menu_changed(c);
        ax_invalidate(c);
    }
}

int ax_image_index(const AxControl *c) { return c ? c->image_index : -1; }

void ax_set_image_index(AxControl *c, int i)
{
    if (c) {
        ax_action_own(c, AXO_IMAGE);
        c->image_index = i;
        if (c->kind == AX_MENUITEM)
            ax_menu_changed(c);
        ax_changed(c);
    }
}

int ax_images_file(const AxControl *c, int i, const char **path)
{
    struct imgdata *d = idt(c);
    *path = d && i >= 0 && i < d->n && d->file[i] ? d->file[i] : "";
    return d && i >= 0 && i < d->n;
}