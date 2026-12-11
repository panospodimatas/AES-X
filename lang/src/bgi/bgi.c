/*
 * AES-X
 * bgi.c: the Borland Graphics Interface's drawing, for C's <graphics.h> and Pascal's
 * Graph unit. GemX's BGI (its gem/lib/bgi/bgi.c, BGI.SLB) is where it comes from; here
 * the picture is shown by bgiwin.c, and the text is drawn from bgifont.c's fonts.
 *
 * The picture is the library's: a byte a pixel, the colour's index -- 2, 4, 16, 64 or
 * 256 colours, as the mode has them -- drawn by BGI's own rules: its line styles and
 * widths, its fill patterns, its arcs and ellipses, flood fill, getimage and putimage's
 * operations, the write mode. Two pages (setactivepage, setvisualpage). The palette
 * maps the indices to colours; in the modes of 16 colours and fewer the background is
 * index 0's colour, as on the EGA (setbkcolor).
 */

#include "bgiint.h"
#include "bgifont.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

BGIState bgi_g;
#define G bgi_g

static const uint8_t i_FILLPAT[12][8] = {
    {0, 0, 0, 0, 0, 0, 0, 0},                         /* EMPTY_FILL */
    {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, /* SOLID_FILL */
    {0xFF, 0xFF, 0, 0, 0xFF, 0xFF, 0, 0},             /* LINE_FILL */
    {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80}, /* LTSLASH_FILL */
    {0xE0, 0xC1, 0x83, 0x07, 0x0E, 0x1C, 0x38, 0x70}, /* SLASH_FILL */
    {0xF0, 0x78, 0x3C, 0x1E, 0x0F, 0x87, 0xC3, 0xE1}, /* BKSLASH_FILL */
    {0xA5, 0xD2, 0x69, 0xB4, 0x5A, 0x2D, 0x96, 0x4B}, /* LTBKSLASH_FILL */
    {0xFF, 0x88, 0x88, 0x88, 0xFF, 0x88, 0x88, 0x88}, /* HATCH_FILL */
    {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81}, /* XHATCH_FILL */
    {0xCC, 0x33, 0xCC, 0x33, 0xCC, 0x33, 0xCC, 0x33}, /* INTERLEAVE_FILL */
    {0x80, 0x00, 0x08, 0x00, 0x80, 0x00, 0x08, 0x00}, /* WIDE_DOT_FILL */
    {0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00}, /* CLOSE_DOT_FILL */
};

static const unsigned i_LINEPAT[4] = {0xFFFF, 0xCCCC, 0xFC78, 0xF8F8};

/* The EGA's 64 colours, as setpalette names them: bits rgbRGB (VGA's values, as Free
   Pascal's palette has them) */
static uint32_t i_ega_rgb(int c)
{
    int r = ((c >> 2) & 1) * 0xA8 + ((c >> 5) & 1) * 0x54;
    int g = ((c >> 1) & 1) * 0xA8 + ((c >> 4) & 1) * 0x54;
    int b = (c & 1) * 0xA8 + ((c >> 3) & 1) * 0x54;
    return (uint32_t)(r << 16 | g << 8 | b);
}

static const signed char i_DEFAULT_EGA[16] = {0, 1, 2, 3, 4, 5, 20, 7, 56, 57, 58, 59, 60, 61, 62, 63};

/* VGA's 256 colours as the BIOS sets them: the EGA's 16, 16 greys, then 9 rings of 24
   hues (3 intensities by 3 saturations), 8 blacks */
static void i_vga256(uint32_t *pal)
{
    static const uint8_t grey[16] = {0, 5, 8, 11, 14, 17, 20, 24, 28, 32, 36, 40, 45, 50, 56, 63};
    static const uint8_t lv[3][3][5] = {
        {{0x00, 0x10, 0x1F, 0x2F, 0x3F}, {0x1F, 0x27, 0x2F, 0x37, 0x3F}, {0x2D, 0x31, 0x36, 0x3A, 0x3F}},
        {{0x00, 0x07, 0x0E, 0x15, 0x1C}, {0x0E, 0x11, 0x15, 0x18, 0x1C}, {0x14, 0x16, 0x18, 0x1A, 0x1C}},
        {{0x00, 0x04, 0x08, 0x0C, 0x10}, {0x08, 0x0A, 0x0C, 0x0E, 0x10}, {0x0B, 0x0C, 0x0D, 0x0F, 0x10}}};
    /* the ring: (r, g, b) as levels 0..4, blue to magenta to red to yellow to green to cyan */
    static const uint8_t ring[24][3] = {{0, 0, 4}, {1, 0, 4}, {2, 0, 4}, {3, 0, 4}, {4, 0, 4}, {4, 0, 3}, {4, 0, 2}, {4, 0, 1},
                                        {4, 0, 0}, {4, 1, 0}, {4, 2, 0}, {4, 3, 0}, {4, 4, 0}, {3, 4, 0}, {2, 4, 0}, {1, 4, 0},
                                        {0, 4, 0}, {0, 4, 1}, {0, 4, 2}, {0, 4, 3}, {0, 4, 4}, {0, 3, 4}, {0, 2, 4}, {0, 1, 4}};
    int i, k = 32, a, s;
    for (i = 0; i < 16; i++)
        pal[i] = i_ega_rgb(i_DEFAULT_EGA[i]);
    for (i = 0; i < 16; i++)
        pal[16 + i] = (uint32_t)(grey[i] * 4) * 0x010101u;
    for (a = 0; a < 3; a++)
        for (s = 0; s < 3; s++)
            for (i = 0; i < 24; i++)
                pal[k++] = (uint32_t)(lv[a][s][ring[i][0]] * 4) << 16 | (uint32_t)(lv[a][s][ring[i][1]] * 4) << 8 | (uint32_t)(lv[a][s][ring[i][2]] * 4);
    for (; k < 256; k++)
        pal[k] = 0;
}

/* A colour of the default 16, as setpalette takes them (Free Pascal's; 16..63: the EGA's) */
static uint32_t i_colour(int c)
{
    return c >= 0 && c < 16 ? i_ega_rgb(i_DEFAULT_EGA[c]) : i_ega_rgb(c & 63);
}

/* The picture changed: the window shows it; a closed window ends the program */
static void i_changed(void)
{
    G.gen++;
    bgi_win_changed();
    if (G.closing)
        bgi_quit();
}

static int i_cmask(void)
{
    return G.ncolors - 1;
}

/* The background's index: 0 in the palette's modes (its colour is the background's) */
static int i_bk(void)
{
    return G.ncolors > 64 ? G.bkcolor : 0;
}

/*---------------------------------------------------------------------------*/
/* Pixels */

static void i_plot_abs(int x, int y, int c)
{
    uint8_t *p;
    if (x < 0 || y < 0 || x >= G.w || y >= G.h)
        return;
    p = &G.pix[(size_t)y * (size_t)G.w + (size_t)x];
    *p = (uint8_t)(G.wmode == XOR_PUT ? (*p ^ c) & i_cmask() : c & i_cmask());
}

/* A pixel at viewport coordinates, clipped to it if it clips */
static void i_plot(int x, int y, int c)
{
    int ax = x + G.vp.left, ay = y + G.vp.top;
    if (G.vp.clip && (ax < G.vp.left || ax > G.vp.right || ay < G.vp.top || ay > G.vp.bottom))
        return;
    i_plot_abs(ax, ay, c);
}

static int i_pattern_at(int x, int y)
{
    int ax = x + G.vp.left, ay = y + G.vp.top;
    const uint8_t *p = G.fs.pattern == USER_FILL ? G.upattern : i_FILLPAT[G.fs.pattern < 12 ? G.fs.pattern : 1];
    return (p[ay & 7] >> (7 - (ax & 7))) & 1;
}

/* A span filled with the fill pattern: the fill colour where it is set, the background where not */
static void i_span(int x0, int x1, int y)
{
    int x;
    if (x0 > x1)
    {
        int t = x0;
        x0 = x1, x1 = t;
    }
    for (x = x0; x <= x1; x++)
        i_plot(x, y, i_pattern_at(x, y) ? G.fs.color : i_bk());
}

/*---------------------------------------------------------------------------*/
/* Lines */

static void i_line_thin(int x0, int y0, int x1, int y1, unsigned pat, int *step)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
    for (;;)
    {
        int e2;
        if ((pat >> (15 - (*step & 15))) & 1)
            i_plot(x0, y0, G.color);
        (*step)++;
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 >= dy)
            err += dy, x0 += sx;
        if (e2 <= dx)
            err += dx, y0 += sy;
    }
}

