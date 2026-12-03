/*
 * AES Everywhere
 * Forms: controls placed by position as a .nform's layouts (the importers')
 *
 * A recursive cut. The controls are first cut into bands across, where no
 * control crosses from one to the next; consecutive bands of as many single
 * controls, their columns lined up, make one grid (labels beside edits), the
 * others are rows of their own. A band of several controls is cut into
 * columns where no control crosses, and a column of several controls is
 * placed the same way inside its cell. Controls that overlap both ways are
 * stacked top to bottom.
 */

#include "nfplace.h"
#include <stdio.h>
#include <stdlib.h>

/* What two controls may overlap and still be apart, and how far columns may be from lined up: in pixels */
#define i_SLACK 3
#define i_ALIGN 24

/*---------------------------------------------------------------------------*/

int nfplace_px(const NFPlace *pl, int length)
{
    return length > 0 ? (length + pl->unit / 2) / pl->unit : 0;
}

/*---------------------------------------------------------------------------*/

void nfplace_indent(const NFPlace *pl, int depth)
{
    int i;
    for (i = 0; i < depth; ++i)
        pl->add(pl->ctx, "    ");
}

/*---------------------------------------------------------------------------*/

void nfplace_quoted(const NFPlace *pl, const char *s)
{
    char one[2] = {0, 0};
    pl->add(pl->ctx, "\"");
    for (; *s != '\0'; ++s)
    {
        if (*s == '"')
            pl->add(pl->ctx, "\\\"");
        else if (*s == '\\')
            pl->add(pl->ctx, "\\\\");
        else if (*s == '\n')
            pl->add(pl->ctx, "\\n");
        else if (*s == '\r')
            pl->add(pl->ctx, "\\r");
        else if (*s == '\t')
            pl->add(pl->ctx, "\\t");
        else
        {
            one[0] = *s;
            pl->add(pl->ctx, one);
        }
    }
    pl->add(pl->ctx, "\"");
}

/*---------------------------------------------------------------------------*/

static void i_addf(const NFPlace *pl, const char *fmt, int a, int b)
{
    char text[64];
    snprintf(text, sizeof(text), fmt, a, b);
    pl->add(pl->ctx, text);
}

/*---------------------------------------------------------------------------*/

static int i_clamp(int px)
{
    return px < 0 ? 0 : (px > 40 ? 40 : px);
}

/*---------------------------------------------------------------------------*/

/* qsort's: by top (then left), by left (then top) */
static const NFRect *i_rects;

static int i_by_top(const void *a, const void *b)
{
    const NFRect *x = &i_rects[*(const int *)a], *y = &i_rects[*(const int *)b];
    return x->top != y->top ? x->top - y->top : x->left - y->left;
}

static int i_by_left(const void *a, const void *b)
{
    const NFRect *x = &i_rects[*(const int *)a], *y = &i_rects[*(const int *)b];
    return x->left != y->left ? x->left - y->left : x->top - y->top;
}

/*---------------------------------------------------------------------------*/

/* A set of controls: their indices, and where they start and end */
typedef struct _iset_t ISet;
struct _iset_t
{
    int *p;
    int n;
};

static int i_top(const NFRect *r, const ISet *s)
{
    int i, v = 1 << 30;
    for (i = 0; i < s->n; ++i)
        v = r[s->p[i]].top < v ? r[s->p[i]].top : v;
    return v;
}

static int i_bottom(const NFRect *r, const ISet *s)
{
    int i, v = -(1 << 30);
    for (i = 0; i < s->n; ++i)
        v = r[s->p[i]].top + r[s->p[i]].height > v ? r[s->p[i]].top + r[s->p[i]].height : v;
    return v;
}

static int i_left(const NFRect *r, const ISet *s)
{
    int i, v = 1 << 30;
    for (i = 0; i < s->n; ++i)
        v = r[s->p[i]].left < v ? r[s->p[i]].left : v;
    return v;
}

static int i_right(const NFRect *r, const ISet *s)
{
    int i, v = -(1 << 30);
    for (i = 0; i < s->n; ++i)
        v = r[s->p[i]].left + r[s->p[i]].width > v ? r[s->p[i]].left + r[s->p[i]].width : v;
    return v;
}

