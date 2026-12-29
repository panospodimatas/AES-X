/* AESXCL on Atari TOS (A12): what GemX's AES library gives AESXCL beyond GEM's calls, over the Atari's own AES
 * (XaAES under FreeMiNT, by gemlib's trap) and VDI (EmuTOS's):
 *  - the program's VDI workstation (a virtual one, on the AES's), the screen's size;
 *  - objc_draw and objc_change (tos/include/aes.h's): for the while of the call a tree's G_EDIT objects are
 *    G_USERDEFs whose drawing is GemX's editor's (editdraw.c), and its UTF-8 strings the Atari's characters --
 *    then the tree is as it was, so AESXCL never sees either;
 *  - a tree drawn through a window's rectangles (the editor's), what is under a pop-up kept and put back;
 *  - GemX's editor's calls (edit_*) on its edit.c, as GemX's aes.c makes them by its AES's numbers;
 *  - window titles in the Atari's characters (the AES keeps the pointer: a buffer of each window's own);
 *  - the theme's source (none: GemX's own default theme, theme.c's), GemX's ot_* calls.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <osbind.h>
#include <mint/mintbind.h>
#include <support.h>
#include "aes_int.h"
#include "aes_obfont.h"

int (*aes_obfont_hook)(void *tree, short obj, struct aes_obfont *f);

/* ---- the VDI workstation ------------------------------------------------------------------------------- */

static short g_vh = -1, g_scr_w = 640, g_scr_h = 480, g_planes = 4;

short aes_screen_handle(void)
{
    if (g_vh > 0)
        return g_vh;
    short wc, hc, wb, hb, in[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2 }, out[57];
    short h = graf_handle(&wc, &hc, &wb, &hb);
    v_opnvwk(in, &h, out);
    if (h <= 0)
        return -1;
    g_vh = h;
    g_scr_w = (short)(out[0] + 1), g_scr_h = (short)(out[1] + 1);
    vq_extnd(h, 1, out);
    g_planes = out[4];
    tos_vdi_open(h);
    look_pens(h);                           /* (the theme's colours: its pens, 200 up, kept by vdi_tos.c) */
    return g_vh;
}

int aes_screen_width(void)
{
    aes_screen_handle();
    return g_scr_w;
}

int aes_screen_height(void)
{
    aes_screen_handle();
    return g_scr_h;
}

short aes_server(short op, const short *in, int nin, const void *data, int ndata)
{
    (void)data, (void)ndata;
    if (op == 51 && nin >= 4)               /* FMD_FINISH: the place drawn again by whoever is under it */
        return form_dial(FMD_FINISH, 0, 0, 0, 0, in[0], in[1], in[2], in[3]);
    return 0;
}

short aes_objc_offset(OBJECT *t, short obj, short *x, short *y)
{
    return objc_offset(t, obj, x, y);
}

/* ---- objc_draw: the editor's objects and the strings, for the while ------------------------------------- */

static short g_clip[4];                     /* the clip of the drawing going on (objc_draw's, a USERDEF's) */

void aes_objc_clip(short *x, short *y, short *w, short *h)
{
    *x = g_clip[0], *y = g_clip[1], *w = g_clip[2], *h = g_clip[3];
}

static short __CDECL edit_userdef(PARMBLK *pb)
{
    OBJECT *t = pb->pb_tree;
    short obj = pb->pb_obj;
    OBSPEC was = t[obj].ob_spec;
    unsigned short type = t[obj].ob_type;
    short keep[4] = { g_clip[0], g_clip[1], g_clip[2], g_clip[3] };
    t[obj].ob_type = (unsigned short)((type & 0xFF00) | G_EDIT);
    t[obj].ob_spec.index = pb->pb_parm;
    g_clip[0] = pb->pb_xc, g_clip[1] = pb->pb_yc, g_clip[2] = pb->pb_wc, g_clip[3] = pb->pb_hc;
    aes_edit_draw(t, obj, (short)pb->pb_x, (short)pb->pb_y, (short)pb->pb_w, (short)pb->pb_h);
    memcpy(g_clip, keep, sizeof(g_clip));
    t[obj].ob_type = type;
    t[obj].ob_spec = was;
    return 0;
}

/* a string or text in a font or colour of its own (aes_obfont_hook's: a label's Font) -- XaAES draws its system
 * font only: drawn here instead, as GemX's AES draws it, by the VDI (its size: tos_vst_point's) */
struct fonted {
    unsigned short type;
    OBSPEC spec;
    struct aes_obfont f;
};