static void i_line(int x0, int y0, int x1, int y1)
{
    unsigned pat = G.ls.linestyle == USERBIT_LINE ? G.ls.upattern : i_LINEPAT[G.ls.linestyle & 3];
    int step = 0;
    if (G.ls.thickness == THICK_WIDTH)
    {
        int horiz = abs(x1 - x0) >= abs(y1 - y0), d;
        for (d = -1; d <= 1; d++)
        {
            step = 0;
            if (horiz)
                i_line_thin(x0, y0 + d, x1, y1 + d, pat, &step);
            else
                i_line_thin(x0 + d, y0, x1 + d, y1, pat, &step);
        }
    }
    else
    {
        i_line_thin(x0, y0, x1, y1, pat, &step);
    }
    i_changed();
}

/*---------------------------------------------------------------------------*/
/* Modes */

static const struct
{
    int w, h;
} i_NEWMODES[15] = {{320, 200}, {320, 256}, {320, 400}, {512, 384}, {640, 200}, {640, 256}, {640, 350}, {640, 400},
                    {640, 480}, {800, 600}, {832, 624}, {1024, 768}, {1280, 1024}, {1600, 1200}, {2048, 1536}};

/* A driver's mode: its size and colours; 0 when it has not that mode */
static int i_mode(int driver, int mode, int *w, int *h, int *ncolors)
{
    *w = 640, *h = 480, *ncolors = 16;
    switch (driver)
    {
    case VGA:
        if (mode < VGALO || mode > VGAHI)
            return 0;
        *h = mode == VGALO ? 200 : mode == VGAMED ? 350 : 480;
        return 1;
    case EGA:
    case EGA64:
        if (mode < EGALO || mode > EGAHI)
            return 0;
        *h = mode == EGALO ? 200 : 350;
        return 1;
    case EGAMONO:
        *h = 350, *ncolors = 2;
        return mode == 0;
    case HERCMONO:
        *w = 720, *h = 348, *ncolors = 2;
        return mode == 0;
    case CGA:
    case MCGA:
    case ATT400:
        if (mode < 0 || mode > (driver == CGA ? CGAHI : MCGAHI))
            return 0;
        if (mode <= 3)
            *w = 320, *h = 200, *ncolors = 4;
        else
            *h = mode == 5 ? (driver == ATT400 ? 400 : 480) : 200, *ncolors = 2;
        return 1;
    case IBM8514:
        if (mode < 0 || mode > 1)
            return 0;
        *ncolors = 256;
        if (mode == 1)
            *w = 1024, *h = 768;
        return 1;
    case D1bit:
    case D2bit:
    case D4bit:
    case D6bit:
    case D8bit:
        *ncolors = driver == D1bit ? 2 : driver == D2bit ? 4 : driver == D4bit ? 16 : driver == D6bit ? 64 : 256;
        if (mode == detectMode)
            return 1;
        if (mode < m320x200 || mode > m2048x1536)
            return 0;
        *w = i_NEWMODES[mode - m320x200].w, *h = i_NEWMODES[mode - m320x200].h;
        return 1;
    default:
        return 0;
    }
}

