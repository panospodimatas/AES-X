/* AESXCL on Atari TOS (A12): <aes.h> as AESXCL knows it from GemX, made of gemlib's <gem.h> and <gemx.h> -- the
 * Atari's own AES (XaAES under FreeMiNT) by its trap -- and what GemX adds, which tos/ax_tos.c has:
 *  - the editor object (G_EDIT, edit_*, edit_x_*): GemX's own, compiled into the program (its edit.c, editdraw.c),
 *    as an AES without it (XaAES, TOS's) has none; gemlib's edit_* (MagiC's, by the trap) put aside;
 *  - objc_draw and objc_change through tos_objc_draw: a tree's G_EDIT objects drawn as G_USERDEFs for the while;
 *  - GemX's messages (AP_THEME, AP_LANG), its colour selector and its key's character (ot_*).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef AESXCL_TOS_AES_H
#define AESXCL_TOS_AES_H

#include <stdint.h>
#include <time.h>
#ifndef TIME_UTC             /* (C11's, MiNTLib has not: clock_gettime's) */
#define TIME_UTC 1
static inline int timespec_get(struct timespec *ts, int base)
{
    return clock_gettime(CLOCK_REALTIME, ts) ? 0 : base;
}
#endif
#define XEDITINFO gemlib_XEDITINFO
#include <gem.h>
#include <gemx.h>
#undef XEDITINFO

#undef edit_create
#undef edit_open
#undef edit_close
#undef edit_delete
#undef edit_cursor
#undef edit_evnt
#undef edit_get_buf
#undef edit_get_format
#undef edit_get_colour
#undef edit_get_font
#undef edit_get_cursor
#undef edit_get_dirty
#undef edit_get_sel
#undef edit_get_scrollinfo
#undef edit_set_buf
#undef edit_set_format
#undef edit_set_colour
#undef edit_set_font
#undef edit_set_cursor
#undef edit_set_dirty
#undef edit_get_pos
#undef edit_set_pos
#undef edit_resized
#undef edit_scroll

/* MagiC's editor object, GemX's (gem/lib/aes/edit.c) */
typedef struct _xeditinfo XEDITINFO;
#ifndef EDIT_ERANGE
#define EDIT_ERANGE     -64L
#endif
XEDITINFO *edit_create(void);
short edit_open(OBJECT *tree, short obj);
void edit_close(OBJECT *tree, short obj);
void edit_delete(XEDITINFO *editinfo);
short edit_cursor(OBJECT *tree, short obj, short whdl, short show);
short edit_evnt(OBJECT *tree, short obj, short whdl, EVNT *events, long *errcode);
short edit_get_buf(OBJECT *tree, short obj, char **buffer, long *buflen, long *txtlen);
short edit_get_format(OBJECT *tree, short obj, short *tabwidth, short *autowrap);
short edit_get_colour(OBJECT *tree, short obj, short *tcolour, short *bcolour);
short edit_get_font(OBJECT *tree, short obj, short *fontID, short *fontH, short *fontPix, short *mono);
short edit_get_cursor(OBJECT *tree, short obj, char **cursorpos);
short edit_get_dirty(OBJECT *tree, short obj);
void edit_get_sel(OBJECT *tree, short obj, char **bsel, char **esel);
void edit_get_scrollinfo(OBJECT *tree, short obj, long *nlines, long *yscroll, short *yvis, short *yval,
                         short *ncols, short *xscroll, short *xvis);
void edit_set_buf(OBJECT *tree, short obj, char *buffer, long buflen);
void edit_set_format(OBJECT *tree, short obj, short tabwidth, short autowrap);
void edit_set_colour(OBJECT *tree, short obj, short tcolour, short bcolour);
void edit_set_font(OBJECT *tree, short obj, short fontID, short fontH, short fontPix, short mono);
void edit_set_cursor(OBJECT *tree, short obj, char *cursorpos);
void edit_set_dirty(OBJECT *tree, short obj, short dirty);
void edit_get_pos(OBJECT *tree, short obj, short *xscroll, long *yscroll, char **cyscroll, char **cursorpos,
                  short *cx, short *cy);
void edit_set_pos(OBJECT *tree, short obj, short xscroll, long yscroll, char *cyscroll, char *cursorpos, short cx,
                  short cy);
short edit_resized(OBJECT *tree, short obj, short *oldrh, short *newrh);
short edit_scroll(OBJECT *tree, short obj, short whdl, long yscroll, short xscroll);

