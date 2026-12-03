/*
 * AES Everywhere
 * <graphics.h>: Turbo C's Borland Graphics Interface (BGI). Link with -lbgi (AESBuilder
 * does).
 *
 * initgraph opens a window the picture is drawn in -- VGA's 640 by 480 in sixteen
 * colours by default, or the mode asked for (EGA, CGA, and Free Pascal's D1bit..D8bit
 * with m320x200..m2048x1536) -- and getch and kbhit take its keys while it is open
 * (this header makes them the BGI's: include it after <conio.h>, or alone). The fonts
 * are built in: DEFAULT_FONT 8 by 8, the stroked ones Hershey's; no .BGI or .CHR files
 * are needed. setrgbpalette takes VGA's 0..63, as Turbo C's does.
 *
 * The drawing is GemX's BGI's (its BGI.SLB), and the functions are bgi_<name>: the
 * names here are inline functions over them.
 */

#ifndef GX_GRAPHICS_H
#define GX_GRAPHICS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum graphics_errors
{
    grOk = 0, grNoInitGraph = -1, grNotDetected = -2, grFileNotFound = -3, grInvalidDriver = -4,
    grNoLoadMem = -5, grNoScanMem = -6, grNoFloodMem = -7, grFontNotFound = -8, grNoFontMem = -9,
    grInvalidMode = -10, grError = -11, grIOerror = -12, grInvalidFont = -13, grInvalidFontNum = -14,
    grInvalidVersion = -18
};

enum graphics_drivers
{
    DETECT, CGA, MCGA, EGA, EGA64, EGAMONO, IBM8514, HERCMONO, ATT400, VGA, PC3270, CURRENT_DRIVER = -1,
    /* Free Pascal's: colours by depth */
    D1bit = 11, D2bit = 12, D4bit = 13, D6bit = 14, D8bit = 15
};

enum graphics_modes
{
    CGAC0 = 0, CGAC1 = 1, CGAC2 = 2, CGAC3 = 3, CGAHI = 4,
    MCGAC0 = 0, MCGAC1 = 1, MCGAC2 = 2, MCGAC3 = 3, MCGAMED = 4, MCGAHI = 5,
    EGALO = 0, EGAHI = 1, EGA64LO = 0, EGA64HI = 1, EGAMONOHI = 0, HERCMONOHI = 0,
    ATT400C0 = 0, ATT400C1 = 1, ATT400C2 = 2, ATT400C3 = 3, ATT400MED = 4, ATT400HI = 5,
    VGALO = 0, VGAMED = 1, VGAHI = 2, PC3270HI = 0, IBM8514LO = 0, IBM8514HI = 1,
    /* Free Pascal's: sizes, for D1bit..D8bit */
    detectMode = 30000, m320x200 = 30001, m320x256 = 30002, m320x400 = 30003, m512x384 = 30004,
    m640x200 = 30005, m640x256 = 30006, m640x350 = 30007, m640x400 = 30008, m640x480 = 30009,
    m800x600 = 30010, m832x624 = 30011, m1024x768 = 30012, m1280x1024 = 30013, m1600x1200 = 30014,
    m2048x1536 = 30015
};

#ifndef __COLORS
#define __COLORS
enum COLORS
{
    BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHTGRAY,
    DARKGRAY, LIGHTBLUE, LIGHTGREEN, LIGHTCYAN, LIGHTRED, LIGHTMAGENTA, YELLOW, WHITE
};
#endif

enum CGA_COLORS
{
    CGA_LIGHTGREEN = 1, CGA_LIGHTRED = 2, CGA_YELLOW = 3, CGA_LIGHTCYAN = 1, CGA_LIGHTMAGENTA = 2, CGA_WHITE = 3,
    CGA_GREEN = 1, CGA_RED = 2, CGA_BROWN = 3, CGA_CYAN = 1, CGA_MAGENTA = 2, CGA_LIGHTGRAY = 3
};

