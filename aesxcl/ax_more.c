/* AESXCL (A13): the VCL's everyday properties that change how a control of the AES's looks or behaves -- a panel's
 * bevels and border, a label's Layout, a button's picture, a check box on the right of its text ... -- each a number
 * kept with the control only once it is not the VCL's default (ax_more, ax_more_set), and the drawing of the AES's
 * own kinds that need it (else the AES draws them, ax_core.c).  By their names: ax_desc.c (ax_member_set).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"
#include "aesx_edit.h"

/* what each is while nobody has said it: 0 but these */
static int dflt(int which)
{
    switch (which) {
    case AM_LAYOUT: case AM_BORDER: case AM_MARGIN: case AM_AUTOCOMPLETE: case AM_AUTOSNAP: return -1;
    case AM_SHOWACCEL: case AM_BEVELWIDTH: case AM_SHOWCAPTION: case AM_NUMGLYPHS: case AM_AUTOSELECT:
    case AM_EXTSELECT: case AM_TICKSTYLE: case AM_THOUSANDS: case AM_ARROWKEYS: case AM_WRAPABLE: return 1;
    case AM_EDGES: return -1;
    case AM_FIXEDCOLOR: case AM_SHOWHINT: return -1;
    case AM_MARLEFT: case AM_MARTOP: case AM_MARRIGHT: case AM_MARBOTTOM: return 3;
    case AM_BORDERICONS: return 7;
    case AM_DRAGCURSOR: return AX_CRDRAG;
    case AM_GRIDLINE: return 1;
    case AM_GRIDBARS: return 3;
    case AM_LIVE: return 2;
    case AM_SPACING: return 4;
    }
    return 0;
}

int ax_more(const AxControl *c, int which)
{
    return c && c->more ? c->more->v[which] : dflt(which);
}

/* 1: it was another value */
int ax_more_put(AxControl *c, int which, int v)
{
    if (!c || ax_more(c, which) == v)
        return 0;
    if (!c->more) {
        c->more = calloc(1, sizeof(*c->more));
        for (int i = 0; i < AM_COUNT; i++)
            c->more->v[i] = dflt(i);
    }
    c->more->v[which] = v;
    return 1;
}

void ax_more_set(AxControl *c, int which, int v)
{
    if (!ax_more_put(c, which, v) || AX_NONVISUAL(c->kind))
        return;
    if (which == AM_SHOWACCEL)
        ax_caption_again(c);
    if (c->form->f)
        c->form->f->dirty = 1;              /* (its object may be another kind now: the tree again) */
    if (which >= AM_BEVELINNER && which <= AM_BORDER)       /* (its inside another: before it has a window too) */
        ax_realign(c);
    if ((which >= AM_TABPOS && which <= AM_TABWIDTH) || (which >= AM_WRAPABLE && which <= AM_LIST))    /* (its pages' or buttons' place) */
        ax_realign(c);
    if (which >= AM_WITHMARGINS && which <= AM_MARBOTTOM && c->parent)
        ax_realign(c->parent);
    if (which >= AM_MINW && which <= AM_MAXH) {     /* (it keeps to them at once) */
        int w = c->width, h = c->height;
        ax_constrain(c, &w, &h);
        if (w != c->width || h != c->height)
            ax_set_bounds(c, c->left, c->top, w, h);
    }
    if (which == AM_TRANSPARENT && c->kind == AX_IMAGE)
        ax_image_again(c);
    if (which == AM_ALIGNLEFT)
        ax_updown_place(c);
    if (which == AM_THOUSANDS && c->kind == AX_UPDOWN)
        ax_updown_show(c);
    if (which == AM_MINDATE || which == AM_MAXDATE)
        ax_date_limits(c);
    if (which == AM_CHARCASE)
        ax_case_fix(c);
    ax_changed(c);
}