static void i_palette(void)
{
    static const int cga[4][3] = {{LIGHTGREEN, LIGHTRED, YELLOW}, {LIGHTCYAN, LIGHTMAGENTA, WHITE}, {GREEN, RED, BROWN}, {CYAN, MAGENTA, LIGHTGRAY}};
    int i;
    memset(G.pal, 0, sizeof(G.pal));
    for (i = 0; i < 16; i++)
        G.egapal[i] = i_DEFAULT_EGA[i];
    if (G.ncolors == 256)
        i_vga256(G.pal);
    else if (G.ncolors == 64)
        for (i = 0; i < 64; i++)
            G.pal[i] = i_ega_rgb(i);
    else if (G.ncolors == 16)
        for (i = 0; i < 16; i++)
            G.pal[i] = i_ega_rgb(i_DEFAULT_EGA[i]);
    else if (G.ncolors == 4)
    {
        int p = (G.driver == CGA || G.driver == MCGA || G.driver == ATT400) && G.mode <= 3 ? G.mode : 1;
        for (i = 0; i < 3; i++)
            G.pal[i + 1] = i_colour(cga[p][i]);
    }
    else
        G.pal[1] = i_colour(WHITE);
}

static void i_defaults(void)
{
    G.color = i_cmask(), G.bkcolor = BLACK, G.wmode = COPY_PUT;
    G.cpx = G.cpy = 0;
    G.vp.left = 0, G.vp.top = 0, G.vp.right = G.w - 1, G.vp.bottom = G.h - 1, G.vp.clip = 1;
    G.ls.linestyle = SOLID_LINE, G.ls.upattern = 0xFFFF, G.ls.thickness = NORM_WIDTH;
    G.fs.pattern = SOLID_FILL, G.fs.color = i_cmask();
    memset(G.upattern, 0xFF, 8);
    G.ts.font = DEFAULT_FONT, G.ts.direction = HORIZ_DIR, G.ts.charsize = 1, G.ts.horiz = LEFT_TEXT, G.ts.vert = TOP_TEXT;
    G.multx = G.divx = G.multy = G.divy = 1;
    i_palette();
    /* the pixels' shape: the old modes were shown 4 by 3 */
    G.yasp = 10000;
    G.xasp = G.w <= 720 && G.w * 3 != G.h * 4 ? (int)(10000L * G.h * 4 / (G.w * 3L)) : 10000;
}

/* The pages, for the size: 0 no memory */
static int i_pages(void)
{
    free(G.page[0]);
    free(G.page[1]);
    G.page[0] = calloc((size_t)G.w * (size_t)G.h, 1);
    G.page[1] = calloc((size_t)G.w * (size_t)G.h, 1);
    G.active = G.visual = 0;
    G.pix = G.page[0];
    return G.page[0] != NULL && G.page[1] != NULL;
}

/*---------------------------------------------------------------------------*/
/* The API */

void bgi_detectgraph(int *graphdriver, int *graphmode)
{
    *graphdriver = VGA;
    *graphmode = VGAHI;
}

void bgi_initgraph(int *graphdriver, int *graphmode, const char *pathtodriver)
{
    int w, h, n;
    (void)pathtodriver;
    if (*graphdriver == DETECT)
        bgi_detectgraph(graphdriver, graphmode);
    if (!i_mode(*graphdriver, *graphmode, &w, &h, &n))
    {
        int lo, hi;
        bgi_getmoderange(*graphdriver, &lo, &hi);
        G.result = hi < 0 ? grInvalidDriver : grInvalidMode;
        *graphdriver = G.result;
        return;
    }
    if (G.open)
        bgi_closegraph();
    G.driver = *graphdriver, G.mode = *graphmode;
    if (G.mode == detectMode)
        G.mode = m640x480;
    G.w = w, G.h = h, G.ncolors = n;
    if (!i_pages())
    {
        G.result = grNoLoadMem;
        *graphdriver = grNoLoadMem;
        return;
    }
    i_defaults();
    G.closing = 0, G.hidden = 0;
    if (!bgi_win_open())
    {
        free(G.page[0]);
        free(G.page[1]);
        G.page[0] = G.page[1] = G.pix = NULL;
        G.result = grNotDetected;
        *graphdriver = grNotDetected;
        return;
    }
    G.open = 1;
    G.result = grOk;
    i_changed();
}

void bgi_closegraph(void)
{
    if (!G.open)
        return;
    if (bgi_win_test())
        bgi_win_frame();
    bgi_win_close();
    free(G.page[0]);
    free(G.page[1]);
    G.page[0] = G.page[1] = G.pix = NULL;
    G.open = 0;
}

int bgi_isopen(void)
{
    return G.open;
}

int bgi_graphresult(void)
{
    int r = G.result;
    G.result = grOk;
    return r;
}

const char *bgi_grapherrormsg(int e)
{
    switch (e)
    {
    case grOk: return "No error";
    case grNoInitGraph: return "(BGI) graphics not installed";
    case grNotDetected: return "Graphics hardware not detected";
    case grFileNotFound: return "Device driver file not found";
    case grInvalidDriver: return "Invalid device driver file";
    case grNoLoadMem: return "Not enough memory to load driver";
    case grNoScanMem: return "Out of memory in scan fill";
    case grNoFloodMem: return "Out of memory in flood fill";
    case grFontNotFound: return "Font file not found";
    case grNoFontMem: return "Not enough memory to load font";
    case grInvalidMode: return "Invalid graphics mode for selected driver";
    case grError: return "Graphics error";
    case grIOerror: return "Graphics I/O error";
    case grInvalidFont: return "Invalid font file";
    case grInvalidFontNum: return "Invalid font number";
    case grInvalidVersion: return "Invalid File Version Number";
    default: return "Graphics error";
    }
}

void bgi_graphdefaults(void)
{
    i_defaults();
    i_changed();
}

void bgi_restorecrtmode(void)
{
    if (G.open && !G.hidden)
    {
        G.hidden = 1;
        bgi_win_hide(1);
    }
}

void bgi_setgraphmode(int mode)
{
    int w, h, n;
    if (!G.open)
    {
        G.result = grNoInitGraph;
        return;
    }
    if (!i_mode(G.driver, mode, &w, &h, &n))
    {
        G.result = grInvalidMode;
        return;
    }
    if (w != G.w || h != G.h || n != G.ncolors)
    {
        int d = G.driver;
        bgi_closegraph();
        bgi_initgraph(&d, &mode, NULL);
        return;
    }
    G.mode = mode;
    i_defaults();
    bgi_cleardevice();
    if (G.hidden)
    {
        G.hidden = 0;
        bgi_win_hide(0);
    }
}