enum EGA_COLORS
{
    EGA_BLACK = 0, EGA_BLUE = 1, EGA_GREEN = 2, EGA_CYAN = 3, EGA_RED = 4, EGA_MAGENTA = 5, EGA_BROWN = 20,
    EGA_LIGHTGRAY = 7, EGA_DARKGRAY = 56, EGA_LIGHTBLUE = 57, EGA_LIGHTGREEN = 58, EGA_LIGHTCYAN = 59,
    EGA_LIGHTRED = 60, EGA_LIGHTMAGENTA = 61, EGA_YELLOW = 62, EGA_WHITE = 63
};

enum line_styles { SOLID_LINE = 0, DOTTED_LINE = 1, CENTER_LINE = 2, DASHED_LINE = 3, USERBIT_LINE = 4 };
enum line_widths { NORM_WIDTH = 1, THICK_WIDTH = 3 };
enum font_names
{
    DEFAULT_FONT = 0, TRIPLEX_FONT = 1, SMALL_FONT = 2, SANS_SERIF_FONT = 3, GOTHIC_FONT = 4, SCRIPT_FONT = 5,
    SIMPLEX_FONT = 6, TRIPLEX_SCR_FONT = 7, COMPLEX_FONT = 8, EUROPEAN_FONT = 9, BOLD_FONT = 10
};
#define HORIZ_DIR 0
#define VERT_DIR 1
#define USER_CHAR_SIZE 0
enum fill_patterns
{
    EMPTY_FILL, SOLID_FILL, LINE_FILL, LTSLASH_FILL, SLASH_FILL, BKSLASH_FILL, LTBKSLASH_FILL, HATCH_FILL,
    XHATCH_FILL, INTERLEAVE_FILL, WIDE_DOT_FILL, CLOSE_DOT_FILL, USER_FILL
};
enum putimage_ops { COPY_PUT, XOR_PUT, OR_PUT, AND_PUT, NOT_PUT };
enum text_just { LEFT_TEXT = 0, CENTER_TEXT = 1, RIGHT_TEXT = 2, BOTTOM_TEXT = 0, TOP_TEXT = 2 };

#define MAXCOLORS 15

struct palettetype
{
    unsigned char size;
    signed char colors[MAXCOLORS + 1];
};
struct linesettingstype
{
    int linestyle;
    unsigned upattern;
    int thickness;
};
struct textsettingstype
{
    int font, direction, charsize, horiz, vert;
};
struct fillsettingstype
{
    int pattern, color;
};
struct pointtype
{
    int x, y;
};
struct viewporttype
{
    int left, top, right, bottom;
    int clip;
};
struct arccoordstype
{
    int x, y;
    int xstart, ystart, xend, yend;
};