/* CharCase: 1 upper, 2 lower.  Latin, Greek and Cyrillic letters, each as long in UTF-8 as its other */
static unsigned cased(unsigned u, int up)
{
    static const unsigned short odd[][2] = { { 0x3AC, 0x386 }, { 0x3AD, 0x388 }, { 0x3AE, 0x389 }, { 0x3AF, 0x38A },
        { 0x3CC, 0x38C }, { 0x3CD, 0x38E }, { 0x3CE, 0x38F }, { 0xFF, 0x178 } };
    if (u < 0x80)
        return up ? (u >= 'a' && u <= 'z' ? u - 32 : u) : (u >= 'A' && u <= 'Z' ? u + 32 : u);
    for (size_t i = 0; i < sizeof(odd) / sizeof(odd[0]); i++)
        if (u == odd[i][!up])
            return odd[i][up];
    if (up && u == 0x3C2)                   /* a last sigma */
        return 0x3A3;
    if (up ? (u >= 0xE0 && u <= 0xFE && u != 0xF7) || (u >= 0x3B1 && u <= 0x3CB) || (u >= 0x430 && u <= 0x44F)
           : (u >= 0xC0 && u <= 0xDE && u != 0xD7) || (u >= 0x391 && u <= 0x3AB) || (u >= 0x410 && u <= 0x42F))
        return up ? u - 32 : u + 32;
    if (up ? u >= 0x450 && u <= 0x45F : u >= 0x400 && u <= 0x40F)
        return up ? u - 80 : u + 80;
    if ((u >= 0x100 && u <= 0x137 && u != 0x130 && u != 0x131) || (u >= 0x14A && u <= 0x177))
        return up ? u & ~1u : u | 1u;       /* pairs: the capital the even one */
    if ((u >= 0x139 && u <= 0x148) || (u >= 0x179 && u <= 0x17E))
        return up ? (u - 1) | 1u : (u + 1) & ~1u;       /* ... the odd one */
    return u;
}

/* its text as its CharCase has it, the cursor where it is */
void ax_case_fix(AxControl *c)
{
    int cc = ax_more(c, AM_CHARCASE), n = 0;
    short o;
    char *s = cc ? ax_edit_chars(c) : NULL;
    if (!s)
        return;
    for (unsigned char *p = (unsigned char *)s; *p; p++) {
        unsigned u = *p, two = (u & 0xE0) == 0xC0 && (p[1] & 0xC0) == 0x80, v;
        if (two)
            u = (u & 31) << 6 | (p[1] & 63);
        else if (u >= 0x80)
            continue;
        if ((v = cased(u, cc == 1)) != u) {
            n++;
            if (two)
                p[0] = (unsigned char)(0xC0 | v >> 6), p[1] = (unsigned char)(0x80 | (v & 63));
            else
                *p = (unsigned char)v;
        }
        p += two;
    }
    OBJECT *t = n ? ax_edit_object(c, &o) : NULL;
    if (t) {
        long b, e, at;
        edit_x_get_select(t, o, &b, &e, &at);
        edit_x_set_text(t, o, NULL);
        edit_x_select(t, o, at == b ? e : b, at);
        ax_edit_seen(c);
    }
}

void ax_more_free(AxControl *c)
{
    free(c->more);
    c->more = NULL;
    ax_undo_drop(c);
}

/* ---- text: in the control's font, its lines wrapped or not, its shortcut underlined ---------------------------- */

#define LINES 256

struct lines {
    const char *s[LINES];
    int len[LINES], n, w, h;                /* w: the widest; h: a line's */
};

static int width_n(const AxControl *c, const char *s, int n)
{
    char b[1024];
    if (n >= (int)sizeof(b))
        n = sizeof(b) - 1;
    memcpy(b, s, (size_t)n);
    b[n] = 0;
    return ax_text_width_of(c, b);
}

/* s in lines: at its line ends, and between words where a line is wider than w (wrap) */
static void lines_of(const AxControl *c, const char *s, int w, int wrap, struct lines *l)
{
    l->n = 0, l->w = 0, l->h = ax_line_height_of(c);
    while (l->n < LINES) {
        int n = (int)strcspn(s, "\n"), end = n;
        if (wrap && width_n(c, s, n) > w) {
            int fit = 0;                    /* as many words as fit; one too long alone */
            for (int i = 1; i <= n; i++)
                if (i == n || s[i] == ' ') {
                    if (fit && width_n(c, s, i) > w)
                        break;
                    fit = i;
                }
            end = fit;
        }
        int shown = end;
        while (shown > 0 && s[shown - 1] == '\r')
            shown--;
        l->s[l->n] = s, l->len[l->n] = shown;
        int lw = width_n(c, s, shown);
        if (lw > l->w)
            l->w = lw;
        l->n++;
        if (end < n) {
            s += end;
            while (*s == ' ')
                s++;
        } else if (s[n])
            s += n + 1;
        else
            break;
    }
}

