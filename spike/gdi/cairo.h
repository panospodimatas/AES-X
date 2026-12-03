/* AESVCL: the part of cairo's API that GemX's libvdi uses, drawn with Windows's GDI (A1b).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * libvdi keeps its VDI (attributes, patterns, writing modes, the opcodes) and draws through these calls;
 * cairo_gdi.c makes them GDI's: paths into polygons and regions, fills with brushes and raster operations,
 * strokes with pens, surfaces as DIB sections.  No antialiasing: GEM's lines and fills are pixels.
 * This header must not include windows.h (vdi.h and windows.h both define MEDIA_TYPE). */
#ifndef AESVCL_CAIRO_GDI_H
#define AESVCL_CAIRO_GDI_H

typedef struct _cairo cairo_t;
typedef struct _cairo_surface cairo_surface_t;
typedef struct _cairo_pattern cairo_pattern_t;

typedef enum { CAIRO_STATUS_SUCCESS = 0, CAIRO_STATUS_NO_MEMORY = 1 } cairo_status_t;
typedef enum { CAIRO_FORMAT_INVALID = -1, CAIRO_FORMAT_ARGB32 = 0, CAIRO_FORMAT_RGB24 = 1 } cairo_format_t;
typedef enum { CAIRO_OPERATOR_CLEAR, CAIRO_OPERATOR_SOURCE, CAIRO_OPERATOR_OVER, CAIRO_OPERATOR_DIFFERENCE = 23 }
    cairo_operator_t;
typedef enum { CAIRO_ANTIALIAS_DEFAULT, CAIRO_ANTIALIAS_NONE, CAIRO_ANTIALIAS_GRAY } cairo_antialias_t;
typedef enum { CAIRO_FILL_RULE_WINDING, CAIRO_FILL_RULE_EVEN_ODD } cairo_fill_rule_t;
typedef enum { CAIRO_LINE_CAP_BUTT, CAIRO_LINE_CAP_ROUND, CAIRO_LINE_CAP_SQUARE } cairo_line_cap_t;
typedef enum { CAIRO_LINE_JOIN_MITER, CAIRO_LINE_JOIN_ROUND, CAIRO_LINE_JOIN_BEVEL } cairo_line_join_t;
typedef enum { CAIRO_EXTEND_NONE, CAIRO_EXTEND_REPEAT } cairo_extend_t;
typedef enum { CAIRO_FILTER_FAST, CAIRO_FILTER_GOOD, CAIRO_FILTER_BEST, CAIRO_FILTER_NEAREST } cairo_filter_t;

/* surfaces: DIB sections (32 bits a pixel, top down) */
cairo_surface_t *cairo_image_surface_create(cairo_format_t format, int width, int height);
cairo_surface_t *cairo_image_surface_create_for_data(unsigned char *data, cairo_format_t format, int width,
                                                     int height, int stride);
unsigned char *cairo_image_surface_get_data(cairo_surface_t *s);
int cairo_image_surface_get_stride(cairo_surface_t *s);
cairo_status_t cairo_surface_status(cairo_surface_t *s);
void cairo_surface_flush(cairo_surface_t *s);
void cairo_surface_mark_dirty(cairo_surface_t *s);
void cairo_surface_finish(cairo_surface_t *s);
void cairo_surface_destroy(cairo_surface_t *s);

/* patterns */
cairo_pattern_t *cairo_pattern_create_for_surface(cairo_surface_t *s);
void cairo_pattern_set_extend(cairo_pattern_t *p, cairo_extend_t e);
void cairo_pattern_set_filter(cairo_pattern_t *p, cairo_filter_t f);
void cairo_pattern_destroy(cairo_pattern_t *p);

/* the context */
cairo_t *cairo_create(cairo_surface_t *target);
void cairo_destroy(cairo_t *cr);
void cairo_save(cairo_t *cr);
void cairo_restore(cairo_t *cr);
void cairo_set_antialias(cairo_t *cr, cairo_antialias_t a);
void cairo_set_operator(cairo_t *cr, cairo_operator_t op);
void cairo_set_source(cairo_t *cr, cairo_pattern_t *p);
void cairo_set_source_rgb(cairo_t *cr, double r, double g, double b);
void cairo_set_source_rgba(cairo_t *cr, double r, double g, double b, double a);
void cairo_set_fill_rule(cairo_t *cr, cairo_fill_rule_t rule);
void cairo_set_line_width(cairo_t *cr, double w);
void cairo_set_line_cap(cairo_t *cr, cairo_line_cap_t cap);
void cairo_set_line_join(cairo_t *cr, cairo_line_join_t join);
void cairo_set_dash(cairo_t *cr, const double *dashes, int n, double offset);
void cairo_translate(cairo_t *cr, double tx, double ty);
void cairo_scale(cairo_t *cr, double sx, double sy);
void cairo_rotate(cairo_t *cr, double angle);

/* the path */
void cairo_new_path(cairo_t *cr);
void cairo_move_to(cairo_t *cr, double x, double y);
void cairo_line_to(cairo_t *cr, double x, double y);
void cairo_curve_to(cairo_t *cr, double x1, double y1, double x2, double y2, double x3, double y3);
void cairo_arc(cairo_t *cr, double xc, double yc, double r, double a1, double a2);
void cairo_arc_negative(cairo_t *cr, double xc, double yc, double r, double a1, double a2);
void cairo_rectangle(cairo_t *cr, double x, double y, double w, double h);
void cairo_close_path(cairo_t *cr);

/* drawing */
void cairo_fill(cairo_t *cr);
void cairo_fill_preserve(cairo_t *cr);
void cairo_stroke(cairo_t *cr);
void cairo_paint(cairo_t *cr);
void cairo_clip(cairo_t *cr);
void cairo_reset_clip(cairo_t *cr);

/* AESVCL's own, for the native text (gdi_text.c) and the shell (aes_win.c) */
void cairo_gdi_register(void *bits, void *hdc, int width, int height);    /* a DIB section of the shell's */
void *cairo_gdi_dc(cairo_t *cr);                     /* the target's HDC, cr's clip selected into it */
void cairo_gdi_user_to_device(cairo_t *cr, double *x, double *y);
void cairo_gdi_done(cairo_t *cr);                    /* after drawing on cairo_gdi_dc's HDC */
unsigned cairo_gdi_source_rgb(cairo_t *cr, int *mode); /* 0x00RRGGBB; mode 0 copy, 1 invert, -1 nothing */

#endif