/* The BGI itself */
void bgi_arc(int x, int y, int stangle, int endangle, int radius);
void bgi_bar(int left, int top, int right, int bottom);
void bgi_bar3d(int left, int top, int right, int bottom, int depth, int topflag);
void bgi_circle(int x, int y, int radius);
void bgi_cleardevice(void);
void bgi_clearviewport(void);
void bgi_closegraph(void);
void bgi_detectgraph(int *graphdriver, int *graphmode);
void bgi_drawpoly(int numpoints, const int *polypoints);
void bgi_ellipse(int x, int y, int stangle, int endangle, int xradius, int yradius);
void bgi_fillellipse(int x, int y, int xradius, int yradius);
void bgi_fillpoly(int numpoints, const int *polypoints);
void bgi_floodfill(int x, int y, int border);
void bgi_getarccoords(struct arccoordstype *arccoords);
void bgi_getaspectratio(int *xasp, int *yasp);
int bgi_getbkcolor(void);
int bgi_getcolor(void);
struct palettetype *bgi_getdefaultpalette(void);
const char *bgi_getdrivername(void);
void bgi_getfillpattern(char *pattern);
void bgi_getfillsettings(struct fillsettingstype *fillinfo);
int bgi_getgraphmode(void);
void bgi_getimage(int left, int top, int right, int bottom, void *bitmap);
void bgi_getlinesettings(struct linesettingstype *lineinfo);
int bgi_getmaxcolor(void);
int bgi_getmaxmode(void);
int bgi_getmaxx(void);
int bgi_getmaxy(void);
const char *bgi_getmodename(int mode_number);
void bgi_getmoderange(int graphdriver, int *lomode, int *himode);
unsigned bgi_getpixel(int x, int y);
void bgi_getpalette(struct palettetype *palette);
int bgi_getpalettesize(void);
void bgi_gettextsettings(struct textsettingstype *texttypeinfo);
void bgi_getviewsettings(struct viewporttype *viewport);
int bgi_getx(void);
int bgi_gety(void);
void bgi_graphdefaults(void);
const char *bgi_grapherrormsg(int errorcode);
int bgi_graphresult(void);
unsigned bgi_imagesize(int left, int top, int right, int bottom);
void bgi_initgraph(int *graphdriver, int *graphmode, const char *pathtodriver);
int bgi_installuserdriver(const char *name, int (*detect)(void));
int bgi_installuserfont(const char *name);
void bgi_line(int x1, int y1, int x2, int y2);
void bgi_linerel(int dx, int dy);
void bgi_lineto(int x, int y);
void bgi_moverel(int dx, int dy);
void bgi_moveto(int x, int y);
void bgi_outtext(const char *textstring);
void bgi_outtextxy(int x, int y, const char *textstring);
void bgi_pieslice(int x, int y, int stangle, int endangle, int radius);
void bgi_putimage(int left, int top, const void *bitmap, int op);
void bgi_putpixel(int x, int y, int color);
void bgi_rectangle(int left, int top, int right, int bottom);
void bgi_restorecrtmode(void);
void bgi_sector(int x, int y, int stangle, int endangle, int xradius, int yradius);
void bgi_setactivepage(int page);
void bgi_setallpalette(const struct palettetype *palette);
void bgi_setaspectratio(int xasp, int yasp);
void bgi_setbkcolor(int color);
void bgi_setcolor(int color);
void bgi_setfillpattern(const char *upattern, int color);
void bgi_setfillstyle(int pattern, int color);
void bgi_setgraphmode(int mode);
void bgi_setlinestyle(int linestyle, unsigned upattern, int thickness);
void bgi_setpalette(int colornum, int color);
void bgi_setrgbpalette(int colornum, int red, int green, int blue); /* 0..255 each */
void bgi_settextjustify(int horiz, int vert);
void bgi_settextstyle(int font, int direction, int charsize);
void bgi_setusercharsize(int multx, int divx, int multy, int divy);
void bgi_setviewport(int left, int top, int right, int bottom, int clip);
void bgi_setvisualpage(int page);
void bgi_setwritemode(int mode);
int bgi_textheight(const char *textstring);
int bgi_textwidth(const char *textstring);
/* Free Pascal's */
void bgi_hline(int x1, int x2, int y);
void bgi_vline(int x, int y1, int y2);
void bgi_getrgbpalette(int colornum, int *red, int *green, int *blue); /* 0..255 each */
/* The window's keys and the mouse: getch, kbhit and delay, and the Pascal units' */
int bgi_getch(void);
int bgi_kbhit(void);
void bgi_delay(unsigned ms);
int bgi_isopen(void);

#if !defined(BGI_NO_NAMES)