short tos_rgb_pen(int r, int g, int b);
void look_pens(short vh);

/* a pen, else a colour's nearest pen, else NONE */
static short pen_of(short pen, long rgb, short none)
{
    return pen >= 0 ? pen : rgb >= 0 ? tos_rgb_pen((int)(rgb >> 16 & 255), (int)(rgb >> 8 & 255), (int)(rgb & 255)) : none;
}

static short __CDECL font_userdef(PARMBLK *pb)
{
    struct fonted *d = (struct fonted *)pb->pb_parm;
    const char *text = d->type == G_STRING ? d->spec.free_string : d->spec.tedinfo ? d->spec.tedinfo->te_ptext : "";
    short just = d->type == G_STRING || !d->spec.tedinfo ? 0 : d->spec.tedinfo->te_just;
    short vh = aes_screen_handle();
    short clip[4] = { (short)pb->pb_xc, (short)pb->pb_yc, (short)(pb->pb_xc + pb->pb_wc - 1),
                      (short)(pb->pb_yc + pb->pb_hc - 1) };
    short cw, ch, bw, bh, ha, va, ext[8];
    vs_clip(vh, 1, clip);
    if (d->f.back >= 0 || d->f.back_rgb >= 0) {
        short r[4] = { (short)pb->pb_x, (short)pb->pb_y, (short)(pb->pb_x + pb->pb_w - 1),
                       (short)(pb->pb_y + pb->pb_h - 1) };
        vsf_color(vh, pen_of(d->f.back, d->f.back_rgb, WHITE));
        vsf_interior(vh, FIS_SOLID);
        vsf_perimeter(vh, 0);
        vswr_mode(vh, MD_REPLACE);
        v_bar(vh, r);
    }
    vst_font(vh, d->f.font > 0 ? d->f.font : 1);
    vst_point(vh, d->f.points > 0 ? d->f.points : 10, &cw, &ch, &bw, &bh);
    vst_effects(vh, (short)(d->f.effects | ((pb->pb_currstate & OS_DISABLED) ? 2 : 0)));
    vst_alignment(vh, 0, 5, &ha, &va);
    vst_color(vh, pen_of(d->f.ink, d->f.ink_rgb, BLACK));
    vswr_mode(vh, MD_TRANS);
    vqt_extent(vh, (char *)text, ext);
    short tw = (short)(ext[2] - ext[0]), th = (short)(ext[5] - ext[1]);
    short x = (short)(just == 1 ? pb->pb_x + pb->pb_w - tw : just == 2 ? pb->pb_x + (pb->pb_w - tw) / 2 : pb->pb_x);
    v_gtext(vh, x, (short)(pb->pb_y + (pb->pb_h - th) / 2), text);
    vst_effects(vh, 0);
    vst_font(vh, 1);
    vs_clip(vh, 0, clip);
    return pb->pb_currstate & ~OS_DISABLED;
}

#define SWAP_MAX    512
struct swap {
    void **where;                           /* a pointer in the tree (ob_spec, te_ptext ...) */
    void *was;
    unsigned short *type, oldtype;          /* (G_EDIT's) */
};
static struct swap g_swap[SWAP_MAX];
static USERBLK g_ub[SWAP_MAX];
static struct fonted g_fonted[SWAP_MAX];
static int g_nswap, g_nub, g_depth;
static char g_arena[16384];
static int g_arena_used;

static int non_ascii(const char *s)
{
    for (; s && *s; s++)
        if ((unsigned char)*s >= 0x80)
            return 1;
    return 0;
}

static void swap_ptr(void **where, void *now)
{
    if (g_nswap >= SWAP_MAX)
        return;
    g_swap[g_nswap].where = where, g_swap[g_nswap].was = *where, g_swap[g_nswap].type = NULL;
    g_nswap++;
    *where = now;
}

static void swap_text(char **where)
{
    if (!*where || !non_ascii(*where))
        return;
    int room = (int)sizeof(g_arena) - g_arena_used;
    int n = (int)strlen(*where) + 1;
    if (n > room)
        return;
    char *to = g_arena + g_arena_used;
    tos_atari_text(*where, to, n);
    g_arena_used += (int)strlen(to) + 1;
    swap_ptr((void **)where, to);
}

/* the object's own font or colours (aes_obfont_hook's), 1 if it has any */
static int fonted(OBJECT *t, short obj, struct fonted *d)
{
    struct aes_obfont f = AES_OBFONT_NONE;
    if (!aes_obfont_hook(t, obj, &f))
        return 0;
    if (f.font <= 0 && f.points <= 0 && !f.effects && f.ink < 0 && f.ink_rgb < 0 && f.back < 0 && f.back_rgb < 0)
        return 0;
    d->f = f;
    return 1;
}