/*---------------------------------------------------------------------------*/

/*
 * The set cut where no control crosses: across into bands (down), or into
 * columns (!down). parts[] gets the pieces (pointers into the set's own
 * indices, which this sorts); their count.
 */
static int i_cut(const NFPlace *pl, const NFRect *r, ISet *s, int down, ISet *parts)
{
    int i, n = 0, end = 0, slack = i_SLACK * pl->unit;
    i_rects = r;
    qsort(s->p, (size_t)s->n, sizeof(int), down ? i_by_top : i_by_left);
    for (i = 0; i < s->n; ++i)
    {
        const NFRect *c = &r[s->p[i]];
        int start = down ? c->top : c->left, stop = down ? c->top + c->height : c->left + c->width;
        if (n == 0 || start + slack >= end)
        {
            parts[n].p = s->p + i;
            parts[n].n = 0;
            n++;
            end = stop;
        }
        parts[n - 1].n++;
        if (stop > end)
            end = stop;
    }
    /* each band left to right */
    for (i = 0; down && i < n; ++i)
    {
        i_rects = r;
        qsort(parts[i].p, (size_t)parts[i].n, sizeof(int), i_by_left);
    }
    return n;
}

/*---------------------------------------------------------------------------*/

/* Whether a band is k single controls side by side (the k of it), else 0 */
static int i_singles(const NFPlace *pl, const NFRect *r, const ISet *band)
{
    int i, slack = i_SLACK * pl->unit;
    if (band->n < 2)
        return 0;
    for (i = 0; i + 1 < band->n; ++i)
    {
        const NFRect *a = &r[band->p[i]], *b = &r[band->p[i + 1]];
        if (b->left + slack < a->left + a->width)
            return 0;
    }
    return band->n;
}

/*---------------------------------------------------------------------------*/

