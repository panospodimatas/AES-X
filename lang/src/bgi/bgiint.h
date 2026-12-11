/*
 * AES-X
 * bgiint.h: what bgi.c (the drawing) and bgiwin.c (the window, the keys, the tests)
 * share
 */

#ifndef BGIINT_H
#define BGIINT_H

#define BGI_NO_NAMES
#include "graphics.h"

typedef struct
{
    int open, result;
    int driver, mode;
    int w, h, ncolors;                 /* ncolors: 2, 4, 16, 64 or 256 */
    uint8_t *page[2], *pix;            /* w * h colour indices; pix the active page */
    int active, visual;
    uint32_t pal[256];                 /* index -> 0xRRGGBB */
    signed char egapal[16];            /* setpalette's colours, getpalette's */
    int color, bkcolor, wmode;         /* wmode: COPY_PUT or XOR_PUT */
    int cpx, cpy;                      /* the current position, viewport-relative */
    struct viewporttype vp;
    struct linesettingstype ls;
    struct fillsettingstype fs;
    uint8_t upattern[8];
    struct textsettingstype ts;
    int multx, divx, multy, divy;
    struct arccoordstype arc;
    int xasp, yasp;
    volatile unsigned gen;             /* the picture's changes: the window shows a new one */
    volatile int closing;              /* the window's close box: the program ends */
    int hidden;                        /* restorecrtmode */
} BGIState;

extern BGIState bgi_g;

/* bgiwin.c */
int bgi_win_test(void);                /* a test (NPCON_TEST): no window, frames to its file */
int bgi_win_open(void);                /* the window, bgi_g.w by bgi_g.h; 0 none */
void bgi_win_close(void);
void bgi_win_hide(int hide);
void bgi_win_changed(void);            /* the picture changed: GemX's window shows it now and then (its one thread) */
uint32_t bgi_win_key(int wait);        /* a key as npcon's (DOS code | shift << 16 | 3 << 24); 0 none */
uint32_t bgi_win_peekkey(void);
int bgi_win_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int take);
void bgi_win_mousestate(int32_t *x, int32_t *y, int32_t *buttons);
void bgi_win_frame(void);              /* a test's frame: its checksum to the file, a PNG */
void bgi_quit(void);                   /* the window was closed: the program ends */

/* Pascal's Graph unit's (rtl/graph.pas) */
void bgi_drawpoly16(int n, const int16_t *p);
void bgi_fillpoly16(int n, const int16_t *p);
void bgi_getdefaultrgb(uint32_t *pal);
void bgi_set_onclose(void (*fn)(void));
uint32_t bgi_con_key(int32_t wait);
uint32_t bgi_con_peekkey(void);
int32_t bgi_con_mouse(int32_t *x, int32_t *y, int32_t *buttons, int32_t *action, int32_t take);
int32_t bgi_con_mousestate(int32_t *x, int32_t *y, int32_t *buttons);
int32_t bgi_con_dump(void);

#endif