/* the tree made ready for the AES: from its root to its last object */
static void prepare(OBJECT *t)
{
    if (!t)
        return;
    for (int i = 0; i < 4096; i++) {
        OBJECT *o = &t[i];
        unsigned type = o->ob_type & 0xFF;
        if (o->ob_flags & OF_INDIRECT) {
            /* (an indirect ob_spec: left as it is) */
        } else if (type == G_EDIT && g_nub < SWAP_MAX && g_nswap < SWAP_MAX) {
            USERBLK *ub = &g_ub[g_nub++];
            ub->ub_code = edit_userdef;
            ub->ub_parm = o->ob_spec.index;
            g_swap[g_nswap].type = &o->ob_type, g_swap[g_nswap].oldtype = o->ob_type;
            g_swap[g_nswap].where = (void **)&o->ob_spec.userblk, g_swap[g_nswap].was = o->ob_spec.userblk;
            g_nswap++;
            o->ob_type = (unsigned short)((o->ob_type & 0xFF00) | G_USERDEF);
            o->ob_spec.userblk = ub;
        } else if ((type == G_STRING || type == G_TEXT) && aes_obfont_hook && g_nub < SWAP_MAX &&
                   g_nswap < SWAP_MAX && fonted(t, (short)i, &g_fonted[g_nub])) {
            struct fonted *d = &g_fonted[g_nub];
            USERBLK *ub = &g_ub[g_nub++];
            d->type = (unsigned short)type, d->spec = o->ob_spec;
            ub->ub_code = font_userdef;
            ub->ub_parm = (long)d;
            g_swap[g_nswap].type = &o->ob_type, g_swap[g_nswap].oldtype = o->ob_type;
            g_swap[g_nswap].where = (void **)&o->ob_spec.userblk, g_swap[g_nswap].was = o->ob_spec.userblk;
            g_nswap++;
            o->ob_type = (unsigned short)((o->ob_type & 0xFF00) | G_USERDEF);
            o->ob_spec.userblk = ub;
        } else if (type == G_STRING || type == G_BUTTON || type == G_TITLE) {
            swap_text(&o->ob_spec.free_string);
        } else if (type == G_TEXT || type == G_BOXTEXT || type == G_FTEXT || type == G_FBOXTEXT) {
            if (o->ob_spec.tedinfo) {
                swap_text(&o->ob_spec.tedinfo->te_ptext);
                swap_text(&o->ob_spec.tedinfo->te_ptmplt);
            }
        }
        if (o->ob_flags & OF_LASTOB)
            break;
    }
}

static void restore(int nswap, int nub, int arena)
{
    while (g_nswap > nswap) {
        struct swap *s = &g_swap[--g_nswap];
        *s->where = s->was;
        if (s->type)
            *s->type = s->oldtype;
    }
    g_nub = nub, g_arena_used = arena;
}

/* a drawing begun and ended: its tree made ready -- each tree once, a control's own (a memo's editor, a combo box's)
 * drawn within its form's too */
struct drawing { OBJECT *t; int nswap, nub, arena; };
static struct drawing g_drawing[16];

static void begin(OBJECT *t)
{
    int k = g_depth++;
    if (k >= 16)
        return;
    g_drawing[k] = (struct drawing){ t, g_nswap, g_nub, g_arena_used };
    for (int i = 0; i < k; i++)
        if (g_drawing[i].t == t)
            return;
    prepare(t);
}

static void done(void)
{
    int k = --g_depth;
    if (k < 16)
        restore(g_drawing[k].nswap, g_drawing[k].nub, g_drawing[k].arena);
}

static int cut(short *r, const short *by);

/* A G_USERDEF is drawn here, by the program, not by the AES's objc_draw: an AES calls it on a small stack of its own
 * (EmuTOS's: AESXCL's drawing went past its end, into the AES's data), and with the AES called again from there (a
 * combo box's objc_draw, a surface's) a single TOS's AES uses that stack from its top again.  */