int bgi_getgraphmode(void) { return G.mode; }

void bgi_getmoderange(int d, int *lo, int *hi)
{
    switch (d)
    {
    case VGA: *lo = VGALO, *hi = VGAHI; break;
    case EGA: case EGA64: *lo = EGALO, *hi = EGAHI; break;
    case CGA: *lo = CGAC0, *hi = CGAHI; break;
    case MCGA: case ATT400: *lo = 0, *hi = 5; break;
    case EGAMONO: case HERCMONO: *lo = *hi = 0; break;
    case IBM8514: *lo = 0, *hi = 1; break;
    case D1bit: case D2bit: case D4bit: case D6bit: case D8bit: *lo = m320x200, *hi = m1024x768; break;
    default: *lo = *hi = -1; break;
    }
}

int bgi_getmaxmode(void)
{
    int lo, hi;
    bgi_getmoderange(G.open ? G.driver : VGA, &lo, &hi);
    return hi;
}

const char *bgi_getdrivername(void)
{
    switch (G.driver)
    {
    case CGA: return "CGA";
    case MCGA: return "MCGA";
    case EGA: return "EGA";
    case EGA64: return "EGA64";
    case EGAMONO: return "EGAMONO";
    case IBM8514: return "IBM8514";
    case HERCMONO: return "HercMono";
    case ATT400: return "ATT400";
    case D1bit: return "D1bit";
    case D2bit: return "D2bit";
    case D4bit: return "D4bit";
    case D6bit: return "D6bit";
    case D8bit: return "D8bit";
    default: return "VGA";
    }
}

const char *bgi_getmodename(int m)
{
    static char name[48];
    int w, h, n;
    if (!i_mode(G.open ? G.driver : VGA, m, &w, &h, &n))
        return "";
    snprintf(name, sizeof(name), "%d x %d %s", w, h, G.driver >= D1bit ? "" : bgi_getdrivername());
    if (G.driver >= D1bit)
        snprintf(name, sizeof(name), "%d x %d x %d", w, h, n);
    return name;
}

int bgi_getmaxx(void) { return G.w - 1; }
int bgi_getmaxy(void) { return G.h - 1; }
int bgi_getmaxcolor(void) { return G.ncolors - 1; }
int bgi_getpalettesize(void) { return G.ncolors > 16 ? G.ncolors : 16; }
int bgi_getx(void) { return G.cpx; }
int bgi_gety(void) { return G.cpy; }
void bgi_moveto(int x, int y) { G.cpx = x, G.cpy = y; }
void bgi_moverel(int dx, int dy) { G.cpx += dx, G.cpy += dy; }
void bgi_setcolor(int c) { G.color = c & i_cmask(); }
int bgi_getcolor(void) { return G.color; }
void bgi_setwritemode(int mode) { G.wmode = mode == XOR_PUT ? XOR_PUT : COPY_PUT; }
void bgi_getaspectratio(int *x, int *y) { *x = G.xasp, *y = G.yasp; }
void bgi_setaspectratio(int x, int y) { G.xasp = x, G.yasp = y; }
int bgi_installuserdriver(const char *n, int (*d)(void)) { (void)n, (void)d; return grError; }
int bgi_installuserfont(const char *n) { (void)n; return DEFAULT_FONT; }

/* The background: in the modes of 64 colours and fewer index 0's colour -- the palette's
   colour c (the EGA's, VGA's), or the 16 colours' c (CGA's and the two-colour modes', whose
   background is any of them) */
void bgi_setbkcolor(int c)
{
    if (G.ncolors <= 4)
    {
        G.bkcolor = c & 15;
        G.pal[0] = i_colour(G.bkcolor);
    }
    else
    {
        G.bkcolor = c & i_cmask();
        if (G.ncolors <= 64)
            G.pal[0] = G.pal[G.bkcolor];
    }
    i_changed();
}

int bgi_getbkcolor(void) { return G.bkcolor; }

void bgi_setpalette(int i, int c)
{
    if (i < 0 || i >= G.ncolors)
    {
        G.result = grError;
        return;
    }
    if (i < 16)
        G.egapal[i] = (signed char)c;
    G.pal[i] = i_colour(c);
    i_changed();
}

void bgi_setallpalette(const struct palettetype *p)
{
    int i;
    for (i = 0; i < 16 && i < p->size; i++)
        if (p->colors[i] >= 0)
            bgi_setpalette(i, p->colors[i]);
}

void bgi_getpalette(struct palettetype *p)
{
    p->size = (unsigned char)(G.ncolors < 16 ? G.ncolors : 16);
    memcpy(p->colors, G.egapal, 16);
}

struct palettetype *bgi_getdefaultpalette(void)
{
    static struct palettetype d = {16, {0, 1, 2, 3, 4, 5, 20, 7, 56, 57, 58, 59, 60, 61, 62, 63}};
    return &d;
}

void bgi_setrgbpalette(int i, int r, int g, int b)
{
    if (i < 0 || i >= G.ncolors)
        return;
    G.pal[i] = (uint32_t)((r & 255) << 16 | (g & 255) << 8 | (b & 255));
    i_changed();
}

void bgi_getrgbpalette(int i, int *r, int *g, int *b)
{
    uint32_t c = i >= 0 && i < 256 ? G.pal[i] : 0;
    *r = (int)(c >> 16) & 255, *g = (int)(c >> 8) & 255, *b = (int)c & 255;
}

void bgi_setviewport(int l, int t, int r, int b, int clip)
{
    if (l < 0 || t < 0 || r >= G.w || b >= G.h || l > r || t > b)
    {
        G.result = grError;
        return;
    }
    G.vp.left = l, G.vp.top = t, G.vp.right = r, G.vp.bottom = b, G.vp.clip = clip != 0;
    G.cpx = G.cpy = 0;
}

void bgi_getviewsettings(struct viewporttype *v) { *v = G.vp; }