short ax_ink_of(const AxControl *c)
{
    if (!ax_effectively_enabled(c))
        return ax_pen(TC_MENU_DISABLED);
    return ax_font_color(c) != AX_CLNONE ? ax_rgb_pen(ax_font_color(c)) : ax_pen(TC_INK);
}

/* the lines in the box, just AX_TA*, layout 0 at its top, 1 in the middle, 2 at its bottom */
static void lines_draw(const AxControl *c, const struct lines *l, int x, int y, int w, int h, int just, int layout, short ink)
{
    short vh = ax_vh();
    int ty = layout == 1 ? y + (h - l->n * l->h) / 2 : layout == 2 ? y + h - l->n * l->h : y;
    const char *under = c->ul >= 0 ? c->shown + c->ul : NULL;
    const char *fam;
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    for (int i = 0; i < l->n; i++, ty += l->h) {
        char b[1024];
        int n = l->len[i] < (int)sizeof(b) ? l->len[i] : (int)sizeof(b) - 1;
        memcpy(b, l->s[i], (size_t)n);
        b[n] = 0;
        int lw = n ? ax_text_width_of(c, b) : 0;
        int tx = just == AX_TACENTER ? x + (w - lw) / 2 : just == AX_TARIGHTJUSTIFY ? x + w - lw : x;
        if (!n)
            continue;
        ax_font_on(c);
        vst_color(vh, ink);
        vswr_mode(vh, MD_TRANS);
        v_gtext(vh, (short)tx, (short)ty, b);
        vswr_mode(vh, MD_REPLACE);
        vst_font(vh, 1);
        vst_effects(vh, 0);
        if (sty & AX_FSSTRIKEOUT)
            ax_fill((short)tx, (short)(ty + l->h / 2), (short)lw, 1, ink);
        if (under && under >= l->s[i] && under < l->s[i] + n) {
            int k = 1;
            while (((unsigned char)under[k] & 0xC0) == 0x80)
                k++;
            int a = width_n(c, l->s[i], (int)(under - l->s[i]));
            ax_fill((short)(tx + a), (short)(ty + l->h - 2), (short)width_n(c, under, k), 1, ink);
        }
    }
}

/* text in the control's font within a box, its middle up and down: what it draws, ax_draw_text_in's with a font */
void ax_text_box(const AxControl *c, short x, short y, short w, short h, int just, int layout, int wrap, short ink)
{
    struct lines l;
    lines_of(c, c->shown ? c->shown : "", w, wrap, &l);
    lines_draw(c, &l, x, y, w, h, just, layout, ink);
}

/* its size: *w the room it has in, its widest line out */
void ax_text_box_size(const AxControl *c, int wrap, int *w, int *h)
{
    struct lines l;
    lines_of(c, c->shown ? c->shown : "", *w, wrap, &l);
    *w = l.w, *h = l.n * l.h;
}

/* a WordWrap label's height at its width (AutoSize) */
int ax_label_wrap_height(AxControl *c)
{
    int w = c->width, h;
    ax_text_box_size(c, c->word_wrap, &w, &h);
    return h;
}

static void label_draw(AxControl *c, short x, short y, short w, short h)
{
    if (c->own_back && c->back_color != AX_CLNONE && !ax_more(c, AM_TRANSPARENT))
        ax_fill(x, y, w, h, ax_rgb_pen(c->back_color));
    ax_text_box(c, x, y, w, h, c->alignment, ax_more(c, AM_LAYOUT), c->word_wrap, ax_ink_of(c));
}

/* a check box alone, in the middle of a place as large as it (a date picker's) */
void ax_check_mark(AxControl *c, int x, int y, int size, int on)
{
    short bw = 13, bh = 13;
    ax_look_size(AXP_CHECKBOX, 0, &bw, &bh);
    ax_part(AXP_CHECKBOX, (on ? AXS_SELECTED : 0) | (ax_effectively_enabled(c) ? 0 : AXS_DISABLED), (short)(x + (size - bw) / 2),
            (short)(y + (size - bh) / 2), bw, bh);
}

/* ---- drawn here, not by the AES ---------------------------------------------------------------------------------- */