static void draw_userdef(OBJECT *t, short i, short x, short y, const short *clip)
{
    USERBLK *ub = t[i].ob_spec.userblk;
    PARMBLK pb;
    if (!ub || !ub->ub_code)
        return;
    memset(&pb, 0, sizeof(pb));
    pb.pb_tree = t, pb.pb_obj = i;
    pb.pb_prevstate = pb.pb_currstate = (short)t[i].ob_state;
    pb.pb_x = x, pb.pb_y = y, pb.pb_w = t[i].ob_width, pb.pb_h = t[i].ob_height;
    pb.pb_xc = clip[0], pb.pb_yc = clip[1], pb.pb_wc = clip[2], pb.pb_hc = clip[3];
    pb.pb_parm = ub->ub_parm;
    short vh = aes_screen_handle();
    short c[4] = { clip[0], clip[1], (short)(clip[0] + clip[2] - 1), (short)(clip[1] + clip[3] - 1) };
    vs_clip(vh, 1, c);                      /* (as GemX's objc_draw has it when it calls one: an edit field's frame) */
    short left = ub->ub_code(&pb);          /* (the states it leaves to the AES: only OS_SELECTED is used) */
    if (left & OS_SELECTED) {
        short r[4] = { x, y, (short)(x + t[i].ob_width - 1), (short)(y + t[i].ob_height - 1) };
        vs_clip(vh, 1, c);
        vswr_mode(vh, MD_XOR);
        vsf_color(vh, BLACK);
        vsf_interior(vh, FIS_SOLID);
        vsf_perimeter(vh, 0);
        v_bar(vh, r);
        vswr_mode(vh, MD_REPLACE);
    }
    vs_clip(vh, 0, c);
}

/* what I's subtree, DEPTH levels, has that the AES does not draw itself: a G_USERDEF (above), or objects more than
 * 6 levels down (EmuTOS's objc_draw has room for 8 levels, and does not look) */
#define AES_LEVELS  6
static int not_the_aes(OBJECT *t, short i, int depth, int level)
{
    if ((t[i].ob_type & 0xFF) == G_USERDEF || level > AES_LEVELS)
        return 1;
    if (depth > 0)
        for (short c = t[i].ob_head; c >= 0 && c != i; c = t[c].ob_next)
            if (!(t[c].ob_flags & OF_HIDETREE) && not_the_aes(t, c, depth - 1, level + 1))
                return 1;
    return 0;
}

/* children within their parent's box, as GemX's AES and AES-X's on Windows draw them (the Atari's AESes draw a child
 * wherever it is: a designer's form, wider than its page, over the panes beside): I's subtree, DEPTH levels, has each
 * object within its parent's box */
static int fits(OBJECT *t, short i, int depth)
{
    if (depth <= 0)
        return 1;
    for (short c = t[i].ob_head; c >= 0 && c != i; c = t[c].ob_next) {
        if (t[c].ob_flags & OF_HIDETREE)
            continue;
        if (t[c].ob_x < 0 || t[c].ob_y < 0 || t[c].ob_x + t[c].ob_width > t[i].ob_width ||
            t[c].ob_y + t[c].ob_height > t[i].ob_height || !fits(t, c, depth - 1))
            return 0;
    }
    return 1;
}

/* I (at X, Y) and DEPTH levels of its children in CLIP (x, y, w, h): a subtree that fits in one of the AES's draws,
 * else I alone and each child in what of CLIP is I's box */
static short draw_clipped(OBJECT *t, short i, int depth, short x, short y, const short *clip)
{
    if (t[i].ob_flags & OF_HIDETREE)
        return 1;
    short keep[4];
    memcpy(keep, g_clip, sizeof(keep));
    memcpy(g_clip, clip, sizeof(g_clip));
    int whole = fits(t, i, depth) && !not_the_aes(t, i, depth, 0);
    short head = t[i].ob_head, tail = t[i].ob_tail, r;
    if ((t[i].ob_type & 0xFF) == G_USERDEF) {
        short in[4] = { x, y, t[i].ob_width, t[i].ob_height };
        r = 1;
        if (cut(in, clip)) {
            graf_mouse(M_OFF, NULL);
            draw_userdef(t, i, x, y, in);
            graf_mouse(M_ON, NULL);
        }
        memcpy(g_clip, keep, sizeof(g_clip));
        goto kids;
    }
    if (!whole || depth <= 0)               /* I alone: its children let go of for the while (XaAES's depth 0 draws
                                             * them too: a level more than asked, each depth) */
        t[i].ob_head = t[i].ob_tail = NIL;
    r = mt_objc_draw(t, i, whole ? (short)depth : 0, clip[0], clip[1], clip[2], clip[3], aes_global);
    t[i].ob_head = head, t[i].ob_tail = tail;
    memcpy(g_clip, keep, sizeof(g_clip));
    if (whole)
        return r;
kids:;
    if (depth <= 0)
        return r;
    short in[4] = { x, y, t[i].ob_width, t[i].ob_height };
    if (!cut(in, clip))
        return r;
    for (short c = t[i].ob_head; c >= 0 && c != i; c = t[c].ob_next)
        draw_clipped(t, c, depth - 1, (short)(x + t[c].ob_x), (short)(y + t[c].ob_y), in);
    return r;
}