void bgi_clearviewport(void)
{
    int y;
    if (G.pix == NULL)
        return;
    for (y = G.vp.top; y <= G.vp.bottom; y++)
        memset(&G.pix[(size_t)y * (size_t)G.w + (size_t)G.vp.left], i_bk(), (size_t)(G.vp.right - G.vp.left + 1));
    G.cpx = G.cpy = 0;
    i_changed();
}

void bgi_cleardevice(void)
{
    if (G.pix == NULL)
        return;
    memset(G.pix, i_bk(), (size_t)G.w * (size_t)G.h);
    G.cpx = G.cpy = 0;
    i_changed();
}

void bgi_setactivepage(int p)
{
    G.active = p & 1;
    G.pix = G.page[G.active];
}

void bgi_setvisualpage(int p)
{
    G.visual = p & 1;
    i_changed();
}

void bgi_putpixel(int x, int y, int c)
{
    int m = G.wmode;
    if (G.pix == NULL)
        return;
    G.wmode = COPY_PUT;
    i_plot(x, y, c);
    G.wmode = m;
    i_changed();
}

unsigned bgi_getpixel(int x, int y)
{
    int ax = x + G.vp.left, ay = y + G.vp.top;
    if (G.pix == NULL || ax < 0 || ay < 0 || ax >= G.w || ay >= G.h)
        return 0;
    return G.pix[(size_t)ay * (size_t)G.w + (size_t)ax];
}

void bgi_setlinestyle(int style, unsigned pattern, int thickness)
{
    if (style < 0 || style > USERBIT_LINE)
    {
        G.result = grError;
        return;
    }
    G.ls.linestyle = style, G.ls.upattern = pattern & 0xFFFF, G.ls.thickness = thickness == THICK_WIDTH ? THICK_WIDTH : NORM_WIDTH;
}

void bgi_getlinesettings(struct linesettingstype *l) { *l = G.ls; }

void bgi_setfillstyle(int pattern, int color)
{
    if (pattern < 0 || pattern > USER_FILL)
    {
        G.result = grError;
        return;
    }
    G.fs.pattern = pattern, G.fs.color = color & i_cmask();
}

void bgi_setfillpattern(const char *p, int color)
{
    memcpy(G.upattern, p, 8);
    G.fs.pattern = USER_FILL, G.fs.color = color & i_cmask();
}

void bgi_getfillpattern(char *p) { memcpy(p, G.upattern, 8); }
void bgi_getfillsettings(struct fillsettingstype *f) { *f = G.fs; }

void bgi_line(int x1, int y1, int x2, int y2)
{
    if (G.pix != NULL)
        i_line(x1, y1, x2, y2);
}

void bgi_lineto(int x, int y)
{
    bgi_line(G.cpx, G.cpy, x, y);
    G.cpx = x, G.cpy = y;
}

void bgi_linerel(int dx, int dy) { bgi_lineto(G.cpx + dx, G.cpy + dy); }

void bgi_hline(int x1, int x2, int y)
{
    int x;
    if (G.pix == NULL)
        return;
    if (x1 > x2)
        x = x1, x1 = x2, x2 = x;
    for (x = x1; x <= x2; x++)
        i_plot(x, y, G.color);
    i_changed();
}

void bgi_vline(int x, int y1, int y2)
{
    int y;
    if (G.pix == NULL)
        return;
    if (y1 > y2)
        y = y1, y1 = y2, y2 = y;
    for (y = y1; y <= y2; y++)
        i_plot(x, y, G.color);
    i_changed();
}

void bgi_rectangle(int l, int t, int r, int b)
{
    bgi_line(l, t, r, t);
    bgi_line(r, t, r, b);
    bgi_line(r, b, l, b);
    bgi_line(l, b, l, t);
}

void bgi_drawpoly(int n, const int *p)
{
    int i;
    for (i = 0; i + 1 < n; i++)
        bgi_line(p[2 * i], p[2 * i + 1], p[2 * i + 2], p[2 * i + 3]);
}

void bgi_bar(int l, int t, int r, int b)
{
    int m = G.wmode, y;
    if (G.pix == NULL)
        return;
    if (t > b)
        y = t, t = b, b = y;
    G.wmode = COPY_PUT;
    for (y = t; y <= b; y++)
        i_span(l, r, y);
    G.wmode = m;
    i_changed();
}

void bgi_bar3d(int l, int t, int r, int b, int depth, int topflag)
{
    bgi_bar(l, t, r, b);
    bgi_rectangle(l, t, r, b);
    if (depth)
    {
        int d = depth, h = depth * 3 / 4 ? depth * 3 / 4 : depth;
        if (topflag)
        {
            bgi_line(l, t, l + d, t - h);
            bgi_line(l + d, t - h, r + d, t - h);
        }
        bgi_line(r, t, r + d, t - h);
        bgi_line(r + d, t - h, r + d, b - h);
        bgi_line(r + d, b - h, r, b);
    }
}

/* A polygon filled by scanlines (even-odd), its outline drawn after */
void bgi_fillpoly(int n, const int *p)
{
    int ymin, ymax, i, y, m, *xs;
    if (n < 3 || G.pix == NULL)
        return;
    ymin = ymax = p[1];
    for (i = 1; i < n; i++)
    {
        if (p[2 * i + 1] < ymin)
            ymin = p[2 * i + 1];
        if (p[2 * i + 1] > ymax)
            ymax = p[2 * i + 1];
    }
    xs = malloc((size_t)n * sizeof(int));
    if (xs == NULL)
    {
        G.result = grNoScanMem;
        return;
    }
    m = G.wmode;
    G.wmode = COPY_PUT;
    for (y = ymin; y <= ymax; y++)
    {
        int k = 0, a, b;
        for (i = 0; i < n; i++)
        {
            int x0 = p[2 * i], y0 = p[2 * i + 1], x1 = p[2 * ((i + 1) % n)], y1 = p[2 * ((i + 1) % n) + 1];
            if ((y0 <= y && y1 > y) || (y1 <= y && y0 > y))
                xs[k++] = x0 + (int)((long long)(y - y0) * (x1 - x0) / (y1 - y0));
        }
        for (a = 1; a < k; a++)
            for (b = a; b > 0 && xs[b] < xs[b - 1]; b--)
            {
                int t = xs[b];
                xs[b] = xs[b - 1], xs[b - 1] = t;
            }
        for (a = 0; a + 1 < k; a += 2)
            i_span(xs[a], xs[a + 1], y);
    }
    G.wmode = m;
    free(xs);
    bgi_drawpoly(n, p);
    bgi_line(p[2 * (n - 1)], p[2 * (n - 1) + 1], p[0], p[1]);
}