/* its object is a G_USERDEF, drawn below */
int ax_more_drawn(const AxControl *c)
{
    if (ax_nat_blank(c))
        return 1;
    switch (c->kind) {
    case AX_LABEL:
        return c->word_wrap || (ax_more(c, AM_LAYOUT) >= 0 && !c->auto_size);
    case AX_PANEL:
        return !(c->cls && c->cls->draw) && c->more &&
               (ax_more(c, AM_BEVELINNER) || ax_more(c, AM_BEVELWIDTH) != 1 || ax_more(c, AM_BORDERWIDTH) ||
                ax_more(c, AM_BORDER) > 0 || ax_more(c, AM_LAYOUT) >= 0);
    case AX_BUTTON:
        return c->word_wrap || (c->images && c->image_index >= 0);
    case AX_CHECKBOX:
    case AX_RADIOBUTTON:
        return c->word_wrap || c->alignment == AX_TALEFTJUSTIFY;
    default:
        return 0;
    }
}

/* what of a panel's edge its children do not have */
int ax_panel_edge(const AxControl *c)
{
    int bw = ax_more(c, AM_BEVELWIDTH);
    return (ax_more(c, AM_BORDER) > 0 ? 1 : 0) + ax_more(c, AM_BORDERWIDTH) + (c->bevel_outer != AX_BVNONE ? bw : 0) +
           (ax_more(c, AM_BEVELINNER) != AX_BVNONE ? bw : 0);
}

static int bevel_draw(int style, int n, int *x, int *y, int *w, int *h)
{
    if (style == AX_BVNONE)
        return 0;
    if (style != AX_BVSPACE)
        for (int i = 0; i < n && *w > 2 * i && *h > 2 * i; i++)
            ax_edges_draw((short)(*x + i), (short)(*y + i), (short)(*w - 2 * i), (short)(*h - 2 * i), style == AX_BVLOWERED);
    *x += n, *y += n, *w -= 2 * n, *h -= 2 * n;
    return 1;
}

void ax_panel_draw(AxControl *c, int x, int y, int w, int h)
{
    int bw = ax_more(c, AM_BEVELWIDTH), layout = ax_more(c, AM_LAYOUT);
    ax_fill((short)x, (short)y, (short)w, (short)h, c->own_back && c->back_color != AX_CLNONE ? ax_rgb_pen(c->back_color) : ax_pen(TC_PAPER));
    if (ax_more(c, AM_BORDER) > 0) {
        ax_frame((short)x, (short)y, (short)w, (short)h, ax_pen(TC_DARK));
        x++, y++, w -= 2, h -= 2;
    }
    bevel_draw(c->bevel_outer, bw, &x, &y, &w, &h);
    int b = ax_more(c, AM_BORDERWIDTH);
    x += b, y += b, w -= 2 * b, h -= 2 * b;
    bevel_draw(ax_more(c, AM_BEVELINNER), bw, &x, &y, &w, &h);
    if (ax_more(c, AM_SHOWCAPTION) && w > 0 && h > 0)
        ax_text_box(c, (short)x, (short)y, (short)w, (short)h, c->alignment, layout < 0 ? 1 : layout, 0, ax_ink_of(c));
}

/* a push button with a picture of its Images at its left, its caption in what is left, wrapped or not */
static void push_draw(AxControl *c, int x, int y, int w, int h)
{
    struct ax_form *f = c->form->f;
    int dis = !ax_effectively_enabled(c), foc = ax_has_keys(c), iw = 0, ih = 0;
    int prs = f->tree && c->obj >= 0 && (f->tree[c->obj].ob_state & OS_SELECTED);
    AxControl *a = f->keys_off ? NULL : f->active;
    int ring = (c->is_default && !(a && (a->kind == AX_BUTTON || a->kind == AX_BITBTN) && a != c)) || foc;
    ax_part(AXP_PUSHBUTTON, (dis ? AXS_DISABLED : 0) | (prs ? AXS_PRESSED : 0) | (ax_is_hot(c) ? AXS_HOT : 0) |
                            (ring ? AXS_SELECTED : 0), (short)x, (short)y, (short)w, (short)h);
    int cap = c->shown && c->shown[0], off = prs ? 1 : 0;
    if (c->images && c->image_index >= 0)
        ax_images_size(c->images, &iw, &ih);
    if (iw)
        ax_images_draw(c->images, c->image_index, (short)((cap ? x + 5 : x + (w - iw) / 2) + off), (short)(y + (h - ih) / 2 + off), dis);
    int at = x + 4 + (iw ? iw + 3 : 0);
    if (cap)
        ax_text_box(c, (short)(at + off), (short)(y + off), (short)(x + w - 4 - at), (short)h, AX_TACENTER, 1, c->word_wrap, ax_ink_of(c));
    if (foc)
        ax_focus_rect((short)(x + 3), (short)(y + 3), (short)(w - 6), (short)(h - 6));
}

