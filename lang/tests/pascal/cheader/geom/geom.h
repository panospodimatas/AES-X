/* geom.h - a small C library for chimport's test: what C headers declare */

#ifndef GEOM_H
#define GEOM_H

#include <stddef.h>
#include <stdint.h>

#define GEOM_VERSION 3
#define GEOM_MAGIC 0x47454F4D
#define GEOM_FLAG_A (1 << 0)
#define GEOM_FLAG_B (1 << 4)
#define GEOM_FLAGS (GEOM_FLAG_A | GEOM_FLAG_B)
#define GEOM_PI 3.14159
#define GEOM_NAME "geom \"lib\""
#define GEOM_SQUARE(x) ((x) * (x))
#define GEOM_NULL ((void *)0)

typedef enum
{
    SHAPE_POINT,
    SHAPE_LINE = 4,
    SHAPE_POLY
} shape_kind;

enum color
{
    RED = 1,
    GREEN = 2,
    BLUE = 4
};

typedef struct point
{
    double x;
    double y;
} point_t;

typedef struct
{
    point_t a, b;
    enum color color;
    char label[16];
} segment;

typedef union
{
    int32_t i;
    double d;
    uint8_t bytes[8];
} value;

struct flags
{
    unsigned visible : 1;
    unsigned locked : 1;
    unsigned layer : 6;
    int32_t count;
};

/* a handle the library keeps to itself */
typedef struct geom_ctx geom_ctx;

typedef int (*visit_fn)(const point_t *p, void *user);

typedef struct
{
    const char *name;
    int (*measure)(const segment *s);
    uint16_t sides;
} shape;

int geom_add(int a, int b);
double geom_dist(const point_t *a, const point_t *b);
void geom_scale(point_t *p, double factor);
const char *geom_name(void);
int64_t geom_sum(const int32_t *values, size_t count);
int geom_apply(int (*fn)(int), int x);
int geom_type(int type);
double geom_value(value v, int asint);
/* C's sizes of segment, value, struct flags and shape (0 to 3), for the Pascal records' to match */
size_t geom_sizeof(int what);

geom_ctx *geom_open(const char *name);
int geom_add_point(geom_ctx *ctx, point_t p);
int geom_each(geom_ctx *ctx, visit_fn visit, void *user);
void geom_close(geom_ctx *ctx);

int geom_printf(const char *fmt, ...);

static inline int geom_twice(int x)
{
    return 2 * x;
}

#endif