/*---------------------------------------------------------------------------*/
/* Arcs and ellipses: by angle, BGI's degrees counterclockwise from 3 o'clock */

#define i_MOST 4096

static void i_ellipse_points(int cx, int cy, int sa, int ea, int rx, int ry, int *pts, int *n, int most)
{
    int steps, i;
    while (ea < sa)
        ea += 360;
    steps = (int)((long)(ea - sa) * (rx > ry ? rx : ry) / 30) + 8;
    if (steps > most - 1)
        steps = most - 1;
    *n = 0;
    for (i = 0; i <= steps; i++)
    {
        double a = (sa + (double)(ea - sa) * i / steps) * M_PI / 180.0;
        pts[2 * *n] = cx + (int)lround(rx * cos(a));
        pts[2 * *n + 1] = cy - (int)lround(ry * sin(a));
        (*n)++;
    }
}

void bgi_ellipse(int x, int y, int sa, int ea, int rx, int ry)
{
    static int pts[2 * i_MOST];
    struct linesettingstype was = G.ls;
    int n;
    if (G.pix == NULL)
        return;
    i_ellipse_points(x, y, sa, ea, rx, ry, pts, &n, i_MOST);
    G.ls.linestyle = SOLID_LINE;
    bgi_drawpoly(n, pts);
    G.ls = was;
    G.arc.x = x, G.arc.y = y, G.arc.xstart = pts[0], G.arc.ystart = pts[1], G.arc.xend = pts[2 * (n - 1)], G.arc.yend = pts[2 * (n - 1) + 1];
}

static int i_ry(int r)
{
    return (int)((long)r * G.xasp / (G.yasp ? G.yasp : 1));
}

void bgi_arc(int x, int y, int sa, int ea, int r) { bgi_ellipse(x, y, sa, ea, r, i_ry(r)); }
void bgi_circle(int x, int y, int r) { bgi_arc(x, y, 0, 360, r); }
void bgi_getarccoords(struct arccoordstype *a) { *a = G.arc; }

void bgi_sector(int x, int y, int sa, int ea, int rx, int ry)
{
    static int pts[2 * (i_MOST + 2)];
    int n;
    if (G.pix == NULL)
        return;
    i_ellipse_points(x, y, sa, ea, rx, ry, pts + 2, &n, i_MOST);
    pts[0] = x, pts[1] = y;
    bgi_fillpoly(n + 1, pts);
    G.arc.x = x, G.arc.y = y, G.arc.xstart = pts[2], G.arc.ystart = pts[3], G.arc.xend = pts[2 * n], G.arc.yend = pts[2 * n + 1];
}

void bgi_pieslice(int x, int y, int sa, int ea, int r) { bgi_sector(x, y, sa, ea, r, i_ry(r)); }

void bgi_fillellipse(int x, int y, int rx, int ry)
{
    static int pts[2 * i_MOST];
    int n;
    if (G.pix == NULL)
        return;
    i_ellipse_points(x, y, 0, 360, rx, ry, pts, &n, i_MOST);
    bgi_fillpoly(n, pts);
}

/* Flood fill: the region around (x, y) bounded by the border colour */
void bgi_floodfill(int x, int y, int border)
{
    int ax = x + G.vp.left, ay = y + G.vp.top, cap = 4096, n = 0, m;
    uint8_t *seen;
    int *st;
    border &= i_cmask();
    if (G.pix == NULL || ax < 0 || ay < 0 || ax >= G.w || ay >= G.h || G.pix[(size_t)ay * (size_t)G.w + (size_t)ax] == border)
        return;
    seen = calloc((size_t)G.w * (size_t)G.h, 1);
    st = malloc((size_t)cap * 2 * sizeof(int));
    if (seen == NULL || st == NULL)
    {
        free(seen);
        free(st);
        G.result = grNoFloodMem;
        return;
    }
    m = G.wmode;
    G.wmode = COPY_PUT;
    st[0] = ax, st[1] = ay, n = 1;
    while (n)
    {
        int px, py, l, r, i, dy;
        n--;
        px = st[n * 2], py = st[n * 2 + 1];
        l = r = px;
        while (l > 0 && G.pix[(size_t)py * G.w + l - 1] != border && !seen[(size_t)py * G.w + l - 1])
            l--;
        while (r < G.w - 1 && G.pix[(size_t)py * G.w + r + 1] != border && !seen[(size_t)py * G.w + r + 1])
            r++;
        for (i = l; i <= r; i++)
            seen[(size_t)py * G.w + i] = 1;
        for (i = l; i <= r; i++)
            if (!G.vp.clip || (i >= G.vp.left && i <= G.vp.right && py >= G.vp.top && py <= G.vp.bottom))
                i_plot_abs(i, py, i_pattern_at(i - G.vp.left, py - G.vp.top) ? G.fs.color : i_bk());
        for (dy = -1; dy <= 1; dy += 2)
        {
            int ny = py + dy;
            if (ny < 0 || ny >= G.h)
                continue;
            for (i = l; i <= r; i++)
            {
                size_t k = (size_t)ny * G.w + i;
                if (!seen[k] && G.pix[k] != border)
                {
                    if (n == cap)
                    {
                        int *s2 = realloc(st, (size_t)cap * 4 * sizeof(int));
                        if (s2 == NULL)
                            goto out;
                        st = s2, cap *= 2;
                    }
                    st[n * 2] = i, st[n * 2 + 1] = ny, n++;
                    while (i <= r && !seen[(size_t)ny * G.w + i] && G.pix[(size_t)ny * G.w + i] != border)
                        i++;
                }
            }
        }
    }
out:
    G.wmode = m;
    free(seen);
    free(st);
    i_changed();
}