/* Whether band b lines up with band a: as many single controls, their lefts close */
static int i_lined(const NFPlace *pl, const NFRect *r, const ISet *a, const ISet *b)
{
    int i, k = i_singles(pl, r, a);
    if (k == 0 || i_singles(pl, r, b) != k)
        return 0;
    for (i = 0; i < k; ++i)
    {
        if (abs(r[a->p[i]].left - r[b->p[i]].left) > i_ALIGN * pl->unit)
            return 0;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/

/* A row that starts past a third of [x0, x1) and ends nearer its right edge than its left goes right, as OK and Cancel do */
static const char *i_halign(const NFRect *r, const ISet *s, int x0, int x1)
{
    int left = i_left(r, s) - x0, right = x1 - i_right(r, s), width = x1 - x0;
    return width > 0 && left > width / 3 && right < left ? "right" : "left";
}

/*---------------------------------------------------------------------------*/

static void i_cell_start(const NFPlace *pl, int col, int row, int depth, const char *halign)
{
    nfplace_indent(pl, depth);
    i_addf(pl, "cell %d %d ", col, row);
    if (halign != NULL)
    {
        pl->add(pl->ctx, "halign ");
        pl->add(pl->ctx, halign);
        pl->add(pl->ctx, " ");
    }
}

/*---------------------------------------------------------------------------*/

static void i_place(const NFPlace *pl, const NFRect *r, ISet *s, int depth, int x0, int x1, const char *group, int outer);

/* A column's controls in its cell: one control, or their layout */
static void i_part(const NFPlace *pl, const NFRect *r, ISet *s, int depth)
{
    if (s->n == 1)
        pl->cell(pl->ctx, s->p[0], depth);
    else
        i_place(pl, r, s, depth, i_left(r, s), i_right(r, s), NULL, 0);
}

/*---------------------------------------------------------------------------*/

/* The gaps between columns: "col <i> margin <px>" (the smallest over the bands) */
static void i_col_gaps(const NFPlace *pl, const NFRect *r, ISet *bands, int nb, int k, int depth)
{
    int i, b;
    for (i = 0; i + 1 < k; ++i)
    {
        int gap = 1 << 30;
        for (b = 0; b < nb; ++b)
        {
            const NFRect *a = &r[bands[b].p[i]], *c = &r[bands[b].p[i + 1]];
            if (c->left - (a->left + a->width) < gap)
                gap = c->left - (a->left + a->width);
        }
        if (i_clamp(nfplace_px(pl, gap)) > 0)
        {
            nfplace_indent(pl, depth);
            i_addf(pl, "col %d margin %d\n", i, i_clamp(nfplace_px(pl, gap)));
        }
    }
}

/*---------------------------------------------------------------------------*/

/* A band of several controls, after its cell's start: its columns side by side */
static void i_band(const NFPlace *pl, const NFRect *r, ISet *band, int depth)
{
    ISet *cols = malloc(sizeof(ISet) * (size_t)band->n);
    int nc = i_cut(pl, r, band, 0, cols), c;
    if (nc == 1)
    {
        /* they overlap both ways: one under another */
        int i;
        i_rects = r;
        qsort(band->p, (size_t)band->n, sizeof(int), i_by_top);
        i_addf(pl, "layout 1 %d {\n", band->n, 0);
        for (i = 0; i < band->n; ++i)
        {
            i_cell_start(pl, 0, i, depth + 1, NULL);
            pl->cell(pl->ctx, band->p[i], depth + 1);
        }
    }
    else
    {
        i_addf(pl, "layout %d 1 {\n", nc, 0);
        for (c = 0; c + 1 < nc; ++c)
        {
            int gap = i_clamp(nfplace_px(pl, i_left(r, &cols[c + 1]) - i_right(r, &cols[c])));
            if (gap > 0)
            {
                nfplace_indent(pl, depth + 1);
                i_addf(pl, "col %d margin %d\n", c, gap);
            }
        }
        for (c = 0; c < nc; ++c)
        {
            /* a column of several controls: on top in its cell */
            i_cell_start(pl, c, 0, depth + 1, NULL);
            i_part(pl, r, &cols[c], depth + 1);
        }
    }
    nfplace_indent(pl, depth);
    pl->add(pl->ctx, "}\n");
    free(cols);
}

/*---------------------------------------------------------------------------*/

/*
 * "layout <cols> <rows> { ... }" of the set, [x0, x1) wide; outer: a
 * container's own (its margins, or a group's title and margins)
 */
static void i_place(const NFPlace *pl, const NFRect *r, ISet *s, int depth, int x0, int x1, const char *group, int outer)
{
    ISet *bands = malloc(sizeof(ISet) * (size_t)(s->n > 0 ? s->n : 1));
    int *segs = malloc(sizeof(int) * (size_t)(s->n + 1)); /* segment starts, by band */
    int nb = s->n > 0 ? i_cut(pl, r, s, 1, bands) : 0, ns = 0, b, g, grid;

    /* Segments: runs of lined-up bands (a grid), or a band of its own */
    for (b = 0; b < nb; ++b)
    {
        if (b == 0 || !i_lined(pl, r, &bands[segs[ns - 1]], &bands[b]))
            segs[ns++] = b;
    }
    segs[ns] = nb;
    /* all one grid of k columns (on the left: one on the right is a row that goes right) */
    grid = ns == 1 && i_singles(pl, r, &bands[0]) > 0 ? i_singles(pl, r, &bands[0]) : 0;
    if (grid > 0 && outer && i_halign(r, s, x0, x1)[0] == 'r')
        grid = 0;

    i_addf(pl, "layout %d %d {\n", grid > 0 ? grid : 1, grid > 0 ? nb : (ns > 0 ? ns : 1));
    if (group != NULL)
    {
        nfplace_indent(pl, depth + 1);
        pl->add(pl->ctx, "margin 18 8 8 8\n");
        nfplace_indent(pl, depth + 1);
        pl->add(pl->ctx, "group ");
        nfplace_quoted(pl, group);
        pl->add(pl->ctx, "\n");
    }
    else if (outer && s->n > 0)
    {
        /* above and below: the first control's top; the sides: the nearer of the left and right */
        int top = i_clamp(nfplace_px(pl, i_top(r, s) - 0)), side = i_left(r, s) - x0;
        if (x1 > x0 && x1 - i_right(r, s) >= 0 && x1 - i_right(r, s) < side)
            side = x1 - i_right(r, s);
        side = i_clamp(nfplace_px(pl, side));
        if (top > 0 || side > 0)
        {
            nfplace_indent(pl, depth + 1);
            i_addf(pl, "margin %d %d\n", top, side);
        }
    }

    if (grid > 0)
    {
        /* one grid: its columns' and rows' gaps, then its cells */
        i_col_gaps(pl, r, bands, nb, grid, depth + 1);
        for (b = 0; b + 1 < nb; ++b)
        {
            int gap = i_clamp(nfplace_px(pl, i_top(r, &bands[b + 1]) - i_bottom(r, &bands[b])));
            if (gap > 0)
            {
                nfplace_indent(pl, depth + 1);
                i_addf(pl, "row %d margin %d\n", b, gap);
            }
        }
        for (b = 0; b < nb; ++b)
        {
            int c;
            for (c = 0; c < grid; ++c)
            {
                i_cell_start(pl, c, b, depth + 1, NULL);
                pl->cell(pl->ctx, bands[b].p[c], depth + 1);
            }
        }
    }
    else
    {
        /* rows: the gaps between segments, then each segment */
        for (g = 0; g + 1 < ns; ++g)
        {
            int gap = i_clamp(nfplace_px(pl, i_top(r, &bands[segs[g + 1]]) - i_bottom(r, &bands[segs[g + 1] - 1])));
            if (gap > 0)
            {
                nfplace_indent(pl, depth + 1);
                i_addf(pl, "row %d margin %d\n", g, gap);
            }
        }
        if (ns == 0)
        {
            nfplace_indent(pl, depth + 1);
            pl->add(pl->ctx, "cell 0 0 label\n");
        }
        for (g = 0; g < ns; ++g)
        {
            int first = segs[g], count = segs[g + 1] - segs[g];
            ISet all;
            all.p = bands[first].p;
            all.n = 0;
            for (b = first; b < first + count; ++b)
                all.n += bands[b].n;
            i_cell_start(pl, 0, g, depth + 1, i_halign(r, &all, x0, x1));
            if (count > 1)
            {
                /* lined-up bands: a grid of their own */
                int k = i_singles(pl, r, &bands[first]), c;
                i_addf(pl, "layout %d %d {\n", k, count);
                i_col_gaps(pl, r, bands + first, count, k, depth + 2);
                for (b = first; b + 1 < first + count; ++b)
                {
                    int gap = i_clamp(nfplace_px(pl, i_top(r, &bands[b + 1]) - i_bottom(r, &bands[b])));
                    if (gap > 0)
                    {
                        nfplace_indent(pl, depth + 2);
                        i_addf(pl, "row %d margin %d\n", b - first, gap);
                    }
                }
                for (b = first; b < first + count; ++b)
                {
                    for (c = 0; c < k; ++c)
                    {
                        i_cell_start(pl, c, b - first, depth + 2, NULL);
                        pl->cell(pl->ctx, bands[b].p[c], depth + 2);
                    }
                }
                nfplace_indent(pl, depth + 1);
                pl->add(pl->ctx, "}\n");
            }
            else if (bands[first].n == 1)
            {
                pl->cell(pl->ctx, bands[first].p[0], depth + 1);
            }
            else
            {
                i_band(pl, r, &bands[first], depth + 1);
            }
        }
    }
    nfplace_indent(pl, depth);
    pl->add(pl->ctx, "}\n");
    free(segs);
    free(bands);
}

/*---------------------------------------------------------------------------*/

void nfplace_layout(const NFPlace *pl, const NFRect *rects, int n, int depth, int width, const char *group)
{
    ISet s;
    int i;
    s.p = malloc(sizeof(int) * (size_t)(n > 0 ? n : 1));
    s.n = n;
    for (i = 0; i < n; ++i)
        s.p[i] = i;
    i_place(pl, rects, &s, depth, 0, width, group, 1);
    free(s.p);
}