/* a check box's or a radio button's box is the AES's own, without a text, its caption on the other side or in lines */
static void check_draw(AxControl *c, int x, int y, int w, int h)
{
    OBJECT o;
    int lh = ax_line_height(), bw = 18, right = c->alignment == AX_TALEFTJUSTIFY;
    short cx, cy, cw, ch;
    struct lines l;
    memset(&o, 0, sizeof(o));
    o.ob_next = o.ob_head = o.ob_tail = -1;
    o.ob_type = G_BUTTON;
    o.ob_spec.free_string = "";
    o.ob_flags = (unsigned short)(OF_LASTOB | OF_SELECTABLE | (c->kind == AX_RADIOBUTTON ? OF_RBUTTON : 0));
    o.ob_state = (unsigned short)(OS_WHITEBAK | 0xFF00 | (ax_effectively_enabled(c) ? 0 : OS_DISABLED) |
                                  (c->checked == AX_CBCHECKED ? OS_SELECTED : c->checked == AX_CBGRAYED ? OS_SELECTED | OS_CROSSED : 0));
    o.ob_x = (short)(right ? x + w - bw + 4 : x), o.ob_y = (short)(y + (h - lh) / 2), o.ob_width = (short)bw, o.ob_height = (short)lh;
    ax_clip_get(&cx, &cy, &cw, &ch);
    objc_draw(&o, 0, 0, cx, cy, cw, ch);
    ax_clip_push(cx, cy, cw, ch);           /* (the AES has set its own) */
    int tx = right ? x : x + bw, tw = w - bw;
    lines_of(c, c->shown ? c->shown : "", tw, c->word_wrap, &l);
    lines_draw(c, &l, tx, y, tw, h, AX_TALEFTJUSTIFY, 1, ax_ink_of(c));
    if (ax_has_keys(c) && l.w > 0)
        ax_focus_rect((short)(tx - 1), (short)(y + (h - l.n * l.h) / 2), (short)(l.w + 2), (short)(l.n * l.h));
    ax_clip_pop();
}

int ax_more_draw(AxControl *c, short x, short y, short w, short h)
{
    if (!ax_more_drawn(c))
        return 0;
    switch (c->kind) {
    case AX_LABEL: label_draw(c, x, y, w, h); break;
    case AX_PANEL: ax_panel_draw(c, x, y, w, h); break;
    case AX_BUTTON: push_draw(c, x, y, w, h); break;
    default: check_draw(c, x, y, w, h); break;
    }
    return 1;
}

/* ---- Constraints (TSizeConstraints), OnCanResize, OnConstrainedResize ---------------------------------------- */

int ax_constrain(AxControl *c, int *w, int *h)
{
    int lim[4] = { ax_more(c, AM_MINW), ax_more(c, AM_MINH), ax_more(c, AM_MAXW), ax_more(c, AM_MAXH) };
    AxConstrainEvent fn = (AxConstrainEvent)c->ev[EV_CONSTRAIN].fn;
    if (fn && (*w != c->width || *h != c->height) && !fn(c, w, h, lim, c->ev[EV_CONSTRAIN].data)) {
        *w = c->width, *h = c->height;
        return 0;
    }
    if (lim[2] > 0 && *w > lim[2])
        *w = lim[2];
    if (lim[3] > 0 && *h > lim[3])
        *h = lim[3];
    if (*w < lim[0])
        *w = lim[0];
    if (*h < lim[1])
        *h = lim[1];
    return 1;
}

/* ---- ShowHint: its own, or its parent's; the program's for all (Application.ShowHint) ------------------------- */

static int g_hints = 1;

void ax_set_hints(int on) { g_hints = on != 0; }
int ax_hints(void) { return g_hints; }

int ax_shows_hint(const AxControl *c)
{
    for (; c; c = c->parent)
        if (ax_more(c, AM_SHOWHINT) >= 0)
            return ax_more(c, AM_SHOWHINT) != 0;
    return 1;
}