/*---------------------------------------------------------------------------*/
/* Images: width - 1, height - 1 (16 bits each), then a byte a pixel */

unsigned bgi_imagesize(int l, int t, int r, int b)
{
    return (unsigned)(6 + (abs(r - l) + 1) * (abs(b - t) + 1));
}

void bgi_getimage(int l, int t, int r, int b, void *bitmap)
{
    uint16_t *h = bitmap;
    uint8_t *p = (uint8_t *)bitmap + 4;
    int w, ht, x, y;
    if (l > r)
        x = l, l = r, r = x;
    if (t > b)
        y = t, t = b, b = y;
    w = r - l + 1, ht = b - t + 1;
    h[0] = (uint16_t)(w - 1), h[1] = (uint16_t)(ht - 1);
    for (y = 0; y < ht; y++)
        for (x = 0; x < w; x++)
            *p++ = (uint8_t)bgi_getpixel(l + x, t + y);
}

void bgi_putimage(int l, int t, const void *bitmap, int op)
{
    const uint16_t *h = bitmap;
    const uint8_t *p = (const uint8_t *)bitmap + 4;
    int w = h[0] + 1, ht = h[1] + 1, x, y, mask = i_cmask();
    if (G.pix == NULL)
        return;
    for (y = 0; y < ht; y++)
        for (x = 0; x < w; x++)
        {
            int c = *p++, ax = l + x + G.vp.left, ay = t + y + G.vp.top;
            uint8_t *d;
            if (ax < 0 || ay < 0 || ax >= G.w || ay >= G.h)
                continue;
            d = &G.pix[(size_t)ay * G.w + ax];
            switch (op)
            {
            case XOR_PUT: *d = (uint8_t)((*d ^ c) & mask); break;
            case OR_PUT: *d = (uint8_t)((*d | c) & mask); break;
            case AND_PUT: *d = (uint8_t)(*d & c); break;
            case NOT_PUT: *d = (uint8_t)(~c & mask); break;
            default: *d = (uint8_t)(c & mask); break;
            }
        }
    i_changed();
}

/*---------------------------------------------------------------------------*/
/* Text: DEFAULT_FONT 8 by 8 a size; the stroked fonts Hershey's, their capitals
 * bgi_stroked's cap pixels high at size 4. A string is UTF-8 where it is, its
 * characters drawn as code page 437's; other bytes are code page 437's own. */

void bgi_settextstyle(int font, int direction, int charsize)
{
    if (font < DEFAULT_FONT || font > BOLD_FONT)
    {
        G.result = grInvalidFontNum;
        return;
    }
    if (charsize < 0)
        charsize = 1;
    if (charsize > 10)
        charsize = 10;
    G.ts.font = font, G.ts.direction = direction == VERT_DIR ? VERT_DIR : HORIZ_DIR;
    G.ts.charsize = font == DEFAULT_FONT && charsize == 0 ? 1 : charsize;
}

void bgi_setusercharsize(int mx, int dx, int my, int dy)
{
    G.multx = mx, G.divx = dx ? dx : 1, G.multy = my, G.divy = dy ? dy : 1;
    if (G.ts.font != DEFAULT_FONT)
        G.ts.charsize = USER_CHAR_SIZE;
}

void bgi_settextjustify(int horiz, int vert)
{
    if (horiz < LEFT_TEXT || horiz > RIGHT_TEXT || vert < BOTTOM_TEXT || vert > TOP_TEXT)
    {
        G.result = grError;
        return;
    }
    G.ts.horiz = horiz, G.ts.vert = vert;
}

void bgi_gettextsettings(struct textsettingstype *t) { *t = G.ts; }

/* The length of the UTF-8 sequence at s; 0 when it is none (or ASCII) */
static int i_utf8_len(const unsigned char *s)
{
    unsigned c = s[0];
    int n = c >= 0xF0 && c <= 0xF4 ? 4 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xC2 && c < 0xE0 ? 2 : 0, i;
    for (i = 1; i < n; i++)
        if ((s[i] & 0xC0) != 0x80)
            return 0;
    return n;
}

/* Is all of s UTF-8 (and not ASCII alone)? Then its characters are decoded; else its
   bytes are code page 437's (a {$CODEPAGE CP437} source's, say) */
static int i_utf8 = 0;

static void i_text_begin(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    int any = 0;
    i_utf8 = 0;
    while (*p)
    {
        if (*p < 0x80)
            p++;
        else
        {
            int n = i_utf8_len(p);
            if (n == 0)
                return;
            p += n, any = 1;
        }
    }
    i_utf8 = any;
}

/* The next character of s, as code page 437 has it */
static int i_next437(const unsigned char **ps)
{
    const unsigned char *s = *ps;
    unsigned c = s[0], u;
    int n = i_utf8 ? i_utf8_len(s) : 0, i;
    if (n > 1)
    {
        u = c & (0x3F >> (n - 1));
        for (i = 1; i < n; i++)
        {
            if ((s[i] & 0xC0) != 0x80)
                break;
            u = (u << 6) | (s[i] & 0x3F);
        }
        if (i == n)
        {
            int b;
            for (b = 1; b < 256; b++)
            {
                if (bgi_cp437[b] == u)
                {
                    *ps += n;
                    return b;
                }
            }
            *ps += n;
            return '?';
        }
    }
    *ps += 1;
    return (int)c;
}

/* A stroked font's scales, x and y: pixels a unit */
static void i_scales(const BGIStroked *f, double *fx, double *fy)
{
    static const double mult[11] = {1, 0.6, 2.0 / 3, 0.75, 1, 4.0 / 3, 5.0 / 3, 2, 2.5, 3, 4};
    double unit = (double)f->cap / (double)(f->base - f->top);
    if (G.ts.charsize == USER_CHAR_SIZE)
    {
        *fx = unit * G.multx / G.divx;
        *fy = unit * G.multy / G.divy;
    }
    else
    {
        *fx = *fy = unit * mult[G.ts.charsize];
    }
}