short tos_objc_draw(OBJECT *t, short start, short depth, short x, short y, short w, short h)
{
    begin(t);
    short ox, oy, clip[4] = { x, y, w, h };
    mt_objc_offset(t, start, &ox, &oy, aes_global);
    short r = draw_clipped(t, start, depth, ox, oy, clip);
    done();
    return r;
}

short tos_objc_change(OBJECT *t, short obj, short resvd, short x, short y, short w, short h, short state,
                      short redraw)
{
    if (!redraw)
        return mt_objc_change(t, obj, resvd, x, y, w, h, state, 0, aes_global);
    begin(t);
    short r;
    if (not_the_aes(t, obj, 8, 0)) {         /* (the state, then the object drawn here: above) */
        short ox, oy, clip[4] = { x, y, w, h };
        t[obj].ob_state = (unsigned short)state;
        mt_objc_offset(t, obj, &ox, &oy, aes_global);
        r = draw_clipped(t, obj, 8, ox, oy, clip);
    } else {
        r = mt_objc_change(t, obj, resvd, x, y, w, h, state, redraw, aes_global);
    }
    done();
    return r;
}

/* ---- a tree drawn through a window's rectangles (MagiC's objc_wdraw, the editor's) ---------------------- */

static short g_window;

void aes_objc_window(short whandle)
{
    g_window = whandle;
}

static int cut(short *r, const short *by)
{
    short x0 = r[0] > by[0] ? r[0] : by[0], y0 = r[1] > by[1] ? r[1] : by[1];
    short x1 = (short)(r[0] + r[2] < by[0] + by[2] ? r[0] + r[2] : by[0] + by[2]);
    short y1 = (short)(r[1] + r[3] < by[1] + by[3] ? r[1] + r[3] : by[1] + by[3]);
    if (x1 <= x0 || y1 <= y0)
        return 0;
    r[0] = x0, r[1] = y0, r[2] = (short)(x1 - x0), r[3] = (short)(y1 - y0);
    return 1;
}

short aes_objc_draw(OBJECT *t, short start, short depth, short x, short y, short w, short h)
{
    if (g_window <= 0)
        return tos_objc_draw(t, start, depth, x, y, w, h);
    short area[4] = { x, y, w, h }, scr[4] = { 0, 0, (short)aes_screen_width(), (short)aes_screen_height() };
    if (!cut(area, scr))
        return 1;
    wind_update(BEG_UPDATE);
    graf_mouse(M_OFF, NULL);
    short r[4];
    wind_get(g_window, WF_FIRSTXYWH, &r[0], &r[1], &r[2], &r[3]);
    while (r[2] > 0 && r[3] > 0) {
        if (cut(r, area))
            tos_objc_draw(t, start, depth, r[0], r[1], r[2], r[3]);
        wind_get(g_window, WF_NEXTXYWH, &r[0], &r[1], &r[2], &r[3]);
    }
    graf_mouse(M_ON, NULL);
    wind_update(END_UPDATE);
    return 1;
}

/* ---- what is under a pop-up, kept ------------------------------------------------------------------------ */

/* what is on the screen at a place, kept in K; and back (tos/menu_tos.c's boxes, one over another; the AES library's
 * own last one) */
void tos_keep(struct tos_kept *k, short x, short y, short w, short h)
{
    short vh = aes_screen_handle();
    memset(k, 0, sizeof(*k));
    /* (what is on the screen of it: a copy past the screen's end is past the memory's, on an ST a bus error) */
    if (x < 0)
        w += x, x = 0;
    if (y < 0)
        h += y, y = 0;
    if (x + w > aes_screen_width())
        w = (short)(aes_screen_width() - x);
    if (y + h > aes_screen_height())
        h = (short)(aes_screen_height() - y);
    if (vh <= 0 || w <= 0 || h <= 0)
        return;
    short words = (short)((w + 15) / 16);
    k->m.fd_addr = malloc((size_t)words * 2 * (size_t)h * (size_t)g_planes);
    if (!k->m.fd_addr)
        return;
    k->m.fd_w = (short)(words * 16), k->m.fd_h = h, k->m.fd_wdwidth = words, k->m.fd_nplanes = g_planes;
    MFDB scr;
    memset(&scr, 0, sizeof(scr));
    short p[8] = { x, y, (short)(x + w - 1), (short)(y + h - 1), 0, 0, (short)(w - 1), (short)(h - 1) };
    graf_mouse(M_OFF, NULL);
    vro_cpyfm(vh, S_ONLY, p, &scr, &k->m);
    graf_mouse(M_ON, NULL);
    k->x = x, k->y = y, k->w = w, k->h = h;
}