static inline void arc(int x, int y, int stangle, int endangle, int radius) { bgi_arc(x, y, stangle, endangle, radius); }
static inline void bar(int left, int top, int right, int bottom) { bgi_bar(left, top, right, bottom); }
static inline void bar3d(int left, int top, int right, int bottom, int depth, int topflag) { bgi_bar3d(left, top, right, bottom, depth, topflag); }
static inline void circle(int x, int y, int radius) { bgi_circle(x, y, radius); }
static inline void cleardevice(void) { bgi_cleardevice(); }
static inline void clearviewport(void) { bgi_clearviewport(); }
static inline void closegraph(void) { bgi_closegraph(); }
static inline void detectgraph(int *graphdriver, int *graphmode) { bgi_detectgraph(graphdriver, graphmode); }
static inline void drawpoly(int numpoints, const int *polypoints) { bgi_drawpoly(numpoints, polypoints); }
static inline void ellipse(int x, int y, int stangle, int endangle, int xradius, int yradius) { bgi_ellipse(x, y, stangle, endangle, xradius, yradius); }
static inline void fillellipse(int x, int y, int xradius, int yradius) { bgi_fillellipse(x, y, xradius, yradius); }
static inline void fillpoly(int numpoints, const int *polypoints) { bgi_fillpoly(numpoints, polypoints); }
static inline void floodfill(int x, int y, int border) { bgi_floodfill(x, y, border); }
static inline void getarccoords(struct arccoordstype *arccoords) { bgi_getarccoords(arccoords); }
static inline void getaspectratio(int *xasp, int *yasp) { bgi_getaspectratio(xasp, yasp); }
static inline int getbkcolor(void) { return bgi_getbkcolor(); }
static inline int getcolor(void) { return bgi_getcolor(); }
static inline struct palettetype *getdefaultpalette(void) { return bgi_getdefaultpalette(); }
static inline char *getdrivername(void) { return (char *)bgi_getdrivername(); }
static inline void getfillpattern(char *pattern) { bgi_getfillpattern(pattern); }
static inline void getfillsettings(struct fillsettingstype *fillinfo) { bgi_getfillsettings(fillinfo); }
static inline int getgraphmode(void) { return bgi_getgraphmode(); }
static inline void getimage(int left, int top, int right, int bottom, void *bitmap) { bgi_getimage(left, top, right, bottom, bitmap); }
static inline void getlinesettings(struct linesettingstype *lineinfo) { bgi_getlinesettings(lineinfo); }
static inline int getmaxcolor(void) { return bgi_getmaxcolor(); }
static inline int getmaxmode(void) { return bgi_getmaxmode(); }
static inline int getmaxx(void) { return bgi_getmaxx(); }
static inline int getmaxy(void) { return bgi_getmaxy(); }
static inline char *getmodename(int mode_number) { return (char *)bgi_getmodename(mode_number); }
static inline void getmoderange(int graphdriver, int *lomode, int *himode) { bgi_getmoderange(graphdriver, lomode, himode); }
static inline unsigned getpixel(int x, int y) { return bgi_getpixel(x, y); }
static inline void getpalette(struct palettetype *palette) { bgi_getpalette(palette); }
static inline int getpalettesize(void) { return bgi_getpalettesize(); }
static inline void gettextsettings(struct textsettingstype *texttypeinfo) { bgi_gettextsettings(texttypeinfo); }
static inline void getviewsettings(struct viewporttype *viewport) { bgi_getviewsettings(viewport); }
static inline int getx(void) { return bgi_getx(); }
static inline int gety(void) { return bgi_gety(); }
static inline void graphdefaults(void) { bgi_graphdefaults(); }
static inline char *grapherrormsg(int errorcode) { return (char *)bgi_grapherrormsg(errorcode); }
static inline int graphresult(void) { return bgi_graphresult(); }
static inline unsigned imagesize(int left, int top, int right, int bottom) { return bgi_imagesize(left, top, right, bottom); }
static inline void initgraph(int *graphdriver, int *graphmode, const char *pathtodriver) { bgi_initgraph(graphdriver, graphmode, pathtodriver); }
static inline int installuserdriver(const char *name, int (*detect)(void)) { return bgi_installuserdriver(name, detect); }
static inline int installuserfont(const char *name) { return bgi_installuserfont(name); }
static inline void line(int x1, int y1, int x2, int y2) { bgi_line(x1, y1, x2, y2); }
static inline void linerel(int dx, int dy) { bgi_linerel(dx, dy); }
static inline void lineto(int x, int y) { bgi_lineto(x, y); }
static inline void moverel(int dx, int dy) { bgi_moverel(dx, dy); }
static inline void moveto(int x, int y) { bgi_moveto(x, y); }
static inline void outtext(const char *textstring) { bgi_outtext(textstring); }
static inline void outtextxy(int x, int y, const char *textstring) { bgi_outtextxy(x, y, textstring); }
static inline void pieslice(int x, int y, int stangle, int endangle, int radius) { bgi_pieslice(x, y, stangle, endangle, radius); }
static inline void putimage(int left, int top, const void *bitmap, int op) { bgi_putimage(left, top, bitmap, op); }
static inline void putpixel(int x, int y, int color) { bgi_putpixel(x, y, color); }
static inline void rectangle(int left, int top, int right, int bottom) { bgi_rectangle(left, top, right, bottom); }
static inline int registerbgidriver(void (*driver)(void)) { (void)driver; return VGA; }
static inline int registerbgifont(void (*font)(void)) { (void)font; return 1; }
static inline void restorecrtmode(void) { bgi_restorecrtmode(); }
static inline void sector(int x, int y, int stangle, int endangle, int xradius, int yradius) { bgi_sector(x, y, stangle, endangle, xradius, yradius); }
static inline void setactivepage(int page) { bgi_setactivepage(page); }
static inline void setallpalette(const struct palettetype *palette) { bgi_setallpalette(palette); }
static inline void setaspectratio(int xasp, int yasp) { bgi_setaspectratio(xasp, yasp); }
static inline void setbkcolor(int color) { bgi_setbkcolor(color); }
static inline void setcolor(int color) { bgi_setcolor(color); }
static inline void setfillpattern(const char *upattern, int color) { bgi_setfillpattern(upattern, color); }
static inline void setfillstyle(int pattern, int color) { bgi_setfillstyle(pattern, color); }
static inline unsigned setgraphbufsize(unsigned bufsize) { (void)bufsize; return 4096; }
static inline void setgraphmode(int mode) { bgi_setgraphmode(mode); }
static inline void setlinestyle(int linestyle, unsigned upattern, int thickness) { bgi_setlinestyle(linestyle, upattern, thickness); }
static inline void setpalette(int colornum, int color) { bgi_setpalette(colornum, color); }
static inline void setrgbpalette(int colornum, int red, int green, int blue) { bgi_setrgbpalette(colornum, (red & 63) * 255 / 63, (green & 63) * 255 / 63, (blue & 63) * 255 / 63); }
static inline void settextjustify(int horiz, int vert) { bgi_settextjustify(horiz, vert); }
static inline void settextstyle(int font, int direction, int charsize) { bgi_settextstyle(font, direction, charsize); }
static inline void setusercharsize(int multx, int divx, int multy, int divy) { bgi_setusercharsize(multx, divx, multy, divy); }
static inline void setviewport(int left, int top, int right, int bottom, int clip) { bgi_setviewport(left, top, right, bottom, clip); }
static inline void setvisualpage(int page) { bgi_setvisualpage(page); }
static inline void setwritemode(int mode) { bgi_setwritemode(mode); }
static inline int textheight(const char *textstring) { return bgi_textheight(textstring); }
static inline int textwidth(const char *textstring) { return bgi_textwidth(textstring); }
static inline void delay(unsigned ms) { bgi_delay(ms); }

/* getch and kbhit: the window's keys while it is open (<conio.h> first, so that its
   own are declared before the names change) */
#if defined(_WIN32)
#include <conio.h>
#endif
#define getch bgi_getch
#define kbhit bgi_kbhit

#endif

#define COPY_PUT_MODE 0
#define XOR_PUT_MODE 1

#ifdef __cplusplus
}
#endif

#endif