static const int8_t *i_glyph(const BGIStroked *f, int c)
{
    if (c < 32 || c > 127)
        c = c == 0xF8 ? 'o' : c == 0xE1 ? 'B' : '?';
    return f->data + f->at[c - 32];
}

int bgi_textwidth(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    i_text_begin(s);
    if (G.ts.font == DEFAULT_FONT)
    {
        int n = 0;
        while (*p)
            i_next437(&p), n++;
        return n * 8 * G.ts.charsize;
    }
    else
    {
        const BGIStroked *f = &bgi_stroked[G.ts.font - 1];
        double fx, fy, w = 0;
        i_scales(f, &fx, &fy);
        while (*p)
        {
            const int8_t *g = i_glyph(f, i_next437(&p));
            w += (g[1] - g[0]) * fx;
        }
        return (int)lround(w);
    }
}

int bgi_textheight(const char *s)
{
    (void)s;
    if (G.ts.font == DEFAULT_FONT)
        return 8 * G.ts.charsize;
    else
    {
        const BGIStroked *f = &bgi_stroked[G.ts.font - 1];
        double fx, fy;
        i_scales(f, &fx, &fy);
        return (int)lround((f->base - f->top) * fy);
    }
}

/* A point of the text, along it (u) and down (v) from where it starts: horizontally,
   or turned a quarter to the left */
static void i_text_plot(int x, int y, int u, int v)
{
    if (G.ts.direction == VERT_DIR)
        i_plot(x + v, y - u, G.color);
    else
        i_plot(x + u, y + v, G.color);
}

static void i_text_line(int x, int y, int u0, int v0, int u1, int v1)
{
    if (G.ts.direction == VERT_DIR)
        i_line(x + v0, y - u0, x + v1, y - u1);
    else
        i_line(x + u0, y + v0, x + u1, y + v1);
}

static void i_draw_text(int x, int y, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    int w = bgi_textwidth(s), h = bgi_textheight(s), m = G.wmode;
    if (G.pix == NULL)
        return;
    /* the justification: x, y the text's left or middle or right; top or middle or bottom
       (a stroked font's bottom its baseline) */
    if (G.ts.direction == HORIZ_DIR)
    {
        x -= G.ts.horiz == CENTER_TEXT ? w / 2 : G.ts.horiz == RIGHT_TEXT ? w : 0;
        y -= G.ts.vert == CENTER_TEXT ? h / 2 : G.ts.vert == BOTTOM_TEXT ? h : 0;
    }
    else
    {
        y += G.ts.horiz == CENTER_TEXT ? w / 2 : G.ts.horiz == RIGHT_TEXT ? w : 0;
        x -= G.ts.vert == CENTER_TEXT ? h / 2 : G.ts.vert == BOTTOM_TEXT ? h : 0;
    }
    G.wmode = COPY_PUT;
    i_text_begin(s);
    if (G.ts.font == DEFAULT_FONT)
    {
        int n = G.ts.charsize, pen = 0;
        while (*p)
        {
            const uint8_t *g = bgi_font8x8[i_next437(&p)];
            int r, c, i, j;
            for (r = 0; r < 8; r++)
                for (c = 0; c < 8; c++)
                    if ((g[r] >> c) & 1)
                        for (j = 0; j < n; j++)
                            for (i = 0; i < n; i++)
                                i_text_plot(x, y, pen + c * n + i, r * n + j);
            pen += 8 * n;
        }
    }
    else
    {
        const BGIStroked *f = &bgi_stroked[G.ts.font - 1];
        struct linesettingstype was = G.ls;
        double fx, fy, pen = 0;
        i_scales(f, &fx, &fy);
        G.ls.linestyle = SOLID_LINE, G.ls.thickness = NORM_WIDTH;
        while (*p)
        {
            const int8_t *g = i_glyph(f, i_next437(&p));
            int left = g[0], right = g[1], down = 0, pu = 0, pv = 0;
            g += 2;
            for (; !(g[0] == -128 && g[1] == 127); g += 2)
            {
                int u, v;
                if (g[0] == -128)
                {
                    down = 0;
                    continue;
                }
                u = (int)lround(pen + (g[0] - left) * fx);
                v = (int)lround((g[1] - f->top) * fy);
                if (down)
                    i_text_line(x, y, pu, pv, u, v);
                pu = u, pv = v, down = 1;
            }
            pen += (right - left) * fx;
        }
        G.ls = was;
    }
    G.wmode = m;
    i_changed();
}

void bgi_outtextxy(int x, int y, const char *s)
{
    i_draw_text(x, y, s);
}

void bgi_outtext(const char *s)
{
    i_draw_text(G.cpx, G.cpy, s);
    if (G.ts.direction == HORIZ_DIR && G.ts.horiz == LEFT_TEXT)
        G.cpx += bgi_textwidth(s);
}

/*---------------------------------------------------------------------------*/
/* For Pascal's Graph unit: polygons of 16-bit points (its PointType), the default palette
   as colours */

static int *i_widen(int n, const int16_t *p)
{
    int *q = malloc((size_t)(n > 0 ? n : 1) * 2 * sizeof(int)), i;
    if (q != NULL)
        for (i = 0; i < 2 * n; i++)
            q[i] = p[i];
    return q;
}

void bgi_drawpoly16(int n, const int16_t *p)
{
    int *q = i_widen(n, p);
    if (q != NULL)
        bgi_drawpoly(n, q);
    free(q);
}

void bgi_fillpoly16(int n, const int16_t *p)
{
    int *q = i_widen(n, p);
    if (q != NULL)
        bgi_fillpoly(n, q);
    free(q);
}

/* The mode's default palette, 0xRRGGBB a colour, 256 of them */
void bgi_getdefaultrgb(uint32_t *pal)
{
    uint32_t was[256];
    signed char ega[16];
    memcpy(was, G.pal, sizeof(was));
    memcpy(ega, G.egapal, sizeof(ega));
    i_palette();
    memcpy(pal, G.pal, sizeof(was));
    memcpy(G.pal, was, sizeof(was));
    memcpy(G.egapal, ega, sizeof(ega));
}