void tos_keep_back(struct tos_kept *k)
{
    short vh = aes_screen_handle();
    if (vh <= 0 || !k->m.fd_addr)
        return;
    MFDB scr;
    memset(&scr, 0, sizeof(scr));
    short x = k->x, y = k->y, w = k->w, h = k->h;
    short p[8] = { 0, 0, (short)(w - 1), (short)(h - 1), x, y, (short)(x + w - 1), (short)(y + h - 1) };
    short clip[4] = { 0, 0, (short)(aes_screen_width() - 1), (short)(aes_screen_height() - 1) };
    vs_clip(vh, 0, clip);
    graf_mouse(M_OFF, NULL);
    vro_cpyfm(vh, S_ONLY, p, &k->m, &scr);
    graf_mouse(M_ON, NULL);
    free(k->m.fd_addr);
    memset(k, 0, sizeof(*k));
}

static struct tos_kept g_kept;

void aes_screen_keep(short x, short y, short w, short h)
{
    free(g_kept.m.fd_addr);
    tos_keep(&g_kept, x, y, w, h);
}

void aes_screen_back(void)
{
    tos_keep_back(&g_kept);
}

/* ---- the AES's files ---------------------------------------------------------------------------------------- */

extern int __mint;                          /* (MiNTLib's: 0 without FreeMiNT) */

short tos_rsrc_load(const char *name)
{
    char dos[512];
    if (__mint || _unx2dos(name, dos, sizeof(dos)))
        return mt_rsrc_load(name, aes_global);
    return mt_rsrc_load(dos, aes_global);
}

/* (a tree past the file's last: EmuTOS gives an address of nothing for it, XaAES 0) */
short tos_rsrc_gaddr(short type, short index, void *addr)
{
    const RSHDR *h = *(const RSHDR **)&aes_global[7];
    if (type == R_TREE && !__mint && h && (index < 0 || index >= h->rsh_ntree)) {
        *(void **)addr = NULL;
        return 0;
    }
    return mt_rsrc_gaddr(type, index, addr, aes_global);
}

/* the scrap folder.  Without MiNT it may be a name alone (EmuTOS's, X:\CLIPBRD of the drive it started from: made here),
 * or none (C:\CLIPBRD then, else A:'s, told to the AES as Atari's guide has it) */
short tos_scrp_read(char *path)
{
    path[0] = 0;
    short r = mt_scrp_read(path, aes_global);
    if (__mint)
        return r;
    int set = r && path[0];
    if (!set)
        strcpy(path, Dsetdrv(Dgetdrv()) & 4 ? "C:\\CLIPBRD" : "A:\\CLIPBRD");
    size_t n = strlen(path);
    if (n > 3 && path[n - 1] == '\\')
        path[--n] = 0;
    Dcreate(path);
    if (n > 3)
        strcat(path, "\\");
    if (!set)
        mt_scrp_write(path, aes_global);
    return 1;
}

/* ---- GemX's editor's calls (as GemX's aes.c makes them, by its AES's numbers 210..217) --------------------- */

XEDITINFO *edit_create(void) { return aes_edit_create(); }
short edit_open(OBJECT *tree, short obj) { return aes_edit_open(tree, obj); }
void edit_close(OBJECT *tree, short obj) { aes_edit_close(tree, obj); }
void edit_delete(XEDITINFO *editinfo) { aes_edit_delete(editinfo); }
short edit_cursor(OBJECT *tree, short obj, short whdl, short show) { return aes_edit_cursor(tree, obj, whdl, show); }

short edit_evnt(OBJECT *tree, short obj, short whdl, EVNT *events, long *errcode)
{
    long err = 0;
    short r = aes_edit_evnt(tree, obj, whdl, events, &err);
    if (errcode)
        *errcode = err;
    return r;
}

static short edit_get(short sub, OBJECT *tree, short obj, void *a, void *b, void *c, void *d)
{
    return aes_edit_get(sub, tree, obj, a, b, c, d, NULL, NULL);
}

