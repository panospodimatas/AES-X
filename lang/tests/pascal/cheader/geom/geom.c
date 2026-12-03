/* geom.c - the library of geom.h */

#include "geom.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct geom_ctx
{
    char name[32];
    point_t points[16];
    int count;
};

int geom_add(int a, int b)
{
    return a + b;
}

double geom_dist(const point_t *a, const point_t *b)
{
    return sqrt((a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y));
}

void geom_scale(point_t *p, double factor)
{
    p->x *= factor;
    p->y *= factor;
}

const char *geom_name(void)
{
    return GEOM_NAME;
}

int64_t geom_sum(const int32_t *values, size_t count)
{
    int64_t s = 0;
    size_t i;
    for (i = 0; i < count; ++i)
        s += values[i];
    return s;
}

int geom_apply(int (*fn)(int), int x)
{
    return fn(fn(x));
}

int geom_type(int type)
{
    return type * 10;
}

double geom_value(value v, int asint)
{
    return asint ? (double)v.i : v.d;
}

size_t geom_sizeof(int what)
{
    switch (what)
    {
    case 0:
        return sizeof(segment);
    case 1:
        return sizeof(value);
    case 2:
        return sizeof(struct flags);
    default:
        return sizeof(shape);
    }
}

geom_ctx *geom_open(const char *name)
{
    geom_ctx *c = calloc(1, sizeof(geom_ctx));
    snprintf(c->name, sizeof(c->name), "%s", name);
    return c;
}

int geom_add_point(geom_ctx *ctx, point_t p)
{
    if (ctx->count >= 16)
        return -1;
    ctx->points[ctx->count] = p;
    return ctx->count++;
}

int geom_each(geom_ctx *ctx, visit_fn visit, void *user)
{
    int i, n = 0;
    for (i = 0; i < ctx->count; ++i)
        n += visit(&ctx->points[i], user);
    return n;
}

void geom_close(geom_ctx *ctx)
{
    free(ctx);
}

int geom_printf(const char *fmt, ...)
{
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = vprintf(fmt, ap);
    va_end(ap);
    return n;
}
