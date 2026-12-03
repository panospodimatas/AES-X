/*
 * AES Everywhere
 * Forms: controls placed by position as a .nform's layouts (the importers')
 *
 * VB6 and Delphi place controls by position and size; NAppGUI in grids. The
 * controls of a container are cut into bands across where no control
 * crosses from one to the next; consecutive bands of as many single controls,
 * their columns lined up within a quarter inch, make a grid (labels beside
 * edits), the others are rows of their own: a band of several controls is
 * cut into columns the same way, and a column of several placed again inside
 * its cell. The gaps between become margins. A row that starts past a third
 * of its container and ends nearer its right edge goes right, as OK and
 * Cancel do.
 *
 *   NFPlace pl = {ctx, 15, add, cell};       twips: 15 to a pixel at 96 dpi
 *   nfplace_layout(&pl, rects, n, depth, width, NULL);
 *
 * writes "layout <cols> <rows> { ... }" and the rest of its line through add,
 * and for each control its cell's start ("cell <col> <row> [halign h] ") and
 * then cell(ctx, i, depth): the control (its line, with "\n"), or a layout
 * (nfplace_layout again, one level deeper). Plain C, as the importers.
 */

#ifndef NFPLACE_H
#define NFPLACE_H

typedef struct _nfrect_t NFRect;
struct _nfrect_t
{
    int left, top, width, height;
};

typedef struct _nfplace_t NFPlace;
struct _nfplace_t
{
    void *ctx;
    int unit;                                       /* the rectangles' units to a pixel: 15 twips, 1 pixel */
    void (*add)(void *ctx, const char *text);       /* the .nform's text, piece by piece */
    void (*cell)(void *ctx, int item, int depth);   /* item's control after its cell's start */
};

/* The controls rects[0..n) of a container width wide; group: a titled one's title (a VB6 Frame, a GroupBox) or NULL */
void nfplace_layout(const NFPlace *pl, const NFRect *rects, int n, int depth, int width, const char *group);

/* A length in pixels (none for none or less) */
int nfplace_px(const NFPlace *pl, int length);

/* Four spaces a level */
void nfplace_indent(const NFPlace *pl, int depth);

/* s as a .nform string: "..." with \" \\ \n \r \t */
void nfplace_quoted(const NFPlace *pl, const char *s);

#endif