short edit_get_buf(OBJECT *tree, short obj, char **buffer, long *buflen, long *txtlen)
{
    return edit_get(0, tree, obj, buffer, buflen, txtlen, NULL);
}
short edit_get_format(OBJECT *tree, short obj, short *tabwidth, short *autowrap)
{
    return edit_get(1, tree, obj, tabwidth, autowrap, NULL, NULL);
}
short edit_get_colour(OBJECT *tree, short obj, short *tcolour, short *bcolour)
{
    return edit_get(2, tree, obj, tcolour, bcolour, NULL, NULL);
}
short edit_get_font(OBJECT *tree, short obj, short *fontID, short *fontH, short *fontPix, short *mono)
{
    return edit_get(3, tree, obj, fontID, fontH, fontPix, mono);
}
short edit_get_cursor(OBJECT *tree, short obj, char **cursorpos)
{
    return edit_get(4, tree, obj, cursorpos, NULL, NULL, NULL);
}
short edit_get_dirty(OBJECT *tree, short obj) { return edit_get(7, tree, obj, NULL, NULL, NULL, NULL); }
void edit_get_sel(OBJECT *tree, short obj, char **bsel, char **esel) { edit_get(8, tree, obj, bsel, esel, NULL, NULL); }

void edit_get_scrollinfo(OBJECT *tree, short obj, long *nlines, long *yscroll, short *yvis, short *yval,
                         short *ncols, short *xscroll, short *xvis)
{
    edit_get(9, tree, obj, nlines, yscroll, yvis, NULL);
    if (yval)
        *yval = 0;
    if (ncols)
        *ncols = 0;
    if (xscroll)
        *xscroll = 0;
    if (xvis)
        *xvis = 0;
}

static void edit_set(short sub, OBJECT *tree, short obj, long v, void *p, short a, short b, short c)
{
    aes_edit_set(sub, tree, obj, v, p, NULL, a, b, c);
}

void edit_set_buf(OBJECT *tree, short obj, char *buffer, long buflen)
{
    edit_set(0, tree, obj, buflen, buffer, 0, 0, 0);
}
void edit_set_format(OBJECT *tree, short obj, short tabwidth, short autowrap)
{
    edit_set(1, tree, obj, 0, NULL, tabwidth, autowrap, 0);
}
void edit_set_colour(OBJECT *tree, short obj, short tcolour, short bcolour)
{
    edit_set(2, tree, obj, 0, NULL, tcolour, bcolour, 0);
}
void edit_set_font(OBJECT *tree, short obj, short fontID, short fontH, short fontPix, short mono)
{
    edit_set(3, tree, obj, fontID, NULL, fontH, fontPix, mono);
}
void edit_set_cursor(OBJECT *tree, short obj, char *cursorpos) { edit_set(4, tree, obj, 0, cursorpos, 0, 0, 0); }
void edit_set_dirty(OBJECT *tree, short obj, short dirty) { edit_set(7, tree, obj, dirty, NULL, 0, 0, 0); }

void edit_get_pos(OBJECT *tree, short obj, short *xscroll, long *yscroll, char **cyscroll, char **cursorpos,
                  short *cx, short *cy)
{
    aes_edit_get(5, tree, obj, xscroll, yscroll, cyscroll, cursorpos, cx, cy);
}

void edit_set_pos(OBJECT *tree, short obj, short xscroll, long yscroll, char *cyscroll, char *cursorpos, short cx,
                  short cy)
{
    aes_edit_set(5, tree, obj, yscroll, cyscroll, cursorpos, xscroll, cx, cy);
}

short edit_resized(OBJECT *tree, short obj, short *oldrh, short *newrh)
{
    return aes_edit_set(6, tree, obj, 0, oldrh, newrh, 0, 0, 0);
}

short edit_scroll(OBJECT *tree, short obj, short whdl, long yscroll, short xscroll)
{
    return aes_edit_set(9, tree, obj, yscroll, NULL, NULL, whdl, xscroll, 0);
}

/* ---- window titles: the Atari's characters, a buffer each (the AES keeps the pointer) ---------------------- */

#define TITLES  64
static struct { short w, kind; char s[128]; } g_title[TITLES];

short tos_wind_set_str(short w, short kind, const char *s)
{
    if ((kind == WF_NAME || kind == WF_INFO) && s && non_ascii(s)) {
        int k, free_k = -1;
        for (k = 0; k < TITLES; k++) {
            if (g_title[k].w == w && g_title[k].kind == kind)
                break;
            if (free_k < 0 && g_title[k].w <= 0)
                free_k = k;
        }
        if (k == TITLES)
            k = free_k >= 0 ? free_k : 0;
        g_title[k].w = w, g_title[k].kind = kind;
        tos_atari_text(s, g_title[k].s, (int)sizeof(g_title[k].s));
        s = g_title[k].s;
    }
    return mt_wind_set_str(w, kind, s, aes_global);
}