/* a tree drawn with its G_EDIT objects (tos/ax_tos.c) */
short tos_objc_draw(OBJECT *t, short start, short depth, short x, short y, short w, short h);
short tos_objc_change(OBJECT *t, short obj, short resvd, short x, short y, short w, short h, short state,
                      short redraw);
#undef objc_draw
#define objc_draw(a, b, c, d, e, f, g)          tos_objc_draw(a, b, c, d, e, f, g)
#undef objc_change
#define objc_change(a, b, c, d, e, f, g, h, i)  tos_objc_change(a, b, c, d, e, f, g, h, i)
/* a window's title and information line in the Atari's characters (a buffer kept for each) */
short tos_wind_set_str(short w, short kind, const char *s);
#undef wind_set_str
#define wind_set_str(a, b, c)                   tos_wind_set_str(a, b, c)

/* the AES's file names without MiNT (ax_tos.c): its resource files', the scrap folder (made if none was set) */
short tos_rsrc_load(const char *name);
short tos_rsrc_gaddr(short type, short index, void *addr);
short tos_scrp_read(char *path);
#undef rsrc_load
#define rsrc_load(a)                            tos_rsrc_load(a)
#undef rsrc_gaddr
#define rsrc_gaddr(a, b, c)                     tos_rsrc_gaddr(a, b, c)
#undef scrp_read
#define scrp_read(a)                            tos_scrp_read(a)

/* calls Atari's AES has only from a version on (tos/menu_tos.c): an older TOS ends a program that asks for one */
short tos_objc_sysvar(short mode, short which, short in1, short in2, short *out1, short *out2);
short tos_menu_attach(short mode, OBJECT *tree, short item, MENU *menu);
short tos_graf_mouse(short form, const MFORM *mf);
short tos_scrp_clear(void);
#undef objc_sysvar
#define objc_sysvar(a, b, c, d, e, f)           tos_objc_sysvar(a, b, c, d, e, f)
#undef menu_attach
#define menu_attach(a, b, c, d)                 tos_menu_attach(a, b, c, d)
#undef graf_mouse
#define graf_mouse(a, b)                        tos_graf_mouse(a, b)
#undef scrp_clear
#define scrp_clear()                            tos_scrp_clear()

/* GemX's messages (never sent here) and menu_bar's words */
#ifndef AP_THEME
#define AP_THEME        0x4154
#endif
#ifndef AP_INPUT
#define AP_INPUT        0x4149
#endif
#ifndef AP_LANG
#define AP_LANG         0x414C
#endif
#ifndef MENU_HIDE
#define MENU_HIDE       0
#define MENU_SHOW       1
#endif

/* a test's input (AESW_INJECT) played in the program: the calls that wait for input, inject_tos.c's */
short tos_evnt_multi(short type, short clicks, short mask, short state, short m1f, short m1x, short m1y, short m1w,
                     short m1h, short m2f, short m2x, short m2y, short m2w, short m2h, short *msg,
                     unsigned long timer, short *mx, short *my, short *mb, short *ks, short *key, short *nclk);
short tos_graf_mkstate(short *mx, short *my, short *mb, short *ks);
short tos_form_alert(short def, const char *text);
short tos_fsel_exinput(char *path, char *file, short *button, const char *title);
short tos_menu_popup(MENU *m, short x, short y, MENU *chosen);
short tos_menu_bar(OBJECT *tree, short mode);
short tos_form_do(OBJECT *tree, short start);
#ifndef TOS_INJECT_SELF
#undef evnt_multi
#define evnt_multi(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v) \
    tos_evnt_multi(a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p, q, r, s, t, u, v)
#undef graf_mkstate
#define graf_mkstate(a, b, c, d)                tos_graf_mkstate(a, b, c, d)
#undef form_alert
#define form_alert(a, b)                        tos_form_alert(a, b)
#undef fsel_exinput
#define fsel_exinput(a, b, c, d)                tos_fsel_exinput(a, b, c, d)
#undef menu_popup
#define menu_popup(a, b, c, d)                  tos_menu_popup(a, b, c, d)
#undef menu_bar
#define menu_bar(a, b)                          tos_menu_bar(a, b)
#undef form_do
#define form_do(a, b)                           tos_form_do(a, b)
#endif
#ifndef WM_WHEEL
#define WM_WHEEL        345                     /* (XaAES's) */
#endif

/* GemX's colour selector (none here: 0) and the character of the key evnt_multi gave last (the keyboard's tables) */
short ot_color_do(const char *title, short flags, short *pen, long *rgb, const long *extra, short nextra,
                  short npens);
long ot_key_char(short key);

#endif
