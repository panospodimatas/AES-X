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
    return d->n++;
}

/* a picture file read as 0xAARRGGBB pixels (malloc'd), NULL when it cannot be */
uint32_t *ax_load_argb(const char *path, int *w, int *h)
{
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
    d->n--;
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
        d->w = w, d->h = h;
}

void ax_images_size(const AxControl *c, int *w, int *h)
{
    struct imgdata *d = idt(c);
    *w = d ? d->w : 0, *h = d ? d->h : 0;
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
        ax_invalidate(c);
    }
}

int ax_image_index(const AxControl *c) { return c ? c->image_index : -1; }

void ax_set_image_index(AxControl *c, int i)
{
    if (c) {
        ax_action_own(c, AXO_IMAGE);
        c->image_index = i;
        ax_changed(c);
    }
}

int ax_images_file(const AxControl *c, int i, const char **path)
{
    struct imgdata *d = idt(c);
    *path = d && i >= 0 && i < d->n && d->file[i] ? d->file[i] : "";
    return d && i >= 0 && i < d->n;
}