/* ---- the theme's source, GemX's ot_* --------------------------------------------------------------------- */

const char *look_source(char *accent, unsigned n)
{
    if (accent && n)
        accent[0] = 0;
    return NULL;                            /* GemX's own default theme (theme.c's theme_get) */
}

short ot_color_do(const char *title, short flags, short *pen, long *rgb, const long *extra, short nextra,
                  short npens)
{
    (void)title, (void)flags, (void)pen, (void)rgb, (void)extra, (void)nextra, (void)npens;
    int tos_inject_answer(void);
    return tos_inject_answer() == 1;        /* (no colour selector on the Atari's AES: a test's OK keeps it) */
}

unsigned tos_atari_unicode(unsigned char c);

/* a test's typed characters the Atari's set has not (inject_tos.c's type:): their keys' characters, in order */
static struct { short key; unsigned u; } g_typed[64];
static int g_typed_h, g_typed_n;

void tos_key_unicode(short key, unsigned u)
{
    if (g_typed_n < 64)
        g_typed[(g_typed_h + g_typed_n++) % 64].key = key, g_typed[(g_typed_h + g_typed_n - 1) % 64].u = u;
}

long ot_key_char(short key)
{
    if (g_typed_n && g_typed[g_typed_h].key == key) {
        unsigned u = g_typed[g_typed_h].u;
        g_typed_h = (g_typed_h + 1) % 64, g_typed_n--;
        return (long)u;
    }
    unsigned char c = (unsigned char)(key & 0xFF);
    if (c < 0x20 && c != '\t' && c != '\r' && c != 8 && c != 27)
        return 0;
    return (long)tos_atari_unicode(c);
}

/* spike\hello.c's picture of the screen (Windows's): none here (tos\hatari\autorun.c's shot instead) */
int aesw_png(const char *path)
{
    (void)path;
    return 0;
}

/* AESXCL's own malloc, calloc and realloc (ax_int.h): an Atari's memory does run out, and a control without its few
 * bytes is a crash.  Said, and the program ended; a large one's NULL is its caller's to see (a picture, a text) */
static void *needed(void *p, size_t n)
{
    static int said;
    if (p || !n || n >= 16384 || said)
        return p;
    said = 1;
    fputs("AESXCL: not enough memory\n", stderr);
    if (aes_global[0]) {                    /* (the AES is there, appl_init done) */
        mt_form_alert(1, "[3][Not enough memory|for this program.][ End ]", aes_global);
        if (!__mint)                        /* (TOS's own AES leaves an ended program's windows there) */
            mt_wind_new(aes_global);
        mt_appl_exit(aes_global);
    }
    _exit(1);
}

/* AX_EDIT_ROOM, AX_MEMO_ROOM: an eighth of them where the program began with less than 3 MB free (a 4 MB ST) */
static long most_free(void)
{
    long st = Malloc(-1), tt = __mint ? Mxalloc(-1, 1) : 0;     /* (TT RAM: MiNT's, and a TT's) */
    return tt > st ? tt : st;
}

long ax_tos_room(long n)
{
    static int little = -1;
    if (little < 0)
        little = most_free() < 3L * 1024 * 1024;
    return little ? n / 8 : n;
}

void *ax_tos_malloc(size_t n) { return needed(malloc(n), n); }
void *ax_tos_calloc(size_t n, size_t each) { return needed(calloc(n, each), n * each); }
void *ax_tos_realloc(void *p, size_t n) { return needed(realloc(p, n), n); }

/* the program's stack (MiNTLib's crt0 reads it; a program may have its own: long _stksize = ...): AESXCL's forms keep big buffers on it -- MiNTLib's own 8 KB is
 * not enough, and going past it is a bus error (MiNT's memory protection) */
__attribute__((weak)) long _stksize = 256L * 1024;

extern int gx_tos_names;                    /* (names_tos.c, in every program with AESXCL) */
int *ax_tos_uses_names = &gx_tos_names;

/* AXTRACE=1: where the program's text is (a crash's PC, Hatari's log, made an address in the program's map) */
#include <mint/basepage.h>
__attribute__((constructor)) static void trace_base(void)
{
    if (getenv("AXTRACE"))
        fprintf(stderr, "AESTOS: text at %p\n", (void *)_base->p_tbase);
}
