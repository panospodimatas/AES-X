/* AESXCL: the components' descriptors on AESXCL -- NappBuilder's table (ncomp/ncdesc.c, the one source of truth
 * for the designer, nform, NappBasic and NappPascal) made real: every component of it made by its class name
 * (Delphi's, VB6's or the .nform word), and its members reached by name, as NappPascal's and NappBasic's programs
 * reach them.
 *
 * Most classes are AESXCL's own kinds.  The others are made of them (a variant, AxControl.variant):
 *   TDropDownList          a combo box, csDropDownList
 *   TCheckBox3             a check box with AllowGrayed
 *   TMaskEdit              an edit field and its mask (ClipText, IsComplete)
 *   TRichEdit              a memo (its styles kept: A6's rich text)
 *   TStaticText            a panel, sunken, its caption on the left
 *   THLine, TVLine         a bevel's line
 *   TWebBrowser            a sunken panel that names its URL (a web view: A6)
 *   TLayout, TScrollBox    panels (the scroll box sunken)
 *   TPictureBox            a paint box that keeps what the program draws on it (VB6's PSet, Line, Circle, Print)
 *   TShape, TLine          AESXCL's own (ax_shape_class, line_class, here)
 *   TRadioGroup            a group box and a radio button for each of its items
 *   TLabeledEdit           an edit field and its label above it
 *   TValueListEditor       a string grid of two columns, Key and Value
 *   TDriveComboBox, TDirectoryListBox, TFileListBox   a combo box and list boxes the file system fills (ax_fs.c)
 *   TSelectDirectoryDialog an open dialog that chooses a folder (the system's own)
 *
 * A member's value is an AxValue: text, a Boolean, an integer or a real.  Colours are TColor integers (0x00BBGGRR,
 * Delphi's and VB6's), or "#RRGGBB"; lists are their lines, '\n' between them; an enumeration is its index in the
 * table's words, or a word (the table's, or Delphi's: taCenter, stCircle, bsRaised...).
 *
 * A member the table has that nothing shows yet (a hint, a font, a colour of a panel: A6) is kept and given back:
 * AX_MEMBER_KEPT says so, and the coverage report counts it apart.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "look.h"
#include "ncomp/ncomp.h"
#include "ax_print.h"

int ax_fs_match(const char *mask, const char *name);
char *ax_fs_list(const char *dir, int dirs, const char *mask, int hidden, int system);
char *ax_fs_drives(void);
void ax_fs_cwd(char *out, int room);
int ax_fs_is_dir(const char *path);

#ifdef _WIN32
#define SEP '\\'
#else
#define SEP '/'
#endif

static int ieq(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++)
        ;
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

/* ---- the kept values ---------------------------------------------------------------------------------------- */

static struct ax_kept *kept_find(const AxControl *c, const char *name)
{
    for (struct ax_kept *k = c->kept; k; k = k->next)
        if (ieq(k->name, name))
            return k;
    return NULL;
}

static void kept_set(AxControl *c, const char *name, const char *value)
{
    struct ax_kept *k = kept_find(c, name);
    if (!k) {
        k = calloc(1, sizeof(*k));
        k->name = ax_strdup(name);
        k->next = c->kept;
        c->kept = k;
    }
    free(k->value);
    k->value = ax_strdup(value ? value : "");
}

static const char *kept_get(const AxControl *c, const char *name)
{
    struct ax_kept *k = kept_find(c, name);
    return k ? k->value : NULL;
}

static const char *kept_or(const AxControl *c, const char *name, const char *dflt)
{
    const char *v = kept_get(c, name);
    return v ? v : dflt;
}

void ax_kept_free(AxControl *c)
{
    ax_layout_free(c);                      /* (a grid layout's cells: ax_layout.c) */
    for (struct ax_kept *k = c->kept, *n; k; k = n) {
        n = k->next;
        free(k->name), free(k->value), free(k);
    }
    c->kept = NULL;
}

/* ---- values ------------------------------------------------------------------------------------------------- */

static char g_tmp[64];

static long long v_int(const AxValue *v)
{
    switch (v->type) {
    case AXV_REAL: return (long long)(v->r < 0 ? v->r - 0.5 : v->r + 0.5);
    case AXV_STR:
        if (!v->s)
            return 0;
        if (ieq(v->s, "true"))
            return 1;
        if (v->s[0] == '#')
            return strtoll(v->s + 1, NULL, 16);
        return strtoll(v->s, NULL, 0);
    default: return v->i;
    }
}

static double v_real(const AxValue *v)
{
    return v->type == AXV_REAL ? v->r : v->type == AXV_STR && v->s ? strtod(v->s, NULL) : (double)v->i;
}

static int v_bool(const AxValue *v)
{
    if (v->type == AXV_STR)
        return v->s && (ieq(v->s, "true") || ieq(v->s, "yes") || ieq(v->s, "1") || ieq(v->s, "-1"));
    return v_int(v) != 0;
}

static const char *v_str(const AxValue *v)
{
    switch (v->type) {
    case AXV_STR: return v->s ? v->s : "";
    case AXV_BOOL: return v->i ? "True" : "False";
    case AXV_REAL: snprintf(g_tmp, sizeof(g_tmp), "%g", v->r); return g_tmp;
    case AXV_INT: snprintf(g_tmp, sizeof(g_tmp), "%lld", v->i); return g_tmp;
    default: return "";
    }
}

static uint32_t swap_rb(uint32_t x)
{
    return (x & 0xFF00) | (x & 0xFF) << 16 | (x >> 16 & 0xFF);
}

/* a colour: 0xRRGGBB, or a system colour (AX_CLSYSTEM) */
/* Delphi's colour names: their TColor (0x00BBGGRR; the system's 0xFF0000nn); -1 not one */
static long long cl_name(const char *s)
{
    static const struct { const char *n; uint32_t c; } names[] = {
        { "clBlack", 0x000000 }, { "clMaroon", 0x000080 }, { "clGreen", 0x008000 }, { "clOlive", 0x008080 },
        { "clNavy", 0x800000 }, { "clPurple", 0x800080 }, { "clTeal", 0x808000 }, { "clGray", 0x808080 },
        { "clSilver", 0xC0C0C0 }, { "clRed", 0x0000FF }, { "clLime", 0x00FF00 }, { "clYellow", 0x00FFFF },
        { "clBlue", 0xFF0000 }, { "clFuchsia", 0xFF00FF }, { "clAqua", 0xFFFF00 }, { "clWhite", 0xFFFFFF },
        { "clMoneyGreen", 0xC0DCC0 }, { "clSkyBlue", 0xF0CAA6 }, { "clCream", 0xF0FBFF }, { "clMedGray", 0xA4A0A0 },
        { "clScrollBar", 0xFF000000 }, { "clBackground", 0xFF000001 }, { "clActiveCaption", 0xFF000002 },
        { "clInactiveCaption", 0xFF000003 }, { "clMenu", 0xFF000004 }, { "clWindow", 0xFF000005 },
        { "clWindowFrame", 0xFF000006 }, { "clMenuText", 0xFF000007 }, { "clWindowText", 0xFF000008 },
        { "clCaptionText", 0xFF000009 }, { "clHighlight", 0xFF00000D }, { "clHighlightText", 0xFF00000E },
        { "clBtnFace", 0xFF00000F }, { "clBtnShadow", 0xFF000010 }, { "clGrayText", 0xFF000011 },
        { "clBtnText", 0xFF000012 }, { "clBtnHighlight", 0xFF000014 }, { "clInfoText", 0xFF000017 },
        { "clInfoBk", 0xFF000018 } };
    for (size_t i = 0; s && i < sizeof(names) / sizeof(names[0]); i++)
        if (ieq(s, names[i].n))
            return (long long)(int32_t)names[i].c;
    return -1;
}

static uint32_t v_color(const AxValue *v)
{
    if (v->type == AXV_STR && v->s && v->s[0] == '#')
        return (uint32_t)strtoul(v->s + 1, NULL, 16) & 0xFFFFFF;
    long long t = v->type == AXV_STR && v->s && !strncmp(v->s, "cl", 2) && cl_name(v->s) != -1 ? cl_name(v->s) : v_int(v);
    if (t < 0 || (t & 0xFF000000)) {          /* VB6's system colours (&H800000xx) and Delphi's (clBtnFace...): */
        switch (t & 0xFF) {                   /* Windows's COLOR_ numbers as AESXCL's (A6b); the others kept */
        case 5: return AX_CLWINDOW;
        case 8: return AX_CLWINDOWTEXT;
        case 15: return AX_CLBTNFACE;
        case 13: return AX_CLHIGHLIGHT;
        case 26: return AX_CLHOTLIGHT;
        case 16: return AX_CLBTNSHADOW;
        case 20: return AX_CLBTNHIGHLIGHT;
        case 17: return AX_CLGRAYTEXT;
        default: return AX_CLSYSTEM | 0x80 | (uint32_t)(t & 0x7F);    /* (drawn as the button face) */
        }
    }
    return swap_rb((uint32_t)t);
}

/* not a colour: a number past 0xFFFFFF that is no system colour (VB6's &H800000xx, Delphi's negative clBtnFace...) */
static int bad_color(const AxValue *v)
{
    if (v->type == AXV_STR && v->s && v->s[0] == '#')
        return 0;
    long long t = v_int(v);
    long long sys = t < 0 ? t + 0x100000000LL : t;
    return t > 0xFFFFFF && !(sys >= 0x80000000LL && sys <= 0x800000FFLL);
}

/* an enumeration's index: a number, or a word of values, or Delphi's (taCenter: "center") */
static int v_enum(const AxValue *v, const char *values)
{
    if (v->type != AXV_STR)
        return (int)v_int(v);
    const char *s = v->s ? v->s : "";
    int i = ncomp_enum_index(values, s);
    if (i >= 0)
        return i;
    const char *p = s;                      /* Delphi's prefix: lower case letters before the first capital */
    while (*p && islower((unsigned char)*p))
        p++;
    if (!*p || p == s)
        p = s;
    char w[64];
    int n = 0;
    for (; *p && n < 63; p++)
        w[n++] = (char)tolower((unsigned char)*p);
    w[n] = 0;
    if (!strcmp(w, "ellipse"))
        snprintf(w, sizeof(w), "oval");
    int k = 0, best = -1;
    size_t best_len = 0;
    for (const char *a = values; *a; k++) {
        size_t len = strcspn(a, "|");
        if (len == strlen(w) && !strncmp(w, a, len))    /* the word itself */
            return k;
        if (len > best_len && !strncmp(w, a, len))      /* else the longest word it starts with: "leftjustify" */
            best = k, best_len = len;
        a += len;
        if (*a)
            a++;
    }
    if (best >= 0)
        return best;
    return isdigit((unsigned char)*s) || *s == '-' ? atoi(s) : -1;
}

/* what is given back: a string stays good until the next member call */
static char *g_ret;

static void out_str(AxValue *out, const char *s)
{
    if (!out)
        return;
    char *n = ax_strdup(s ? s : "");
    free(g_ret);
    g_ret = n;
    out->type = AXV_STR, out->s = g_ret, out->i = 0, out->r = 0;
}

static void out_take(AxValue *out, char *s)  /* a malloc'd string, given */
{
    if (!out) {
        free(s);
        return;
    }
    free(g_ret);
    g_ret = s;
    out->type = AXV_STR, out->s = g_ret, out->i = 0, out->r = 0;
}

static void out_int(AxValue *out, long long i)
{
    if (out)
        out->type = AXV_INT, out->i = i, out->r = (double)i, out->s = NULL;
}

static void out_bool(AxValue *out, int b)
{
    if (out)
        out->type = AXV_BOOL, out->i = b != 0, out->r = b != 0, out->s = NULL;
}

static void out_real(AxValue *out, double r)
{
    if (out)
        out->type = AXV_REAL, out->r = r, out->i = (long long)r, out->s = NULL;
}

static void out_color(AxValue *out, uint32_t rgb)
{
    if (!out)
        return;
    if (rgb & AX_CLSYSTEM) {                /* (Windows's COLOR_ number again, as v_color took it) */
        static const unsigned char win[] = { 5, 8, 15, 13, 26, 16, 20, 17 };
        unsigned n = (rgb & 0x80) ? (rgb & 0x7F) : (rgb & 0xFF) < 8 ? win[rgb & 0xFF] : 15;
        out_int(out, (long long)(0x80000000u | n) - 0x100000000LL);
        return;
    }
    char hex[8];
    snprintf(hex, sizeof(hex), "#%06X", rgb & 0xFFFFFF);
    out_str(out, hex);
    out->type = AXV_INT, out->i = swap_rb(rgb & 0xFFFFFF);
}

static void out_enum(AxValue *out, int i, const char *values)
{
    if (!out)
        return;
    const char *a = values;
    for (int k = 0; k < i && a; k++) {
        a = strchr(a, '|');
        if (a)
            a++;
    }
    char w[64] = "";
    if (a && i >= 0)
        snprintf(w, sizeof(w), "%.*s", (int)strcspn(a, "|"), a);
    out_str(out, w);
    out->type = AXV_INT, out->i = i;
}

/* lines: a list's text, joined (malloc'd) */
static char *join_items(const AxControl *c)
{
    int n = ax_items_count(c);
    size_t room = 1;
    for (int i = 0; i < n; i++)
        room += strlen(ax_item(c, i)) + 1;
    char *s = malloc(room), *w = s;
    for (int i = 0; i < n; i++) {
        size_t k = strlen(ax_item(c, i));
        memcpy(w, ax_item(c, i), k);
        w += k;
        if (i + 1 < n)
            *w++ = '\n';
    }
    *w = 0;
    return s;
}

/* each line of text, in turn: *line its start, returns its length; -1 at the end */
static int next_line(const char **p, const char **line)
{
    if (!*p || !**p)
        return -1;
    *line = *p;
    size_t k = strcspn(*p, "\n");
    int n = (int)k;
    if (n && (*p)[n - 1] == '\r')
        n--;
    *p += k + ((*p)[k] == '\n');
    return n;
}

/* ---- drawing in a colour (a shape's, a picture box's) --------------------------------------------------------- */

#define PEN_FIRST 200
#define PEN_COUNT 16
static uint32_t pen_rgb[PEN_COUNT];
static int pen_set[PEN_COUNT], pen_next;

static short pen_of(uint32_t color)
{
    if (color & AX_CLSYSTEM) {
        static const int tc[] = { TC_WINDOW, TC_INK, TC_PAPER, TC_SELECTED, TC_ACCENT, TC_DARK, TC_LIGHT,
                                  TC_MENU_DISABLED };
        unsigned i = color & 0xFF;
        /* VB6's and Delphi's numbers (COLOR_*): window 5, window text 8, button face 15, highlight 13, gray text 17 */
        switch (i) {
        case 5: i = 0; break;
        case 8: i = 1; break;
        case 15: i = 2; break;
        case 13: i = 3; break;
        case 16: i = 5; break;
        case 20: i = 6; break;
        case 17: i = 7; break;
        }
        return ax_pen(tc[i < sizeof(tc) / sizeof(tc[0]) ? i : 0]);
    }
    color &= 0xFFFFFF;
    for (int i = 0; i < PEN_COUNT; i++)
        if (pen_set[i] && pen_rgb[i] == color)
            return (short)(PEN_FIRST + i);
    int i = pen_next;
    pen_next = (pen_next + 1) % PEN_COUNT;
    short rgb[3] = { (short)(((color >> 16) & 255) * 1000 / 255), (short)(((color >> 8) & 255) * 1000 / 255),
                     (short)((color & 255) * 1000 / 255) };
    vs_color(ax_vh(), (short)(PEN_FIRST + i), rgb);
    pen_rgb[i] = color, pen_set[i] = 1;
    return (short)(PEN_FIRST + i);
}

static void fill_style(short vh, short pen)
{
    vswr_mode(vh, MD_REPLACE);
    vsf_interior(vh, FIS_SOLID);
    vsf_color(vh, pen);
    vsf_perimeter(vh, 0);
}

static void line_style(short vh, short pen, int width)
{
    vswr_mode(vh, MD_REPLACE);
    vsl_color(vh, pen);
    vsl_type(vh, 1);
    vsl_width(vh, (short)(width < 1 ? 1 : width | 1));
}

/* the mouse of a shape and a picture box: the paint box's (their data starts as its does: the mouse's last place) */
static void view_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    ax_paintbox_class.mouse(c, ev, x, y, clicks, ks);
}

/* (A13) a paint box's, a shape's, a picture box's: their OnMouseDown ... are their own (pb_mouse), not ax_form's */
int ax_fires_own_mouse(const AxControl *c)
{
    return c && c->cls && (c->cls == &ax_paintbox_class || c->cls->mouse == view_mouse);
}

/* ---- TShape ---------------------------------------------------------------------------------------------------- */

enum { SH_RECT, SH_SQUARE, SH_OVAL, SH_CIRCLE, SH_ROUNDRECT, SH_ROUNDSQUARE };
#define SHAPES "rectangle|square|oval|circle|roundrect|roundsquare"

struct shapedata {
    int lx, ly, button;                     /* (the paint box's, in its order: struct paintdata) */
    int shape, pen_w, fill_style, back_style;   /* fill_style: VB6's FillStyle (0 solid, 1 none); back_style 1 opaque */
    int pen_style, brush_style;             /* Delphi's TPenStyle (5 clear), TBrushStyle (1 clear; the hatches: solid) */
    uint32_t pen, brush, back;
};

static void shape_init(AxControl *c)
{
    struct shapedata *d = calloc(1, sizeof(*d));
    d->pen = 0, d->brush = 0xFFFFFF, d->back = AX_CLSYSTEM | 15, d->pen_w = 1;   /* (15: COLOR_BTNFACE) */
    c->ud = d;
    c->width = 65, c->height = 65;
}

static void shape_fini(AxControl *c)
{
    free(c->ud);
    c->ud = NULL;
}

static void shape_draw(AxControl *c, short x, short y, short w, short h)
{
    struct shapedata *d = c->ud;
    short vh = ax_vh();
    if (d->back_style)
        ax_fill(x, y, w, h, pen_of(d->back));
    int sx = x, sy = y, sw = w, sh = h;
    if (d->shape == SH_SQUARE || d->shape == SH_CIRCLE || d->shape == SH_ROUNDSQUARE) {
        int m = w < h ? w : h;
        sx = x + (w - m) / 2, sy = y + (h - m) / 2, sw = sh = m;
    }
    int solid = d->fill_style == 0, pw = d->pen_w < 0 || d->pen_style == 5 ? 0 : d->pen_w;
    static const short dashes[] = { 1, 5, 3, 4, 6, 1, 1 };  /* the VDI's: 3 dots, 4 dash dot, 5 dashes, 6 dash dot dot */
    short dash = d->pen_w <= 1 ? dashes[d->pen_style] : 1;  /* (a wide pen is solid, as Windows's) */
    short brush = pen_of(d->brush), pen = pen_of(d->pen);
    switch (d->shape) {
    case SH_RECT:
    case SH_SQUARE:
        if (solid)
            ax_fill((short)sx, (short)sy, (short)sw, (short)sh, brush);
        if (pw && dash != 1) {
            short p[10] = { (short)sx, (short)sy, (short)(sx + sw - 1), (short)sy, (short)(sx + sw - 1), (short)(sy + sh - 1),
                            (short)sx, (short)(sy + sh - 1), (short)sx, (short)sy };
            line_style(vh, pen, 1);
            vsl_type(vh, dash);
            v_pline(vh, 5, p);
            vsl_type(vh, 1);
            break;
        }
        for (int k = 0; k < pw && 2 * k < sw && 2 * k < sh; k++)
            ax_frame((short)(sx + k), (short)(sy + k), (short)(sw - 2 * k), (short)(sh - 2 * k), pen);
        break;
    case SH_ROUNDRECT:
    case SH_ROUNDSQUARE: {
        short p[4] = { (short)sx, (short)sy, (short)(sx + sw - 1), (short)(sy + sh - 1) };
        if (solid) {
            fill_style(vh, brush);
            v_rfbox(vh, p);
        }
        line_style(vh, pen, 1);
        vsl_type(vh, dash);
        for (int k = 0; k < pw && 2 * k < sw && 2 * k < sh; k++) {
            short q[4] = { (short)(p[0] + k), (short)(p[1] + k), (short)(p[2] - k), (short)(p[3] - k) };
            v_rbox(vh, q);
        }
        vsl_type(vh, 1);
        break;
    }
    default: {                              /* an oval, a circle */
        short cx = (short)(sx + sw / 2), cy = (short)(sy + sh / 2), rx = (short)(sw / 2), ry = (short)(sh / 2);
        if (solid) {
            fill_style(vh, brush);
            v_ellipse(vh, cx, cy, rx, ry);
        }
        line_style(vh, pen, 1);
        vsl_type(vh, dash);
        for (int k = 0; k < pw && k < rx && k < ry; k++)
            v_ellarc(vh, cx, cy, (short)(rx - k), (short)(ry - k), 0, 3600);
        vsl_type(vh, 1);
        break;
    }
    }
}

const struct ax_class ax_shape_class = { shape_init, shape_fini, shape_draw, view_mouse, NULL, NULL, NULL, 0 };

/* ---- TLine: VB6's Line, from X1, Y1 to X2, Y2 of what holds it ------------------------------------------------- *
 * Its box is the ends' and half the pen around them, which corner is the first end kept beside: moved or sized, as any
 * control, the line goes with its box. */

struct linedata {
    int right, below;                       /* X1 is right of X2, Y1 below Y2 */
    int pen_w, style;                       /* VB6's BorderStyle: 0 none, 1 solid, 2 dash, 3 dot, 4 dash dot, 5 dash dot dot */
    uint32_t pen;
};

static void line_init(AxControl *c)
{
    struct linedata *d = calloc(1, sizeof(*d));
    d->pen_w = 1, d->style = 1;
    c->ud = d;
}

static int line_pad(const struct linedata *d)
{
    return d->pen_w / 2;
}

/* its ends: x1, y1, x2, y2 */
static void line_ends(const AxControl *c, int e[4])
{
    const struct linedata *d = c->ud;
    int p = line_pad(d), w = c->width - 1 - 2 * p, h = c->height - 1 - 2 * p;
    w = w < 0 ? 0 : w, h = h < 0 ? 0 : h;
    e[0] = c->left + p + (d->right ? w : 0), e[2] = c->left + p + (d->right ? 0 : w);
    e[1] = c->top + p + (d->below ? h : 0), e[3] = c->top + p + (d->below ? 0 : h);
}

static void line_place(AxControl *c, const int e[4])
{
    struct linedata *d = c->ud;
    int p = line_pad(d);
    d->right = e[0] > e[2], d->below = e[1] > e[3];
    ax_set_bounds(c, (d->right ? e[2] : e[0]) - p, (d->below ? e[3] : e[1]) - p, abs(e[2] - e[0]) + 1 + 2 * p,
                  abs(e[3] - e[1]) + 1 + 2 * p);
}

static void line_draw(AxControl *c, short x, short y, short w, short h)
{
    static const short types[] = { 1, 1, 5, 3, 4, 6, 1 };   /* the VDI's: 3 dots, 4 dash dot, 5 dashes, 6 dash dot dot */
    const struct linedata *d = c->ud;
    short vh = ax_vh(), p[4];
    int e[4];
    (void)w, (void)h;
    if (d->style <= 0 || d->pen_w <= 0)
        return;
    line_ends(c, e);
    for (int i = 0; i < 4; i++)
        p[i] = (short)(i & 1 ? y + e[i] - c->top : x + e[i] - c->left);
    line_style(vh, pen_of(d->pen), d->pen_w);
    if (d->pen_w == 1 && d->style <= 6)     /* (a pen of more than a pixel is solid, as VB6's) */
        vsl_type(vh, types[d->style]);
    vswr_mode(vh, MD_TRANS);                /* (what is between its dashes stays) */
    v_pline(vh, 2, p);
    line_style(vh, pen_of(d->pen), 1);
}

static const struct ax_class line_class = { line_init, shape_fini, line_draw, NULL, NULL, NULL, NULL, 0 };

/* ---- TPictureBox: a paint box that keeps what is drawn on it ------------------------------------------------- */

struct pbxdata {
    int lx, ly, button;                     /* (the paint box's, in its order: struct paintdata) */
    uint32_t back, fore, fill;
    int fill_style, draw_width, auto_redraw;
    double cx, cy;
    uint32_t *pic;
    int pw, ph;
    struct op *ops;
    int nops, capops;
    /* (A13 V3) what is drawn as pixels, by the canvases' rules (GDI's): for Point and Image, and on the screen once
     * something was drawn that the VDI has not (a pen mode, a dashed line, a picture, a text in a font of its own) */
    int draw_style, draw_mode;              /* VB6's: 0-6, 1-16 */
    int plain;                              /* pictures, modes, styles, fonts among the ops */
    AxCanvas *cv;
    int drawn, dropped;                     /* the ops it has already; 1: the ops before are in it alone */
    uint32_t cv_back;
    int own_font, points, fstyle;           /* a form's: its FontName ... (its controls keep theirs) */
    char font[64];
    int page_w, page_h, dpi;                /* (A13 V6) a printer's page (ax_page_new): its size; 0: none */
    AxCanvas *page_cv;                      /* its canvas (ax_page_canvas) */
    struct painter *painter;                /* (A13 V7) its OnPaint is at work */
    /* a form's, over the ops: what its OnPaint drew (the first nlayer), then what was drawn since; the next OnPaint
     * has the first replaced and the rest kept, under its own */
    struct op *over;
    int nover, capover, nlayer, wiped;      /* wiped: Cls as its OnPaint was at work */
    AxCanvas *all;                          /* cv with them on it: nall of them, on cv as it was at all_serial */
    int nall, serial, all_serial;
};

struct painter {
    int gone, cleared;                      /* the picture box went, or was cleared, in it */
    int kept;                               /* the ops from before it */
};

/* a picture box's, or a form's (made as something is drawn on it): VB6's drawing on either */
static struct pbxdata *surface(const AxControl *c, int make);

static void pbx_defaults(struct pbxdata *d)
{
    d->back = AX_CLSYSTEM | 15, d->fore = 0, d->fill = 0, d->fill_style = 1, d->draw_width = 1, d->draw_mode = 13;
}

static void pbx_init(AxControl *c)
{
    struct pbxdata *d = calloc(1, sizeof(*d));
    pbx_defaults(d);
    c->ud = d;
    c->width = 105, c->height = 105;
}

static void ops_free(struct op *ops, int n)
{
    for (int i = 0; i < n; i++)
        free(ops[i].text), free(ops[i].px), free(ops[i].xy);
}

static void pbx_cls(struct pbxdata *d)
{
    ops_free(d->ops, d->nops), ops_free(d->over, d->nover);
    d->nover = d->nlayer = 0, d->wiped = 1;
    ax_cv_free(d->all);
    d->all = NULL;
    d->nops = 0, d->plain = 0, d->dropped = 0;
    ax_cv_free(d->cv);
    d->cv = NULL, d->drawn = 0;
    d->cx = d->cy = 0;
    if (d->painter)
        d->painter->kept = 0, d->painter->cleared = 1;
}

static void pbx_fini(AxControl *c)
{
    struct pbxdata *d = c->ud;
    if (!d)
        return;
    pbx_cls(d);
    if (d->painter)
        d->painter->gone = 1;
    free(d->over), free(d->ops), free(d->pic), free(d);
    c->ud = NULL;
}

static struct op *ops_add(struct op **ops, int *n, int *cap)
{
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 32;
        *ops = realloc(*ops, (size_t)*cap * sizeof(**ops));
    }
    return &(*ops)[(*n)++];
}

/* what the VDI has not: all of it is drawn as pixels then */
static void op_pixels(struct pbxdata *d, struct op *o)
{
    o->pixels = 1;
    if (d->nops && o == &d->ops[d->nops - 1])
        d->plain = 1;
}

/* drawn on again -- not as a form's OnPaint draws: that is on the screen as it ends (ax_form_onpaint) */
static void surface_changed(AxControl *c)
{
    if (c->kind != AX_FORM || !c->f->in_paint)
        ax_invalidate(c);
}

static struct op *pbx_op(AxControl *c, int type)
{
    struct pbxdata *d = surface(c, 1);
    struct op *o = c->kind == AX_FORM && (c->f->in_paint || d->nlayer) ? ops_add(&d->over, &d->nover, &d->capover)
                                                                      : ops_add(&d->ops, &d->nops, &d->capops);
    memset(o, 0, sizeof(*o));
    o->type = type, o->width = d->draw_width, o->color = d->fore, o->fill = d->fill_style == 0, o->fill_color = d->fill;
    o->style = d->draw_style, o->mode = d->draw_mode;
    o->scale = d->dpi / 96.0;
    if (d->draw_mode != 13 || d->draw_style != 0 || type == OP_IMAGE)
        op_pixels(d, o);
    return o;                               /* (the caller has it drawn, once it is whole: ax_invalidate paints now) */
}

/* its Picture (pixels copied; NULL none) */
void ax_pbx_picture(AxControl *c, const uint32_t *px, int w, int h)
{
    struct pbxdata *d = surface(c, 1);
    if (!d)
        return;
    free(d->pic);
    d->pic = NULL, d->pw = d->ph = 0;
    if (px && w > 0 && h > 0) {
        d->pic = malloc((size_t)w * (size_t)h * sizeof(*px));
        memcpy(d->pic, px, (size_t)w * (size_t)h * sizeof(*px));
        d->pw = w, d->ph = h;
    }
    ax_cv_free(d->cv);                      /* (VB6's: a new Picture wipes what was drawn) */
    d->cv = NULL, d->dropped = 0;
    ax_invalidate(c);
}

const uint32_t *ax_pbx_pixels(const AxControl *c, int *w, int *h)
{
    const struct pbxdata *d = surface(c, 0);
    *w = d && d->pic ? d->pw : 0, *h = d && d->pic ? d->ph : 0;
    return d ? d->pic : NULL;
}

/* ---- (A13 V3) what is drawn, as pixels ---- */

static struct pbxdata *surface(const AxControl *c, int make)
{
    if (!c)
        return NULL;
    if (c->variant == VAR_PICTUREBOX || c->variant == VAR_USERCONTROL)
        return c->ud;
    if (c->kind != AX_FORM)
        return NULL;
    struct ax_form *f = c->f;
    if (!f->surface && make) {
        f->surface = calloc(1, sizeof(struct pbxdata));
        pbx_defaults(f->surface);
        ax_changed((AxControl *)c);         /* (its root drawn by ax_surface_draw from now on) */
    }
    return f->surface;
}

void ax_surface_free(AxControl *form)
{
    struct pbxdata *d = form->f->surface;
    if (!d)
        return;
    form->f->surface = NULL;
    pbx_cls(d);
    free(d->over), free(d->ops), free(d->pic), free(d);
}

/* (A13 V6) a printer's page: drawn on as a form is, in the printer's pixels, by no window -- not one of the
 * program's forms */
AxControl *ax_page_new(void)
{
    AxControl *c = calloc(1, sizeof(*c));
    if (!c)
        return NULL;
    c->kind = AX_FORM;
    c->form = c;
    c->obj = c->rsc_obj = -1;
    c->font_color = c->back_color = AX_CLNONE;
    c->f = calloc(1, sizeof(*c->f));
    struct pbxdata *d = surface(c, 1);
    d->own_font = 1, d->points = 10;
    d->dpi = 96, d->page_w = d->page_h = 1;
    return c;
}

void ax_page_size(AxControl *page, int w, int h, int dpi)
{
    struct pbxdata *d = surface(page, 1);
    d->page_w = w, d->page_h = h, d->dpi = dpi > 0 ? dpi : 96;
    ax_cv_set_page(d->page_cv, page, w, h, d->dpi);
}

AxCanvas *ax_page_canvas(AxControl *page)
{
    struct pbxdata *d = surface(page, 1);
    if (d && !d->page_cv) {
        d->page_cv = ax_cv_new(0, 0);
        ax_cv_set_page(d->page_cv, page, d->page_w, d->page_h, d->dpi);
    }
    return d ? d->page_cv : NULL;
}

struct op *ax_page_step(AxControl *page, int type)
{
    return pbx_op(page, type);
}

void ax_page_free(AxControl *page)
{
    if (!page)
        return;
    ax_cv_free(surface(page, 1)->page_cv);
    ax_surface_free(page);
    free(page->f);
    free(page);
}

const struct op *ax_page_ops(const AxControl *page, int *n)
{
    const struct pbxdata *d = surface(page, 0);
    *n = d ? d->nops : 0;
    return d ? d->ops : NULL;
}

/* VB6's DrawMode (GDI's R2_ codes) as the canvas's pen mode */
static int pen_mode_of(int vb)
{
    static const unsigned char pm[17] = { AX_PMCOPY, AX_PMBLACK, AX_PMNOTMERGE, AX_PMMASKNOTPEN, AX_PMNOTCOPY, AX_PMMASKPENNOT,
        AX_PMNOT, AX_PMXOR, AX_PMNOTMASK, AX_PMMASK, AX_PMNOTXOR, AX_PMNOP, AX_PMMERGENOTPEN, AX_PMCOPY, AX_PMMERGEPENNOT,
        AX_PMMERGE, AX_PMWHITE };
    return vb >= 1 && vb <= 16 ? pm[vb] : AX_PMCOPY;
}

/* the font it is written in: a picture box's own, a form's surface's own (VB6's: not its controls'), else the system's */
static int surface_own_font(const AxControl *c, const struct pbxdata *d)
{
    return c->kind == AX_FORM ? d->own_font : c->own_font;
}

static void surface_font(const AxControl *c, const struct pbxdata *d, char *name, int *points, int *style)
{
    name[0] = 0, *points = 0, *style = 0;
    if (!surface_own_font(c, d))
        return;
    snprintf(name, 64, "%s", c->kind == AX_FORM ? d->font : c->font_name);
    *points = c->kind == AX_FORM ? d->points : c->font_size, *style = c->kind == AX_FORM ? d->fstyle : c->font_style;
}

/* a text's size in it: its longest line, all its lines */
static void surface_text(const AxControl *c, const struct pbxdata *d, const char *s, int *w, int *h)
{
    char name[64];
    int points, style, vdi = !surface_own_font(c, d) && ax_vh() > 0, lines = 0;
    AxCanvas *cv = vdi ? NULL : ax_cv_new(1, 1);
    surface_font(c, d, name, &points, &style);
    if (cv)
        ax_cv_font(cv, name, d->dpi ? points * d->dpi / 96.0 : points, style, 0);
    *w = 0;
    for (;; ) {
        const char *e = strpbrk(s, "\r\n");
        size_t n = e ? (size_t)(e - s) : strlen(s);
        char *line = malloc(n + 1);
        memcpy(line, s, n), line[n] = 0;
        int lw = !n ? 0 : vdi ? ax_text_width(line) : ax_cv_text_width(cv, line);
        *w = lw > *w ? lw : *w;
        free(line);
        lines++;
        if (!e)
            break;
        s = e + (e[0] == '\r' && e[1] == '\n' ? 2 : 1);
    }
    *h = lines * (vdi ? ax_line_height() : ax_cv_text_height(cv, "Ag"));
    ax_cv_free(cv);
}

void ax_op_canvas(AxCanvas *cv, const struct op *o)
{
    /* DrawStyle: 0 solid, 1 dash, 2 dot, 3 dash-dot, 4 dash-dot-dot, 5 invisible, 6 inside solid; wider than a pixel
     * they are solid (VB6's rule) */
    int style = o->style == 5 ? AX_PSCLEAR : o->style >= 1 && o->style <= 4 && o->width <= 1 ? o->style : AX_PSSOLID;
    int frame = style != AX_PSCLEAR;
    ax_cv_pen(cv, o->color, o->width, style);
    ax_cv_pen_mode(cv, pen_mode_of(o->mode));
    ax_cv_brush(cv, o->fill_color, AX_BSSOLID);
    if (o->clip)
        ax_cv_clip(cv, o->cx1, o->cy1, o->cx2, o->cy2);
    switch (o->type) {
    case OP_POLY:
        if (!o->fill)
            ax_cv_brush(cv, o->fill_color, AX_BSCLEAR);
        if (o->closed)
            ax_cv_polygon(cv, o->xy, o->nxy);
        else
            ax_cv_polyline(cv, o->xy, o->nxy);
        break;
    case OP_PSET: {
        int s = o->width < 1 ? 1 : o->width;
        ax_cv_brush(cv, o->color, AX_BSSOLID);
        ax_cv_shape(cv, 0, o->x1 - s / 2, o->y1 - s / 2, o->x1 - s / 2 + s, o->y1 - s / 2 + s, 0, 0, 1, 0);
        break;
    }
    case OP_LINE:                           /* (its last pixel too, as the VDI's) */
        if (!frame)
            break;
        ax_cv_line(cv, o->x1, o->y1, o->x2, o->y2);
        ax_cv_brush(cv, o->color, AX_BSSOLID);
        if (o->width <= 1 && style == AX_PSSOLID)
            ax_cv_shape(cv, 0, o->x2, o->y2, o->x2 + 1, o->y2 + 1, 0, 0, 1, 0);
        break;
    case OP_BOX:
        ax_cv_shape(cv, 0, o->x1 < o->x2 ? o->x1 : o->x2, o->y1 < o->y2 ? o->y1 : o->y2, (o->x1 < o->x2 ? o->x2 : o->x1) + 1,
                    (o->y1 < o->y2 ? o->y2 : o->y1) + 1, 0, 0, o->fill, frame);
        break;
    case OP_CIRCLE:
    case OP_ELLIPSE: {
        int rx = o->type == OP_CIRCLE ? o->r : o->x2, ry = o->type == OP_CIRCLE ? o->r : o->y2;
        ax_cv_shape(cv, 1, o->x1 - rx, o->y1 - ry, o->x1 + rx + 1, o->y1 + ry + 1, 0, 0, o->fill, frame);
        break;
    }
    case OP_ARC: {
        double sweep = o->b - o->a;
        int pts[2 * 52], n = 0;
        if (sweep <= 0)
            sweep += 2 * 3.14159265358979;
        if (o->pie)
            pts[2 * n] = o->x1, pts[2 * n + 1] = o->y1, n++;
        for (int k = 0; k <= 48; k++, n++) {
            double t = o->a + sweep * k / 48;
            pts[2 * n] = (int)lround(o->x1 + o->x2 * cos(t)), pts[2 * n + 1] = (int)lround(o->y1 - o->y2 * sin(t));
        }
        if (o->pie) {
            if (!o->fill)
                ax_cv_brush(cv, o->fill_color, AX_BSCLEAR);
            ax_cv_polygon(cv, pts, n);
        } else if (frame)
            ax_cv_polyline(cv, pts, n);
        break;
    }
    case OP_TEXT:
        ax_cv_pen_mode(cv, AX_PMCOPY);
        ax_cv_brush(cv, 0, AX_BSCLEAR);
        ax_cv_font(cv, o->font, o->scale > 0 ? o->points * o->scale : o->points, o->fstyle, o->color);
        ax_cv_text_out(cv, o->x1, o->y1, o->text);
        break;
    case OP_IMAGE:
        if (o->rop == AX_CMSRCCOPY)
            ax_cv_image(cv, o->x1, o->y1, o->x1 + o->x2, o->y1 + o->y2, o->px, o->r, o->fill);
        else {
            AxCanvas *src = ax_cv_new(o->r, o->fill);
            int w, h;
            uint32_t *to = ax_cv_pixels(src, &w, &h);
            if (to)
                memcpy(to, o->px, (size_t)w * (size_t)h * sizeof(*to));
            ax_cv_brush(cv, o->fill_color, AX_BSSOLID);
            ax_cv_copy_mode(cv, o->rop);
            ax_cv_stretch_draw(cv, o->x1, o->y1, o->x1 + o->x2, o->y1 + o->y2, src);
            ax_cv_free(src);
        }
        break;
    }
    if (o->clip)
        ax_cv_unclip(cv);
}

/* its picture as it is now: only what was drawn since the last time is added */
static AxCanvas *surface_pixels(const AxControl *c)
{
    struct pbxdata *d = surface(c, 1);
    int w = c->width, h = c->height, x, y;
    uint32_t back = c->kind == AX_FORM ? (c->own_back ? c->back_color : AX_CLBTNFACE) : d->back;
    if (c->kind == AX_FORM)
        ax_client_area(c, &x, &y, &w, &h);
    AxCanvas *was = NULL;
    if (d->cv && d->cv_back != ax_rgb(back))    /* (VB6's: a new BackColor wipes what was drawn) */
        ax_cv_free(d->cv), d->cv = NULL;
    if (d->cv && (ax_cv_width(d->cv) != w || ax_cv_height(d->cv) != h))
        was = d->cv, d->cv = NULL;
    if (!d->cv || d->drawn < d->nops)
        d->serial++;                        /* (what is over it starts again) */
    if (!d->cv) {
        d->cv = ax_cv_new(w, h);
        d->cv_back = ax_rgb(back);
        ax_cv_brush(d->cv, back, AX_BSSOLID);
        ax_cv_fill_rect(d->cv, 0, 0, w, h);
        if (d->pic)
            ax_cv_image(d->cv, 0, 0, d->pw, d->ph, d->pic, d->pw, d->ph);
        if (was && d->dropped)
            ax_cv_draw(d->cv, 0, 0, was);
        else
            d->drawn = 0;
        ax_cv_free(was);
    }
    for (; d->drawn < d->nops; d->drawn++)
        ax_op_canvas(d->cv, &d->ops[d->drawn]);
    if (d->plain) {                         /* the pixels are all there is from now on */
        for (int i = 0; i < d->nops; i++)
            free(d->ops[i].text), free(d->ops[i].px);
        d->nops = d->drawn = 0, d->dropped = 1;
    }
    return d->cv;
}

/* and with what a form's OnPaint drew over it, and what was drawn since */
static AxCanvas *surface_all(const AxControl *c)
{
    struct pbxdata *d = surface(c, 1);
    AxCanvas *cv = surface_pixels(c);
    if (!d->nover)
        return cv;
    if (d->all && (d->all_serial != d->serial || d->nall > d->nover))
        ax_cv_free(d->all), d->all = NULL;
    if (!d->all) {
        d->all = ax_cv_new(ax_cv_width(cv), ax_cv_height(cv));
        ax_cv_draw(d->all, 0, 0, cv);
        d->nall = 0, d->all_serial = d->serial;
    }
    for (; d->nall < d->nover; d->nall++)
        ax_op_canvas(d->all, &d->over[d->nall]);
    return d->all;
}

uint32_t ax_surface_point(AxControl *c, int x, int y)
{
    return surface(c, 0) || (c && c->kind == AX_FORM) ? ax_cv_pixel(surface_all(c), x, y) : AX_CLNONE;
}

const uint32_t *ax_surface_image(AxControl *c, int *w, int *h)
{
    *w = *h = 0;
    return surface(c, 0) || (c && c->kind == AX_FORM) ? ax_cv_pixels(surface_all(c), w, h) : NULL;
}

void ax_surface_paint(AxControl *c, const uint32_t *px, int w, int h, int x, int y, int dw, int dh, uint32_t rop)
{
    struct pbxdata *d = surface(c, 1);
    if (!d || !px || w <= 0 || h <= 0 || dw <= 0 || dh <= 0)
        return;
    uint32_t *own = malloc((size_t)w * (size_t)h * sizeof(*own));
    if (!own)
        return;
    memcpy(own, px, (size_t)w * (size_t)h * sizeof(*own));
    struct op *o = pbx_op(c, OP_IMAGE);
    o->px = own, o->r = w, o->fill = h, o->x1 = x, o->y1 = y, o->x2 = dw, o->y2 = dh, o->rop = rop;
    surface_changed(c);
}

static void ops_draw(const struct op *ops, int n, short x, short y);

/* a form's ground and what was drawn on it, under its controls (ax_ud_draw: its root while it has a surface) */
void ax_surface_draw(AxControl *c, short x, short y, short w, short h)
{
    struct pbxdata *d = surface(c, 1);
    int pw, ph, pixels = d->plain;
    for (int i = 0; i < d->nover; i++)
        pixels |= d->over[i].pixels;
    ax_clip_push(x, y, w, h);
    if (pixels) {
        const uint32_t *px = ax_surface_image(c, &pw, &ph);
        if (px)
            ax_look_image(px, pw, ph, x, y, 0);
    } else {
        ax_fill(x, y, w, h, c->own_back && c->back_color != AX_CLNONE ? pen_of(c->back_color) : WHITE);
        if (d->pic)
            ax_look_image(d->pic, d->pw, d->ph, x, y, 0);
        ops_draw(d->ops, d->nops, x, y);
        ops_draw(d->over, d->nover, x, y);
    }
    ax_clip_pop();
}

static int ops_same(const struct op *a, const struct op *b)
{
    struct op x = *a, y = *b;
    x.text = y.text = NULL, x.px = y.px = NULL;     /* (xy: a printer's page's alone) */
    return !memcmp(&x, &y, sizeof(x)) && !a->text == !b->text && (!a->text || !strcmp(a->text, b->text)) && !a->px == !b->px
        && (!a->px || !memcmp(a->px, b->px, (size_t)a->r * (size_t)a->fill * sizeof(*a->px)));
}

/* A form's OnPaint, once the form is drawn (VB6's Paint: what it draws stays till it draws again, and is not added to
 * itself each time).  The form is drawn once more only when that is not what is on the screen already */
void ax_form_onpaint(AxControl *form)
{
    struct pbxdata *d = form->f->surface;
    struct op *was = NULL;
    int n = 0, changed = 0, had = 0;
    if (!form->ev[EV_PAINT].fn || form->f->in_paint)
        return;
    if (d) {
        n = d->nlayer, changed = d->nover > n;
        if (n && (was = malloc((size_t)n * sizeof(*was))) != NULL)
            memcpy(was, d->over, (size_t)n * sizeof(*was));
        for (int i = n; i < d->nover; i++) {        /* what was drawn since: kept, under what it draws now */
            struct op *o = ops_add(&d->ops, &d->nops, &d->capops);
            *o = d->over[i];
            if (o->pixels)
                d->plain = 1;
        }
        d->nover = d->nlayer = 0, d->wiped = 0, d->serial++;
        had = d->nops > 0 || d->dropped;
    }
    form->f->in_paint = 1;
    ax_fire(form, EV_PAINT);
    if (ax_alive(form)) {
        form->f->in_paint = 0;
        d = form->f->surface;
        if (d) {
            d->nlayer = d->nover;
            changed |= d->nlayer != n || (d->wiped && had);
            for (int i = 0; i < n && !changed; i++)
                changed = !ops_same(&was[i], &d->over[i]);
            if (changed)
                ax_form_paint(form, NULL);
        }
    }
    if (was)
        ops_free(was, n), free(was);
}

static void pbx_ground(AxControl *c, struct pbxdata *d, short x, short y, short w, short h)
{
    ax_clip_push(x, y, w, h);
    if (d->plain) {
        int pw, ph;
        const uint32_t *px = ax_surface_image(c, &pw, &ph);
        if (px)
            ax_look_image(px, pw, ph, x, y, 0);
    } else {
        ax_fill(x, y, w, h, pen_of(d->back));
        if (d->pic)
            ax_look_image(d->pic, d->pw, d->ph, x, y, 0);
        ops_draw(d->ops, d->nops, x, y);
    }
    ax_clip_pop();
}

static void pbx_draw(AxControl *c, short x, short y, short w, short h)
{
    struct pbxdata *d = c->ud;
    struct painter p = { 0, 0, d->nops };
    int plain = d->plain;
    pbx_ground(c, d, x, y, w, h);
    if (!c->ev[EV_PAINT].fn || c->painting)
        return;                             /* (drawn again as its OnPaint changes a control on it: that goes on) */
    /* its OnPaint (VB6's Paint): on its Canvas, or by its own Line, Print ...: those are drawn now and not kept (the
     * next time it draws them again), and ask for no drawing of it */
    if (plain)
        p.kept = d->nops;
    d->painter = &p, c->painting = 1;
    ax_paintbox_class.draw(c, x, y, w, h);
    if (p.gone)
        return;
    d->painter = NULL, c->painting = 0;
    if (p.kept > d->nops)                   /* (they went into its pixels) */
        p.kept = d->nops;
    int n = d->nops - p.kept, pixels = d->plain;
    struct op *own = n > 0 ? malloc((size_t)n * sizeof(*own)) : NULL;
    if (own)
        memcpy(own, d->ops + p.kept, (size_t)n * sizeof(*own));
    d->nops = p.kept;
    if (d->drawn > d->nops)                 /* (its Point or Image was asked for as it drew) */
        ax_cv_free(d->cv), d->cv = NULL, d->drawn = 0;
    if (p.cleared)
        d->plain = plain = 0, pbx_ground(c, d, x, y, w, h);
    d->plain = plain;
    if (!own)
        return;
    ax_clip_push(x, y, w, h);
    if (pixels) {
        AxCanvas *cv = ax_cv_new(c->width, c->height);
        int pw, ph;
        ax_cv_draw(cv, 0, 0, surface_pixels(c));
        for (int i = 0; i < n; i++)
            ax_op_canvas(cv, &own[i]);
        const uint32_t *px = ax_cv_pixels(cv, &pw, &ph);
        if (px)
            ax_look_image(px, pw, ph, x, y, 0);
        ax_cv_free(cv);
    } else
        ops_draw(own, n, x, y);
    ax_clip_pop();
    for (int i = 0; i < n; i++)
        free(own[i].text), free(own[i].px);
    free(own);
}

/* what was drawn, by the VDI */
static void ops_draw(const struct op *ops, int n, short x, short y)
{
    short vh = ax_vh();
    for (int i = 0; i < n; i++) {
        const struct op *o = &ops[i];
        short pen = pen_of(o->color);
        switch (o->type) {
        case OP_PSET: {
            int s = o->width < 1 ? 1 : o->width;
            ax_fill((short)(x + o->x1 - s / 2), (short)(y + o->y1 - s / 2), (short)s, (short)s, pen);
            break;
        }
        case OP_LINE: {
            short p[4] = { (short)(x + o->x1), (short)(y + o->y1), (short)(x + o->x2), (short)(y + o->y2) };
            line_style(vh, pen, o->width);
            v_pline(vh, 2, p);
            break;
        }
        case OP_CIRCLE:
            if (o->fill) {
                fill_style(vh, pen_of(o->fill_color));
                v_circle(vh, (short)(x + o->x1), (short)(y + o->y1), (short)o->r);
            }
            line_style(vh, pen, o->width);
            v_arc(vh, (short)(x + o->x1), (short)(y + o->y1), (short)o->r, 0, 3600);
            break;
        case OP_TEXT:
            ax_draw_text((short)(x + o->x1), (short)(y + o->y1), o->text, pen);
            break;
        case OP_BOX: {                      /* Line ... , B (filled as FillStyle says) or BF (its colour) */
            short p[4] = { (short)(x + (o->x1 < o->x2 ? o->x1 : o->x2)), (short)(y + (o->y1 < o->y2 ? o->y1 : o->y2)),
                           (short)(x + (o->x1 < o->x2 ? o->x2 : o->x1)), (short)(y + (o->y1 < o->y2 ? o->y2 : o->y1)) };
            if (o->fill)
                ax_fill(p[0], p[1], (short)(p[2] - p[0] + 1), (short)(p[3] - p[1] + 1), pen_of(o->fill_color));
            short q[10] = { p[0], p[1], p[2], p[1], p[2], p[3], p[0], p[3], p[0], p[1] };
            line_style(vh, pen, o->width);
            v_pline(vh, 5, q);
            break;
        }
        case OP_ELLIPSE:
            if (o->fill) {
                fill_style(vh, pen_of(o->fill_color));
                v_ellipse(vh, (short)(x + o->x1), (short)(y + o->y1), (short)o->x2, (short)o->y2);
            }
            line_style(vh, pen, o->width);
            v_ellarc(vh, (short)(x + o->x1), (short)(y + o->y1), (short)o->x2, (short)o->y2, 0, 3600);
            break;
        case OP_ARC: {                      /* as points (y grows down: counterclockwise is -sin) */
            double sweep = o->b - o->a;
            short pts[2 * 52];
            int n = 0;
            if (sweep <= 0)
                sweep += 2 * 3.14159265358979;
            if (o->pie)
                pts[2 * n] = (short)(x + o->x1), pts[2 * n + 1] = (short)(y + o->y1), n++;
            for (int k = 0; k <= 48; k++) {
                double t = o->a + sweep * k / 48;
                pts[2 * n] = (short)(x + o->x1 + o->x2 * cos(t) + .5);
                pts[2 * n + 1] = (short)(y + o->y1 - o->y2 * sin(t) + .5);
                n++;
            }
            if (o->pie) {
                pts[2 * n] = pts[0], pts[2 * n + 1] = pts[1], n++;
                if (o->fill) {
                    fill_style(vh, pen_of(o->fill_color));
                    v_fillarea(vh, (short)(n - 1), pts);
                }
            }
            line_style(vh, pen, o->width);
            v_pline(vh, (short)n, pts);
            break;
        }
        }
    }
}

static const struct ax_class ax_picturebox_class = { pbx_init, pbx_fini, pbx_draw, view_mouse, NULL, NULL, NULL, 0 };

/* (A13 V7) TUserControl: a program's own control (gxBasic's .ctl, VB6's UserControl): drawn on as a picture box is, with
 * controls in it (ax_xfm_into); it takes the focus itself where its TabStop says so */
static int uc_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    (void)c, (void)key, (void)ks, (void)ch;
    return 0;                               /* (OnKeyDown and OnKeyPress have had it) */
}

static const struct ax_class ax_usercontrol_class = { pbx_init, pbx_fini, pbx_draw, view_mouse, uc_key, NULL, NULL, 1 };

/* ---- the composites ------------------------------------------------------------------------------------------ */

/* a radio group's radios: one for each line of its items, in a column */
static void rg_click(AxControl *s, void *data)
{
    (void)s;
    ax_fire((AxControl *)data, EV_CLICK);
}

/* a TDateTime's day as yyyymmdd; 0 none */
static int day_ymd(long long day)
{
    long long z = day - 25569 + 719468, era = (z >= 0 ? z : z - 146096) / 146097;     /* (25569: 1970-01-01) */
    int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    int d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9;
    long long y = yoe + era * 400 + (m <= 2);
    return y < 1 || y > 9999 ? 0 : (int)y * 10000 + m * 100 + d;
}

static void rg_layout(AxControl *g)
{
    int lh = ax_line_height() + 6;
    int w = g->width - 20, top = ax_line_height() + 2;     /* (below its caption) */
    int cols = ax_more(g, AM_COLUMNS) > 1 ? ax_more(g, AM_COLUMNS) : 1, rows = (g->nkids + cols - 1) / cols;    /* (down, then across) */
    w /= cols;
    for (int i = 0; i < g->nkids; i++)
        ax_set_bounds(g->kids[i], 8 + i / (rows ? rows : 1) * w, top + i % (rows ? rows : 1) * lh, w < 20 ? 20 : w, lh - 4);
}

static void rg_items(AxControl *g, const char *text)
{
    while (g->nkids)
        ax_free(g->kids[g->nkids - 1]);
    const char *p = text, *line;
    int n, i = 0;
    while ((n = next_line(&p, &line)) >= 0) {
        char name[80], cap[512];
        snprintf(name, sizeof(name), "%s_%d", g->name, i++);
        snprintf(cap, sizeof(cap), "%.*s", n, line);
        AxControl *r = ax_create(AX_RADIOBUTTON, g, name);
        if (!r)
            break;
        ax_set_caption(r, cap);
        ax_on_click(r, rg_click, g);
    }
    rg_layout(g);
    ax_changed(g);
}

static int rg_index(const AxControl *g)
{
    for (int i = 0; i < g->nkids; i++)
        if (g->kids[i]->checked == AX_CBCHECKED)
            return i;
    return -1;
}

/* a labelled edit's label: above it, as Delphi's lpAbove */
static void le_place(AxControl *e)
{
    AxControl *l = e->buddy_label;
    if (l)
        ax_set_bounds(l, e->left, e->top - ax_line_height() - 3, l->width, l->height);
}

/* a value list's two columns: half each */
static void vl_layout(AxControl *c)
{
    int w = (c->width - ax_sb_size() - 4) / 2;
    if (w > 20)
        ax_set_col_width(c, 0, w), ax_set_col_width(c, 1, w);
}

void ax_desc_moved(AxControl *c)
{
    switch (c->variant) {
    case VAR_LABELEDEDIT: le_place(c); break;
    case VAR_RADIOGROUP: rg_layout(c); break;
    case VAR_VALUELIST: vl_layout(c); break;
    }
}

/* ---- the file system's lists --------------------------------------------------------------------------------- */

static const char *fs_dir(AxControl *c)
{
    const char *d = kept_get(c, "Directory");
    if (!d) {
        char cwd[1024];
        ax_fs_cwd(cwd, sizeof(cwd));
        kept_set(c, "Directory", cwd);
        d = kept_get(c, "Directory");
    }
    return d;
}

static void fill_lines(AxControl *c, const char *lines)
{
    ax_set_items_text(c, lines);            /* (at once: each item added would paint the list again) */
}

/* a folder's parts: the root ("C:\", "/") and each folder down; count of them in *n */
static int dir_parts(const char *dir, char parts[][260], int max)
{
    int n = 0;
    const char *p = dir;
#ifdef _WIN32
    if (p[0] && p[1] == ':') {
        snprintf(parts[n++], 260, "%c:\\", p[0]);
        p += 2;
    }
#else
    if (*p == '/')
        snprintf(parts[n++], 260, "/");
#endif
    while (*p && n < max) {
        while (*p == '\\' || *p == '/')
            p++;
        size_t k = strcspn(p, "\\/");
        if (k)
            snprintf(parts[n++], 260, "%.*s", (int)k, p);
        p += k;
    }
    return n;
}

static void fs_refresh(AxControl *c)
{
    const char *dir = fs_dir(c);
    switch (c->variant) {
    case VAR_DRIVELIST: {
        char *d = ax_fs_drives();
        fill_lines(c, d);
        free(d);
#ifdef _WIN32
        char want[3] = { (char)toupper((unsigned char)dir[0]), ':', 0 };
        ax_set_item_index(c, ax_items_index_of(c, want));
#else
        ax_set_item_index(c, 0);            /* "/", the one root */
#endif
        break;
    }
    case VAR_DIRLIST: {
        static char parts[64][260];
        int n = dir_parts(dir, parts, 64);
        char *subs = ax_fs_list(dir, 1, NULL, 0, 0), buf[300];
        size_t room = strlen(subs) + 2, k = 0;
        for (int i = 0; i < n; i++)
            room += strlen(parts[i]) + 1;
        char *all = malloc(room);
        for (int i = 0; i < n; i++)
            k += (size_t)sprintf(all + k, "%s\n", parts[i]);
        snprintf(all + k, room - k, "%s", subs);
        if (k && !*subs)
            all[k - 1] = 0;
        fill_lines(c, all);
        free(all), free(subs);
        kept_set(c, "parts", (snprintf(buf, sizeof(buf), "%d", n), buf));
        ax_set_item_index(c, n - 1);
        break;
    }
    case VAR_FILELIST: {
        char *files = ax_fs_list(dir, 0, kept_or(c, "Mask", "*.*"), atoi(kept_or(c, "Hidden", "0")),
                                 atoi(kept_or(c, "System", "0")));
        fill_lines(c, files);
        free(files);
        break;
    }
    }
}

static void fs_set_dir(AxControl *c, const char *dir)
{
    char d[1024];
    snprintf(d, sizeof(d), "%s", dir);
    size_t n = strlen(d);
    while (n > 1 && (d[n - 1] == '\\' || d[n - 1] == '/') && !(n == 3 && d[1] == ':'))
        d[--n] = 0;
#ifdef _WIN32
    if (n == 2 && d[1] == ':')
        d[2] = '\\', d[3] = 0;
#endif
    kept_set(c, "Directory", d);
    fs_refresh(c);
}

/* a folder's name added to a path, a separator between them */
static void path_add(char *d, size_t room, const char *name)
{
    size_t k = strlen(d);
    if (k && d[k - 1] != '\\' && d[k - 1] != '/' && k + 1 < room)
        d[k++] = SEP, d[k] = 0;
    snprintf(d + k, room - k, "%s", name);
}

/* a folder list's item, double-clicked: that folder */
static void dir_open(AxControl *c, void *data)
{
    (void)data;
    int i = ax_item_index(c), parts = atoi(kept_or(c, "parts", "0"));
    if (i < 0)
        return;
    static char p[64][260];
    int n = dir_parts(fs_dir(c), p, 64);
    char d[1024] = "";
    int upto = i < parts ? i : n - 1;
    for (int j = 0; j <= upto && j < n; j++)
        path_add(d, sizeof(d), p[j]);
    if (i >= parts)
        path_add(d, sizeof(d), ax_item(c, i));
    fs_set_dir(c, d);
    ax_fire(c, EV_CHANGE);
}

/* ---- making them ---------------------------------------------------------------------------------------------- */

static const struct { const char *cls; AxKind kind; int variant; } g_map[] = {
    { "TForm", AX_FORM, 0 }, { "TLabel", AX_LABEL, 0 }, { "TButton", AX_BUTTON, 0 }, { "TEdit", AX_EDIT, 0 },
    { "TCheckBox", AX_CHECKBOX, 0 }, { "TCheckBox3", AX_CHECKBOX, 0 }, { "TRadioButton", AX_RADIOBUTTON, 0 },
    { "TPanel", AX_PANEL, 0 }, { "TGroupBox", AX_GROUPBOX, 0 }, { "TTabSheet", AX_TABSHEET, 0 },
    { "TListBox", AX_LISTBOX, 0 }, { "TCheckListBox", AX_CHECKLISTBOX, 0 }, { "TComboBox", AX_COMBOBOX, 0 },
    { "TMemo", AX_MEMO, 0 }, { "TScrollBar", AX_SCROLLBAR, 0 }, { "TTrackBar", AX_TRACKBAR, 0 },
    { "TProgressBar", AX_PROGRESSBAR, 0 }, { "TUpDown", AX_UPDOWN, 0 }, { "TTabControl", AX_TABCONTROL, 0 },
    { "TPageControl", AX_PAGECONTROL, 0 }, { "TStatusBar", AX_STATUSBAR, 0 }, { "TSplitter", AX_SPLITTER, 0 },
    { "TBevel", AX_BEVEL, 0 }, { "THeaderControl", AX_HEADERCONTROL, 0 }, { "TListView", AX_LISTVIEW, 0 },
    { "TTreeView", AX_TREEVIEW, 0 }, { "TStringGrid", AX_STRINGGRID, 0 }, { "TDrawGrid", AX_DRAWGRID, 0 },
    { "TMonthCalendar", AX_MONTHCALENDAR, 0 }, { "TDateTimePicker", AX_DATETIMEPICKER, 0 },
    { "TColorBox", AX_COLORBOX, 0 }, { "TToolBar", AX_TOOLBAR, 0 }, { "TToolButton", AX_TOOLBUTTON, 0 },
    { "TSpeedButton", AX_SPEEDBUTTON, 0 }, { "TPaintBox", AX_PAINTBOX, 0 }, { "TBitBtn", AX_BITBTN, 0 },
    { "TImage", AX_IMAGE, 0 }, { "TShape", AX_SHAPE, 0 }, { "TTimer", AX_TIMER, 0 }, { "TMainMenu", AX_MAINMENU, 0 },
    { "TPopupMenu", AX_POPUPMENU, 0 }, { "TMenuItem", AX_MENUITEM, 0 }, { "TOpenDialog", AX_OPENDIALOG, 0 },
    { "TSaveDialog", AX_SAVEDIALOG, 0 }, { "TColorDialog", AX_COLORDIALOG, 0 }, { "TFontDialog", AX_FONTDIALOG, 0 },
    { "TFindDialog", AX_FINDDIALOG, 0 }, { "TReplaceDialog", AX_REPLACEDIALOG, 0 }, { "TImageList", AX_IMAGELIST, 0 },
    { "TActionList", AX_ACTIONLIST, 0 }, { "TAction", AX_ACTION, 0 },
    { "TCodeEdit", AX_CODEEDIT, 0 },        /* (in a program that has its unit: axcode.h, gxPascal's CodeEdit) */
    /* made of the others */
    { "TDropDownList", AX_COMBOBOX, VAR_DROPDOWNLIST }, { "TMaskEdit", AX_EDIT, VAR_MASKEDIT },
    { "TRichEdit", AX_MEMO, VAR_RICHEDIT }, { "TStaticText", AX_PANEL, VAR_STATICTEXT },
    { "THLine", AX_BEVEL, VAR_HLINE }, { "TVLine", AX_BEVEL, VAR_VLINE }, { "TLine", AX_SHAPE, VAR_LINE },
    { "TDataControl", AX_PANEL, VAR_DATABAR }, { "TUserControl", AX_PANEL, VAR_USERCONTROL },
    { "TWebBrowser", AX_PANEL, VAR_WEBBROWSER },
    { "TLayout", AX_PANEL, VAR_LAYOUT }, { "TScrollBox", AX_PANEL, VAR_SCROLLBOX },
    { "TPictureBox", AX_PAINTBOX, VAR_PICTUREBOX }, { "TRadioGroup", AX_GROUPBOX, VAR_RADIOGROUP },
    { "TLabeledEdit", AX_EDIT, VAR_LABELEDEDIT }, { "TValueListEditor", AX_STRINGGRID, VAR_VALUELIST },
    { "TDriveComboBox", AX_COMBOBOX, VAR_DRIVELIST }, { "TDirectoryListBox", AX_LISTBOX, VAR_DIRLIST },
    { "TFileListBox", AX_LISTBOX, VAR_FILELIST }, { "TSelectDirectoryDialog", AX_OPENDIALOG, VAR_FOLDERDIALOG },
};

/* the variants' class names (others: their kind's) */
static const char *g_vcl[] = { NULL, "TRadioGroup", "TLabeledEdit", "TValueListEditor", NULL, "THLine", "TVLine",
                               "TStaticText", "TPictureBox", "TMaskEdit", "TRichEdit", "TWebBrowser", "TLayout",
                               "TScrollBox", "TDriveComboBox", "TDirectoryListBox", "TFileListBox",
                               "TSelectDirectoryDialog", "TLine", "TDataControl", "TUserControl" };

AxControl *ax_create_component(const char *class_name, AxControl *parent, const char *name)
{
    if (!class_name)
        return NULL;
    const char *cls = class_name;
    const NComp *comp = ncomp_find(class_name);     /* the .nform word, or Delphi's name */
    if (!comp)
        for (uint32_t i = 0; i < ncomp_count() && !comp; i++)
            if (ieq(ncomp_at(i)->basic, class_name))     /* VB6's */
                comp = ncomp_at(i);
    if (comp)
        cls = comp->name;
    int m = -1;
    for (int i = 0; i < (int)(sizeof(g_map) / sizeof(g_map[0])); i++)
        if (ieq(g_map[i].cls, cls))
            m = i;
    if (m < 0)
        return NULL;
    AxKind kind = g_map[m].kind;
    int variant = g_map[m].variant;
    if (kind != AX_FORM && !parent)
        return NULL;
    if (kind == AX_CODEEDIT && !ax_extra_class[AX_CODEEDIT - AX_EXTRA_FIRST])
        return NULL;
    if (kind == AX_MENUITEM && parent && parent->kind != AX_MAINMENU && parent->kind != AX_POPUPMENU &&
        parent->kind != AX_MENUITEM) {      /* the form's menu bar (.nform's items) */
        AxControl *form = ax_form_of(parent);
        AxControl *menu = form->f->menu;
        if (!menu) {
            menu = ax_create(AX_MAINMENU, form, "MainMenu1");
            ax_set_menu(form, menu);
        }
        parent = menu;
    }
    if (kind == AX_ACTION && parent && parent->kind != AX_ACTIONLIST)
        return NULL;
    AxControl *c = ax_create(kind, kind == AX_FORM ? NULL : parent, name);
    if (!c)
        return NULL;
    c->variant = variant;
    c->vcl = variant < (int)(sizeof(g_vcl) / sizeof(g_vcl[0])) ? g_vcl[variant] : NULL;
    if (ieq(cls, "TCheckBox3"))
        ax_set_allow_grayed(c, 1);
    if (kind == AX_TRACKBAR)                /* the table's range when none is said: 0 to 100 */
        ax_set_max(c, 100);
    switch (variant) {
    case VAR_DROPDOWNLIST:
        ax_set_style(c, AX_CSDROPDOWNLIST);
        break;
    case VAR_STATICTEXT:
        ax_set_bevel_outer(c, AX_BVLOWERED);
        ax_set_alignment(c, AX_TALEFTJUSTIFY);
        ax_set_bounds(c, c->left, c->top, 65, ax_line_height() + 6);
        break;
    case VAR_HLINE:
        ax_set_shape(c, AX_SHTOPLINE);
        ax_set_bounds(c, c->left, c->top, 100, 2);
        break;
    case VAR_VLINE:
        ax_set_shape(c, AX_SHLEFTLINE);
        ax_set_bounds(c, c->left, c->top, 2, 100);
        break;
    case VAR_LINE:
        if (c->cls && c->cls->fini)
            c->cls->fini(c);
        c->cls = &line_class;
        c->cls->init(c);
        ax_set_bounds(c, c->left, c->top, 100, 1);
        break;
    case VAR_DATABAR:
        if (c->cls && c->cls->fini)
            c->cls->fini(c);
        c->cls = &ax_databar_class;
        c->cls->init(c);
        ax_set_caption(c, name ? name : "");
        ax_set_bounds(c, c->left, c->top, 200, ax_line_height() + 8);
        break;
    case VAR_USERCONTROL:
        if (c->cls && c->cls->fini)
            c->cls->fini(c);
        c->cls = &ax_usercontrol_class;
        c->cls->init(c);
        c->bevel_outer = AX_BVNONE;
        c->tab_stop = 0;
        break;
    case VAR_WEBBROWSER:
        ax_set_bevel_outer(c, AX_BVLOWERED);
        ax_set_bounds(c, c->left, c->top, 300, 150);
        break;
    case VAR_LAYOUT:                        /* a grid of one cell until its form says more (ax_layout.c) */
        ax_set_bevel_outer(c, AX_BVNONE);
        ax_layout_init(c, 1, 1);
        break;
    case VAR_SCROLLBOX:
        ax_scroll_box(c);
        break;
    case VAR_PICTUREBOX:
        if (c->cls && c->cls->fini)
            c->cls->fini(c);
        c->cls = &ax_picturebox_class;
        c->cls->init(c);
        break;
    case VAR_RADIOGROUP:
        rg_layout(c);
        break;
    case VAR_LABELEDEDIT: {
        char ln[80];
        snprintf(ln, sizeof(ln), "%s_Label", c->name);
        c->buddy_label = ax_create(AX_LABEL, parent, ln);
        if (c->buddy_label) {
            ax_set_caption(c->buddy_label, c->name);
            ax_set_focus_control(c->buddy_label, c);
        }
        ax_set_bounds(c, c->left, ax_line_height() + 3, c->width, c->height);
        break;
    }
    case VAR_VALUELIST:
        ax_set_col_count(c, 2), ax_set_row_count(c, 2);
        ax_set_fixed_cols(c, 0), ax_set_fixed_rows(c, 1);
        ax_set_cell(c, 0, 0, "Key"), ax_set_cell(c, 1, 0, "Value");
        ax_set_grid_options(c, ax_grid_options(c) | AX_GOEDITING | AX_GOCOLSIZING | AX_GOTABS);
        ax_set_bounds(c, c->left, c->top, 306, 300);
        break;
    case VAR_DRIVELIST:
        ax_set_style(c, AX_CSDROPDOWNLIST);
        ax_set_bounds(c, c->left, c->top, 145, c->height);
        fs_refresh(c);
        break;
    case VAR_DIRLIST:
        ax_on_dbl_click(c, dir_open, NULL);
        fs_refresh(c);
        break;
    case VAR_FILELIST:
        fs_refresh(c);
        break;
    }
    return c;
}

/* ---- the members ---------------------------------------------------------------------------------------------- */

static const NComp *comp_of(const AxControl *c)
{
    if (c->kind == AX_COMBOBOX && c->variant == VAR_DROPDOWNLIST)
        return ncomp_find("TDropDownList");
    return ncomp_find(ax_class_name(c));
}

const NComp *ax_desc_comp(const AxControl *c)
{
    return c ? comp_of(c) : NULL;
}

/* a member by its name in either language; with arguments, the one that takes them (VB6's List and List(i)) */
static const NCMember *find_member(const NComp *comp, const char *name, int nargs)
{
    if (!comp)
        return NULL;
    const NCMember *best = NULL;
    for (int pass = 0; pass < 2; pass++) {
        uint32_t n = 0;
        const NCMember *m = pass ? ncomp_common(comp, &n) : comp->members;
        if (!pass)
            n = comp->nmembers;
        for (uint32_t i = 0; i < n; i++)
            if (ieq(m[i].name, name) || ieq(m[i].basic, name)) {
                int takes = m[i].params && *m[i].params;
                if (takes == (nargs > 0))
                    return &m[i];
                if (!best)
                    best = &m[i];
            }
    }
    return best;
}

/* a member kept: its value given back as its type says */
static int kept_member(AxControl *c, const char *name, const NCMember *m, const AxValue *in, AxValue *out)
{
    if (in) {
        if (m && m->type == NCT_COLOR) {
            char s[16];
            snprintf(s, sizeof(s), "%u", v_color(in));
            kept_set(c, name, s);
        } else if (m && m->type == NCT_BOOL)
            kept_set(c, name, v_bool(in) ? "1" : "0");
        else
            kept_set(c, name, v_str(in));
        return AX_MEMBER_KEPT;
    }
    const char *v = kept_get(c, name);
    switch (m ? m->type : NCT_STR) {
    case NCT_BOOL: out_bool(out, v && atoi(v)); break;
    case NCT_INT: out_int(out, v ? strtoll(v, NULL, 0) : 0); break;
    case NCT_REAL: out_real(out, v ? strtod(v, NULL) : 0); break;
    case NCT_COLOR: out_color(out, v ? (uint32_t)strtoul(v, NULL, 0) : 0); break;
    case NCT_ENUM: out_enum(out, v ? atoi(v) : 0, m->values ? m->values : ""); break;
    default: out_str(out, v ? v : ""); break;
    }
    return AX_MEMBER_KEPT;
}

/* TAlignment in the table's order (left, center, right) and AESXCL's (left, right, center) */
static int align_to_ax(int i) { return i == 1 ? AX_TACENTER : i == 2 ? AX_TARIGHTJUSTIFY : AX_TALEFTJUSTIFY; }
static int align_of_ax(int a) { return a == AX_TACENTER ? 1 : a == AX_TARIGHTJUSTIFY ? 2 : 0; }

static int is_list(const AxControl *c)
{
    return c->kind == AX_LISTBOX || c->kind == AX_CHECKLISTBOX || c->kind == AX_COMBOBOX || c->kind == AX_COLORBOX ||
           c->kind == AX_LISTVIEW || c->kind == AX_TABCONTROL;
}

static int is_range(const AxControl *c)
{
    return c->kind == AX_TRACKBAR || c->kind == AX_PROGRESSBAR || c->kind == AX_UPDOWN || c->kind == AX_SCROLLBAR;
}

static int is_dialog(const AxControl *c)
{
    return c->kind >= AX_OPENDIALOG && c->kind <= AX_REPLACEDIALOG;
}

/* a date's day of the week: 1 Sunday ... 7 Saturday (Delphi's DayOfWeek, VB6's Weekday) */
static int day_of_week(int y, int m, int d)
{
    static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3)
        y--;
    return (y + y / 4 - y / 100 + y / 400 + t[(m + 11) % 12] + d) % 7 + 1;
}

static int days_in(int y, int m)
{
    static const int n[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return m == 2 && ((y % 4 == 0 && y % 100) || y % 400 == 0) ? 29 : n[(m + 11) % 12];
}

/* a tree's node's path: "A/B/C" */
static void node_path(const AxControl *c, AxNode n, char *out, size_t room)
{
    AxNode chain[64];
    int k = 0;
    for (; n >= 0 && k < 64; n = ax_node_parent(c, n))
        chain[k++] = n;
    size_t w = 0;
    out[0] = 0;
    while (k-- > 0 && w < room)
        w += (size_t)snprintf(out + w, room - w, "%s%s", w ? "/" : "", ax_node_text(c, chain[k]));
}

static void tree_walk(const AxControl *c, AxNode n, int *count, char **text, size_t *len)
{
    int kids = ax_node_count(c, n);
    for (int i = 0; i < kids; i++) {
        AxNode k = ax_node_child(c, n, i);
        (*count)++;
        if (text) {
            char path[1024];
            node_path(c, k, path, sizeof(path));
            size_t add = strlen(path) + 1;
            *text = realloc(*text, *len + add + 1);
            if (*len)
                (*text)[(*len)++] = '\n';
            memcpy(*text + *len, path, add);
            *len += add - 1;
        }
        tree_walk(c, k, count, text, len);
    }
}

static AxNode tree_add_path(AxControl *c, const char *path, int n)
{
    AxNode at = -1;
    const char *p = path, *end = path + n;
    while (p < end) {
        const char *s = memchr(p, '/', (size_t)(end - p));
        if (!s)
            s = end;
        char part[256];
        snprintf(part, sizeof(part), "%.*s", (int)(s - p), p);
        AxNode found = -1;
        for (int i = 0, k = ax_node_count(c, at); i < k && found < 0; i++)
            if (!strcmp(ax_node_text(c, ax_node_child(c, at, i)), part))
                found = ax_node_child(c, at, i);
        at = found >= 0 ? found : ax_node_add(c, at, part);
        p = s + 1;
    }
    return at;
}

/* a value list's row for a key; -1 none */
static int vl_row(const AxControl *c, const char *key)
{
    for (int r = 1; r < ax_row_count(c); r++)
        if (!strcmp(ax_cell(c, 0, r), key))
            return r;
    return -1;
}

static int vl_count(const AxControl *c)
{
    int rows = ax_row_count(c) - 1;
    return rows == 1 && !*ax_cell(c, 0, 1) && !*ax_cell(c, 1, 1) ? 0 : rows;
}

static void vl_put(AxControl *c, const char *key, const char *value, int insert)
{
    int r = insert ? -1 : vl_row(c, key);
    if (r < 0) {
        int n = vl_count(c);
        r = n + 1;
        if (r >= ax_row_count(c))
            ax_set_row_count(c, r + 1);
        ax_set_cell(c, 0, r, key);
    }
    ax_set_cell(c, 1, r, value);
}

/* a mask edit's mask: its input characters (Delphi's: 0 9 # L l A a C c), '\' before a literal, ";" its fields */
static int mask_input(char ch) { return strchr("09#LlAaCc", ch) != NULL; }

static void mask_check(const AxControl *c, char *clip, size_t room, int *complete)
{
    const char *mask = kept_or(c, "EditMask", ""), *t = ax_text(c);
    size_t w = 0;
    *complete = 1;
    for (const char *m = mask; *m && *m != ';'; m++) {
        if (*m == '\\' && m[1]) {
            m++;
            if (*t)
                t++;
            continue;
        }
        if (*m == '!' || *m == '>' || *m == '<')
            continue;
        if (!mask_input(*m)) {              /* a literal: in the text, not in ClipText */
            if (*t)
                t++;
            continue;
        }
        char ch = *t ? *t++ : 0;
        int blank = !ch || ch == ' ' || ch == '_';
        if (blank && strchr("0LAC", *m))
            *complete = 0;
        if (!blank && w + 1 < room)
            clip[w++] = ch;
    }
    if (!*mask) {                           /* no mask: the text as it is */
        snprintf(clip, room, "%s", ax_text(c));
        return;
    }
    clip[w] = 0;
}

/* text through the mask: its characters into the input places, the literals between them ("5551234" with
 * "000-0000": "555-1234"); a literal the text has already is taken as it is */
static void mask_format(const char *mask, const char *t, char *out, size_t room)
{
    size_t w = 0;
    for (const char *m = mask; *m && *m != ';' && *t && w + 1 < room; m++) {
        if (*m == '!' || *m == '>' || *m == '<')
            continue;
        int lit = *m == '\\' && m[1] ? (m++, 1) : !mask_input(*m);
        if (lit) {
            out[w++] = *m;
            if (*t == *m)
                t++;
        } else
            out[w++] = *t++;
    }
    out[w] = 0;
}

static int arg_int(const AxValue *args, int nargs, int i, int dflt) { return i < nargs ? (int)v_int(&args[i]) : dflt; }
static const char *arg_str(const AxValue *args, int nargs, int i) { return i < nargs ? v_str(&args[i]) : ""; }

/* ---- the VCL's common members beyond the table: a form file's (Align, Anchors, ModalResult, a form's Position...),
 *      and C++Builder's and Delphi's programs' ---------------------------------------------------------------- */

/* "Ctrl+O", or Delphi's TShortCut number (scCtrl 0x4000, scShift 0x2000, scAlt 0x8000, a virtual key) */
static const char *shortcut_text(const AxValue *v, char *buf, size_t room)
{
    if (v->type == AXV_STR && v->s && !isdigit((unsigned char)v->s[0]))
        return v->s;
    long long n = v_int(v);
    int key = (int)(n & 0xFF);
    char k[16];
    if (!n)
        return "";
    if (key >= 0x70 && key <= 0x7B)
        snprintf(k, sizeof(k), "F%d", key - 0x6F);
    else if (key == 0x2E)
        snprintf(k, sizeof(k), "Del");
    else if (key == 0x2D)
        snprintf(k, sizeof(k), "Ins");
    else if (key == 0x0D)
        snprintf(k, sizeof(k), "Enter");
    else if (key == 0x1B)
        snprintf(k, sizeof(k), "Esc");
    else
        snprintf(k, sizeof(k), "%c", key);
    snprintf(buf, room, "%s%s%s%s", n & 0x4000 ? "Ctrl+" : "", n & 0x2000 ? "Shift+" : "", n & 0x8000 ? "Alt+" : "", k);
    return buf;
}

/* a set: "[akLeft, akTop]" or "akLeft,akTop" -- each word's bit by its index in words (its prefix aside) */
static int set_bits(const AxValue *v, const char *words, const int *bits)
{
    if (v->type != AXV_STR)
        return (int)v_int(v);
    int r = 0;
    for (const char *p = v->s ? v->s : ""; *p;) {
        while (*p == '[' || *p == ',' || *p == ' ')
            p++;
        size_t n = strcspn(p, ",] ");
        if (!n)
            break;
        char w[48];
        snprintf(w, sizeof(w), "%.*s", (int)n, p);
        int i = v_enum(&(AxValue){ AXV_STR, 0, 0, w }, words);
        if (i >= 0)
            r |= bits ? bits[i] : 1 << i;
        p += n;
    }
    return r;
}

static int shadow_int(AxControl *c, const char *m, const AxValue *in, AxValue *out, int v)
{
    char s[24];
    if (in) {
        snprintf(s, sizeof(s), "%d", v);
        kept_set(c, m, s);
    } else
        out_int(out, strtol(kept_or(c, m, "0"), NULL, 10));
    return AX_MEMBER_OK;
}

/* (A13) the members of ax_more.c: of the kinds KD, a number, or a word of its words; and those nothing here shows, kept
 * as they are said (dflt: what they are till then) */
#define KD(k) (1ull << (k))
#define KD_TEXT (KD(AX_EDIT) | KD(AX_MEMO))
#define KD_LIST (KD(AX_LISTBOX) | KD(AX_CHECKLISTBOX))
#define KD_TABS (KD(AX_TABCONTROL) | KD(AX_PAGECONTROL))
#define KD_GRIDS (KD(AX_STRINGGRID) | KD(AX_DRAWGRID))
#define KD_DATES (KD(AX_MONTHCALENDAR) | KD(AX_DATETIMEPICKER))
#define KD_SEEN (~0ull)                     /* (all 64 below AX_TIMER: 1 << 64 is undefined) */
static int more_prop(AxControl *c, const char *m, const AxValue *in, AxValue *out)
{
    static const struct { const char *n; int which; const char *words; unsigned long long kinds; } t[] = {
        { "Layout", AM_LAYOUT, "top|center|bottom", KD(AX_LABEL) },
        { "VerticalAlignment", AM_LAYOUT, "aligntop|verticalcenter|alignbottom", KD(AX_PANEL) },
        { "Transparent", AM_TRANSPARENT, NULL, KD(AX_LABEL) },
        { "ShowAccelChar", AM_SHOWACCEL, NULL, KD(AX_LABEL) },
        { "BevelInner", AM_BEVELINNER, "none|lowered|raised|space", KD(AX_PANEL) },
        { "BevelWidth", AM_BEVELWIDTH, NULL, KD(AX_PANEL) },
        { "BorderWidth", AM_BORDERWIDTH, NULL, KD(AX_PANEL) },
        { "BorderStyle", AM_BORDER, "none|single", KD(AX_PANEL) | KD_TEXT | KD_LIST },
        { "AutoSelect", AM_AUTOSELECT, NULL, KD(AX_EDIT) },
        { "CharCase", AM_CHARCASE, "normal|uppercase|lowercase", KD_TEXT | KD(AX_COMBOBOX) },
        { "NumbersOnly", AM_NUMBERSONLY, NULL, KD(AX_EDIT) },
        { "AutoComplete", AM_AUTOCOMPLETE, NULL, KD(AX_COMBOBOX) },
        { "ExtendedSelect", AM_EXTSELECT, NULL, KD_LIST },
        { "Columns", AM_COLUMNS, NULL, KD(AX_LISTBOX) },
        { "Style", AM_OWNERDRAW, "standard|ownerdrawfixed|ownerdrawvariable|virtual|virtualownerdraw", KD_LIST },
        { "ShowCaption", AM_SHOWCAPTION, NULL, KD(AX_PANEL) },
        { "TickMarks", AM_TICKMARKS, "bottomright|topleft|both", KD(AX_TRACKBAR) },
        { "TickStyle", AM_TICKSTYLE, "none|auto|manual", KD(AX_TRACKBAR) },
        { "SelStart", AM_SELSTART, NULL, KD(AX_TRACKBAR) }, { "SelEnd", AM_SELEND, NULL, KD(AX_TRACKBAR) },
        { "State", AM_PBSTATE, "normal|error|paused", KD(AX_PROGRESSBAR) },
        { "Thousands", AM_THOUSANDS, NULL, KD(AX_UPDOWN) },
        { "AlignButton", AM_ALIGNLEFT, "right|left", KD(AX_UPDOWN) },
        { "ArrowKeys", AM_ARROWKEYS, NULL, KD(AX_UPDOWN) },
        { "Beveled", AM_BEVELED, NULL, KD(AX_SPLITTER) },
        { "AutoSnap", AM_AUTOSNAP, NULL, KD(AX_SPLITTER) },
        { "ResizeStyle", AM_LIVE, "none|line|update|pattern", KD(AX_SPLITTER) },
        { "TabPosition", AM_TABPOS, "top|bottom|left|right", KD_TABS },
        { "Style", AM_TABSTYLE, "tabs|buttons|flatbuttons", KD_TABS },
        { "MultiLine", AM_MULTILINE, NULL, KD_TABS },
        { "HotTrack", AM_HOTTRACK, NULL, KD_TABS },
        { "TabHeight", AM_TABHEIGHT, NULL, KD_TABS }, { "TabWidth", AM_TABWIDTH, NULL, KD_TABS },
        { "TabHidden", AM_TABHIDDEN, NULL, KD(AX_TABSHEET) },
        { "Wrapable", AM_WRAPABLE, NULL, KD(AX_TOOLBAR) }, { "List", AM_LIST, NULL, KD(AX_TOOLBAR) },
        { "EdgeBorders", AM_EDGES, NULL, KD(AX_TOOLBAR) },
        { "MinDate", AM_MINDATE, NULL, KD_DATES }, { "MaxDate", AM_MAXDATE, NULL, KD_DATES },
        { "EndDate", AM_ENDDATE, NULL, KD(AX_MONTHCALENDAR) }, { "MultiSelect", AM_MULTISELECT, NULL, KD(AX_MONTHCALENDAR) },
        { "NoToday", AM_NOTODAY, NULL, KD_DATES }, { "NoTodayCircle", AM_NOTODAYCIRCLE, NULL, KD_DATES },
        { "WeekNumbers", AM_WEEKNUMBERS, NULL, KD_DATES },
        { "ShowCheckbox", AM_SHOWCHECK, NULL, KD(AX_DATETIMEPICKER) }, { "Unchecked", AM_UNCHECKED, NULL, KD(AX_DATETIMEPICKER) },
        { "DateMode", AM_UPDOWN, "combobox|updown", KD(AX_DATETIMEPICKER) },
        { "Transparent", AM_TRANSPARENT, NULL, KD(AX_IMAGE) },
        { "ScrollBars", AM_GRIDBARS, "none|horizontal|vertical|both", KD_GRIDS },
        { "GridLineWidth", AM_GRIDLINE, NULL, KD_GRIDS },
        { "Padding.Left", AM_PADLEFT, NULL, KD_SEEN }, { "Padding.Top", AM_PADTOP, NULL, KD_SEEN },
        { "Padding.Right", AM_PADRIGHT, NULL, KD_SEEN }, { "Padding.Bottom", AM_PADBOTTOM, NULL, KD_SEEN },
        { "AlignWithMargins", AM_WITHMARGINS, NULL, KD_SEEN },
        { "Margins.Left", AM_MARLEFT, NULL, KD_SEEN }, { "Margins.Top", AM_MARTOP, NULL, KD_SEEN },
        { "Margins.Right", AM_MARRIGHT, NULL, KD_SEEN }, { "Margins.Bottom", AM_MARBOTTOM, NULL, KD_SEEN },
        { "Constraints.MinWidth", AM_MINW, NULL, KD_SEEN }, { "Constraints.MinHeight", AM_MINH, NULL, KD_SEEN },
        { "Constraints.MaxWidth", AM_MAXW, NULL, KD_SEEN }, { "Constraints.MaxHeight", AM_MAXH, NULL, KD_SEEN },
        { "DragMode", AM_DRAGMODE, "manual|automatic", KD_SEEN },
        { "BorderIcons", AM_BORDERICONS, NULL, KD(AX_FORM) },
        { "Layout", AM_GLYPHLAYOUT, "glyphleft|glyphright|glyphtop|glyphbottom", KD(AX_BITBTN) | KD(AX_SPEEDBUTTON) },
        { "Margin", AM_MARGIN, NULL, KD(AX_BITBTN) | KD(AX_SPEEDBUTTON) },
        { "Spacing", AM_SPACING, NULL, KD(AX_BITBTN) | KD(AX_SPEEDBUTTON) },
        { "NumGlyphs", AM_NUMGLYPHS, NULL, KD(AX_BITBTN) | KD(AX_SPEEDBUTTON) },
    };
    static const struct { const char *n; int dflt; } kept[] = {
        { "HideSelection", 1 }, { "AutoComplete", 1 }, { "AutoDropDown", 0 }, { "ParentBackground", 1 }, { "FullRepaint", 1 }, { "DoubleBuffered", 0 }, { "HelpContext", 0 }, { "BiDiMode", 0 }, { "Smooth", 0 }, { "Tracking", 1 }, { "IncrementalDisplay", 0 }, { "AutoHint", 0 }, { "ThumbLength", 20 },
        { "ParentDoubleBuffered", 1 }, { "ParentBiDiMode", 1 }, { "DragKind", 0 }, { "HelpType", 1 }, { "AlphaBlend", 0 }, { "AlphaBlendValue", 255 }, { "TransparentColor", 0 },
        { "Scaled", 1 },
    };
    /* Delphi's words for some of them */
    static const struct { const char *n, *is; unsigned long long kinds; } nots[] = {
        { "TabVisible", "TabHidden", KD(AX_TABSHEET) }, { "ShowToday", "NoToday", KD_DATES },
        { "ShowTodayCircle", "NoTodayCircle", KD_DATES }, { "Checked", "Unchecked", KD(AX_DATETIMEPICKER) } };
    unsigned long long kd = (unsigned)c->kind < 64 ? KD(c->kind) : 0;
    for (size_t i = 0; i < sizeof(nots) / sizeof(nots[0]); i++)
        if ((nots[i].kinds & kd) && ieq(m, nots[i].n)) {
            AxValue v = { 0 };
            if (in) {
                v.type = AXV_INT, v.i = !v_bool(in);
                return more_prop(c, nots[i].is, &v, NULL);
            }
            int r = more_prop(c, nots[i].is, NULL, &v);
            out_bool(out, !v.i);
            return r;
        }
    if (kd && (ieq(m, "ShowHint") || ieq(m, "ParentShowHint"))) {
        int parent = m[0] == 'P' || m[0] == 'p';
        if (in)
            ax_more_put(c, AM_SHOWHINT, !parent ? v_bool(in) : v_bool(in) ? -1 : ax_shows_hint(c));
        else
            out_bool(out, parent ? ax_more(c, AM_SHOWHINT) < 0 : ax_shows_hint(c));
        return AX_MEMBER_OK;
    }
    if (kd && ieq(m, "HelpKeyword"))
        return kept_member(c, "HelpKeyword", NULL, in, out);
    if (kd && ieq(m, "HelpType") && in && in->type == AXV_STR) {
        kept_set(c, "HelpType", v_enum(in, "keyword|context") ? "1" : "0");
        return AX_MEMBER_KEPT;
    }
    if (ieq(m, "BorderIcons") && c->kind == AX_FORM && in && in->type == AXV_STR) {
        ax_more_set(c, AM_BORDERICONS, set_bits(in, "systemmenu|minimize|maximize|help", NULL));
        return AX_MEMBER_OK;
    }
    if (ieq(m, "EdgeBorders") && c->kind == AX_TOOLBAR && in && in->type == AXV_STR) {
        ax_more_set(c, AM_EDGES, set_bits(in, "ebleft|ebtop|ebright|ebbottom", NULL));
        return AX_MEMBER_OK;
    }
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        if (!(t[i].kinds & kd) || !ieq(m, t[i].n))
            continue;
        if (in) {
            int v = t[i].words ? v_enum(in, t[i].words) : in->type == AXV_STR ? v_bool(in) : (int)v_int(in);
            if (t[i].which == AM_MINDATE || t[i].which == AM_MAXDATE || t[i].which == AM_ENDDATE) {
                int a = 0, b = 0, e = 0;    /* 20261230, "2026-12-30", or a TDateTime: 46386 */
                if (in->type == AXV_STR)
                    v = sscanf(v_str(in), "%d-%d-%d", &a, &b, &e) == 3 ? a * 10000 + b * 100 + e : 0;
                else if (v < 1000000)
                    v = v ? day_ymd(v) : 0;
            }
            if (v < 0 && (t[i].words || (t[i].which != AM_MARGIN && t[i].which != AM_SELSTART && t[i].which != AM_SELEND)))
                return AX_MEMBER_BADVALUE;
            ax_more_set(c, t[i].which, v);
        } else {
            int v = ax_more(c, t[i].which);
            if (t[i].which == AM_AUTOCOMPLETE)      /* (not said: the VCL's True, but nothing is finished) */
                v = v != 0;
            if (v < 0 && t[i].words)        /* (not said: a panel's caption is in its middle, a panel has no border) */
                v = t[i].which == AM_LAYOUT && c->kind == AX_PANEL ? 1 : t[i].which == AM_BORDER && c->kind != AX_PANEL ? 1 : 0;
            if (t[i].words)
                out_enum(out, v, t[i].words);
            else
                out_int(out, v);
        }
        return AX_MEMBER_OK;
    }
    for (size_t i = 0; kd && i < sizeof(kept) / sizeof(kept[0]); i++) {
        if (!ieq(m, kept[i].n))
            continue;
        char s[24];
        if (in) {
            snprintf(s, sizeof(s), "%d", in->type == AXV_STR ? v_bool(in) : (int)v_int(in));
            kept_set(c, kept[i].n, s);
            return AX_MEMBER_KEPT;
        }
        snprintf(s, sizeof(s), "%d", kept[i].dflt);
        out_int(out, strtol(kept_or(c, kept[i].n, s), NULL, 10));
        return AX_MEMBER_OK;
    }
    return AX_MEMBER_NONE;
}

static int vcl_prop(AxControl *c, const char *m, const AxValue *in, AxValue *out)
{
#define IS(n) ieq(m, n)
    AxKind k = c->kind;
    struct { const char *n; void (*set)(AxControl *, int); int (*get)(const AxControl *); const char *words; int kinds; } t[] = {
        /* kinds: 0 any; 1 a form; 2 a combo box; 3 a list; 4 a range; 5 a tool or speed button; 6 a list view;
         * 7 a status bar; 8 a bit button; 9 a scroll bar; 10 a check box; 11 a menu item; 12 a tool bar */
        { "Align", ax_set_align, ax_align, "none|top|bottom|left|right|client", 0 },
        { "BevelOuter", ax_set_bevel_outer, ax_bevel_outer, "none|lowered|raised|space", 0 },
        { "Default", ax_set_default, ax_default, NULL, 0 },
        { "Cancel", ax_set_cancel, ax_cancel, NULL, 0 },
        { "ModalResult", ax_set_modal_result, ax_modal_result, "none|ok|cancel|abort|retry|ignore|yes|no|close", 0 },
        { "AutoSize", ax_set_auto_size, ax_auto_size, NULL, 0 },
        { "BorderStyle", ax_set_border_style, ax_border_style, "none|single|sizeable|dialog|toolwindow|sizetoolwin", 1 },
        { "WindowState", ax_set_window_state, ax_window_state, "normal|minimized|maximized", 1 },
        { "FormStyle", ax_set_form_style, ax_form_style, "normal|mdichild|mdiform|stayontop", 1 },
        { "Position", ax_set_form_position, ax_form_position,
          "designed|default|defaultposonly|defaultsizeonly|screencenter|desktopcenter|mainformcenter|ownerformcenter", 1 },
        { "KeyPreview", ax_set_key_preview, NULL, NULL, 1 },
        { "Style", ax_set_style, ax_style, "dropdown|simple|dropdownlist|ownerdrawfixed|ownerdrawvariable", 2 },
        { "DropDownCount", ax_set_drop_down_count, ax_drop_down_count, NULL, 2 },
        { "DroppedDown", ax_set_dropped_down, ax_dropped_down, NULL, 2 },
        { "Sorted", ax_set_sorted, ax_sorted, NULL, 3 },
        { "ItemHeight", ax_set_item_height, ax_item_height, NULL, 3 },
        { "TopIndex", ax_set_top_index, ax_top_index, NULL, 3 },
        { "Orientation", ax_set_orientation, ax_orientation, "horizontal|vertical", 4 },
        { "Frequency", ax_set_frequency, ax_frequency, NULL, 4 },
        { "Increment", ax_set_increment, ax_increment, NULL, 4 },
        { "Wrap", ax_set_wrap, ax_wrap, NULL, 4 },
        { "LineSize", ax_set_line_size, ax_line_size, NULL, 4 },
        { "PageSize", ax_set_page_size, ax_track_page, NULL, 4 },
        { "SmallChange", ax_set_small_change, ax_small_change, NULL, 4 },
        { "LargeChange", ax_set_large_change, ax_large_change, NULL, 4 },
        { "Step", ax_set_step, ax_step, NULL, 4 },
        { "MinSize", ax_set_min_size, ax_min_size, NULL, 14 },
        { "Down", ax_set_down, ax_down, NULL, 5 },
        { "GroupIndex", ax_set_group_index, NULL, NULL, 5 },
        { "Grouped", ax_set_grouped, ax_grouped, NULL, 5 },
        { "AllowAllUp", ax_set_allow_all_up, ax_allow_all_up, NULL, 5 },
        { "Flat", ax_set_flat, NULL, NULL, 5 },
        { "ViewStyle", ax_set_view_style, NULL, "icon|smallicon|list|report", 6 },
        { "RowSelect", ax_set_row_select, NULL, NULL, 6 },
        { "GridLines", ax_set_grid_lines, NULL, NULL, 6 },
        { "OwnerData", ax_set_owner_data, ax_owner_data, NULL, 6 },
        { "SimplePanel", ax_set_simple_panel, NULL, NULL, 7 },
        { "SizeGrip", ax_set_size_grip, NULL, NULL, 7 },
        { "Kind", ax_set_bitbtn_kind, NULL, "custom|ok|cancel|help|yes|no|close|abort|retry|ignore|all", 8 },
        { "Kind", ax_set_sb_kind, ax_orientation, "horizontal|vertical", 9 },
        { "State", ax_set_state, ax_state, "unchecked|checked|grayed", 10 },
        { "AllowGrayed", ax_set_allow_grayed, ax_allow_grayed, NULL, 10 },
        { "RadioItem", ax_set_radio_item, NULL, NULL, 11 },
        { "Style", ax_set_button_style, ax_button_style, "button|check|dropdown|separator|divider", 15 },
        { "ShowCaptions", ax_set_show_captions, ax_show_captions, NULL, 12 },
        { "ImageIndex", ax_set_image_index, ax_image_index, NULL, 0 },
        { "MaxLength", ax_set_max_length, ax_max_length, NULL, 0 },
        { "ScrollBars", ax_set_scroll_bars, ax_scroll_bars, "none|horizontal|vertical|both", 13 },
        { "WantTabs", ax_set_want_tabs, ax_want_tabs, NULL, 13 },
        { "WantReturns", ax_set_want_returns, ax_want_returns, NULL, 13 },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        if (!IS(t[i].n))
            continue;
        int kinds = t[i].kinds, ok = kinds == 0 || (kinds == 1 && k == AX_FORM) ||
            (kinds == 2 && k == AX_COMBOBOX) || (kinds == 3 && is_list(c)) || (kinds == 4 && is_range(c)) ||
            (kinds == 5 && (k == AX_TOOLBUTTON || k == AX_SPEEDBUTTON)) || (kinds == 6 && k == AX_LISTVIEW) ||
            (kinds == 7 && k == AX_STATUSBAR) || (kinds == 8 && k == AX_BITBTN) || (kinds == 9 && k == AX_SCROLLBAR) ||
            (kinds == 10 && (k == AX_CHECKBOX || (k == AX_CHECKLISTBOX && t[i].set == ax_set_allow_grayed))) || (kinds == 11 && k == AX_MENUITEM) || (kinds == 12 && k == AX_TOOLBAR) ||
            (kinds == 13 && k == AX_MEMO) || (kinds == 14 && k == AX_SPLITTER) || (kinds == 15 && k == AX_TOOLBUTTON);
        if (!ok)
            continue;
        if (in) {
            int v = t[i].words ? v_enum(in, t[i].words) : in->type == AXV_STR ? v_bool(in) : (int)v_int(in);
            if (t[i].words && v < 0)
                return AX_MEMBER_BADVALUE;
            t[i].set(c, v);
            if (!t[i].get)
                shadow_int(c, m, in, NULL, v);
        } else if (t[i].get) {
            int v = t[i].get(c);
            if (t[i].words)
                out_enum(out, v, t[i].words);
            else
                out_int(out, v);
        } else
            shadow_int(c, m, NULL, out, 0);
        return AX_MEMBER_OK;
    }
    if (IS("Format") && k == AX_DATETIMEPICKER) {
        if (in)
            ax_set_date_format(c, v_str(in));
        else
            out_str(out, ax_date_format(c));
        return AX_MEMBER_OK;
    }
    if (IS("Columns") && c->variant == VAR_RADIOGROUP) {
        if (in) {
            if (v_int(in) < 1)
                return AX_MEMBER_BADVALUE;
            ax_more_put(c, AM_COLUMNS, (int)v_int(in));
            rg_layout(c);
        } else
            out_int(out, ax_more(c, AM_COLUMNS) > 1 ? ax_more(c, AM_COLUMNS) : 1);
        return AX_MEMBER_OK;
    }
    if (IS("FixedColor") && (k == AX_STRINGGRID || k == AX_DRAWGRID)) {
        if (in)                             /* (clBtnFace: the system's own header) */
            ax_more_set(c, AM_FIXEDCOLOR, v_color(in) == AX_CLBTNFACE || v_color(in) == AX_CLNONE ? -1 : (int)v_color(in));
        else
            out_color(out, ax_more(c, AM_FIXEDCOLOR) == -1 ? AX_CLBTNFACE : (uint32_t)ax_more(c, AM_FIXEDCOLOR));
        return AX_MEMBER_OK;
    }
    if (IS("AutoScroll") && (k == AX_FORM || c->variant == VAR_SCROLLBOX)) {
        if (in)
            ax_set_auto_scroll(c, v_bool(in));
        else
            out_bool(out, ax_auto_scroll(c));
        return AX_MEMBER_OK;
    }
    if ((k == AX_FORM || c->variant == VAR_SCROLLBOX) && (!strncasecmp(m, "HorzScrollBar.", 14) || !strncasecmp(m, "VertScrollBar.", 14))) {
        const char *w = m + 14;
        int vert = m[0] == 'V' || m[0] == 'v', n = in ? (in->type == AXV_STR ? v_bool(in) : (int)v_int(in)) : 0;
        if (ieq(w, "Position"))
            in ? ax_set_scroll_pos(c, vert, n) : out_int(out, ax_scroll_pos(c, vert));
        else if (ieq(w, "Range"))
            in ? ax_set_scroll_range(c, vert, n) : out_int(out, ax_scroll_range(c, vert));
        else if (ieq(w, "Visible"))
            in ? ax_set_scroll_visible(c, vert, n) : out_bool(out, ax_scroll_visible(c, vert));
        else if (ieq(w, "Increment"))
            in ? ax_set_scroll_increment(c, vert, n) : out_int(out, ax_scroll_increment(c, vert));
        else if (ieq(w, "IsScrollBarVisible")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_bool(out, ax_scroll_shown(c, vert));
        } else
            return kept_member(c, m, NULL, in, out);
        return AX_MEMBER_OK;
    }
    if (k == AX_TOOLBAR && (IS("ButtonWidth") || IS("ButtonHeight"))) {
        int wide = IS("ButtonWidth");
        if (in)
            ax_set_button_size(c, wide ? (int)v_int(in) : ax_button_width(c), wide ? ax_button_height(c) : (int)v_int(in));
        else
            out_int(out, wide ? ax_button_width(c) : ax_button_height(c));
        return AX_MEMBER_OK;
    }
    if ((IS("Cursor") || IS("DragCursor")) && !AX_NONVISUAL(k)) {     /* a number, or Delphi's name */
        static const struct { const char *n; int v; } crs[] = {
            { "crDefault", AX_CRDEFAULT }, { "crArrow", AX_CRARROW }, { "crCross", AX_CRCROSS }, { "crIBeam", AX_CRIBEAM },
            { "crSizeNESW", AX_CRSIZENESW }, { "crSizeNS", AX_CRSIZENS }, { "crSizeNWSE", AX_CRSIZENWSE },
            { "crSizeWE", AX_CRSIZEWE }, { "crUpArrow", AX_CRUPARROW }, { "crHourGlass", AX_CRHOURGLASS },
            { "crHSplit", AX_CRHSPLIT }, { "crVSplit", AX_CRVSPLIT }, { "crNo", AX_CRNO }, { "crNoDrop", AX_CRNODROP }, { "crDrag", AX_CRDRAG }, { "crMultiDrag", -16 }, { "crSQLWait", -17 },
            { "crAppStart", AX_CRAPPSTART }, { "crHelp", AX_CRHELP }, { "crHandPoint", AX_CRHANDPOINT },
            { "crSize", AX_CRSIZEALL }, { "crSizeAll", AX_CRSIZEALL } };
        int n = in ? (int)v_int(in) : 0;
        if (in && in->type == AXV_STR)
            for (size_t i = 0; i < sizeof(crs) / sizeof(crs[0]); i++)
                if (ieq(v_str(in), crs[i].n))
                    n = crs[i].v;
        if (IS("DragCursor"))
            in ? ax_more_put(c, AM_DRAGCURSOR, n) : (out_int(out, ax_more(c, AM_DRAGCURSOR)), 0);
        else if (in)
            ax_set_cursor(c, n);
        else
            out_int(out, ax_cursor(c));
        return AX_MEMBER_OK;
    }
    if (IS("Anchors")) {
        static const int bits[] = { AX_AKLEFT, AX_AKTOP, AX_AKRIGHT, AX_AKBOTTOM };
        if (in)
            ax_set_anchors(c, set_bits(in, "left|top|right|bottom", bits));
        else
            out_int(out, ax_anchors(c));
        return AX_MEMBER_OK;
    }
    if (IS("Options") && (k == AX_STRINGGRID || k == AX_DRAWGRID)) {
        static const int bits[] = { AX_GOFIXEDVERTLINE, AX_GOFIXEDHORZLINE, AX_GOVERTLINE, AX_GOHORZLINE,
                                    AX_GORANGESELECT, AX_GODRAWFOCUSSELECTED, AX_GOCOLSIZING, AX_GOEDITING, AX_GOTABS,
                                    AX_GOROWSELECT, AX_GOALWAYSSHOWEDITOR };
        if (in)
            ax_set_grid_options(c, set_bits(in, "fixedvertline|fixedhorzline|vertline|horzline|rangeselect|"
                                                "drawfocusselected|colsizing|editing|tabs|rowselect|alwaysshoweditor", bits));
        else
            out_int(out, ax_grid_options(c));
        return AX_MEMBER_OK;
    }
    if (IS("PasswordChar") && k == AX_EDIT) {
        if (in) {
            const char *s = in->type == AXV_STR ? v_str(in) : NULL;
            ax_set_password_char(c, s ? (unsigned char)s[0] : (uint32_t)v_int(in));
        } else {
            char s[2] = { (char)ax_password_char(c), 0 };
            out_str(out, s);
        }
        return AX_MEMBER_OK;
    }
    if (IS("ShortCut") && k == AX_MENUITEM) {
        char buf[32];
        if (in)
            ax_set_short_cut(c, shortcut_text(in, buf, sizeof(buf)));
        else
            out_str(out, ax_short_cut(c));
        return AX_MEMBER_OK;
    }
    if ((IS("ClientWidth") || IS("ClientHeight")) && !AX_NONVISUAL(k)) {
        if (in)
            ax_set_client_size(c, IS("ClientWidth") ? (int)v_int(in) : ax_client_width(c),
                               IS("ClientHeight") ? (int)v_int(in) : ax_client_height(c));
        else
            out_int(out, IS("ClientWidth") ? ax_client_width(c) : ax_client_height(c));
        return AX_MEMBER_OK;
    }
    if (IS("Interval") && k == AX_TIMER) {
        if (in)
            ax_set_interval(c, (int)v_int(in));
        else
            out_int(out, ax_interval(c));
        return AX_MEMBER_OK;
    }
    if (AX_EDIT_OPS(c)) {                       /* TCodeEdit's own (ax_code.c) */
        char s[600] = "";
        if (AX_EDIT_OPS(c)->prop(c, m, in ? v_str(in) : NULL, s, sizeof(s))) {
            if (!in)
                out_str(out, s);
            return AX_MEMBER_OK;
        }
    }
    if (IS("ReadOnly") && (k == AX_MEMO || k == AX_CODEEDIT)) {
        if (in)
            ax_set_read_only(c, v_bool(in));
        else
            out_bool(out, ax_read_only(c));
        return AX_MEMBER_OK;
    }
    if (IS("Lines") && (k == AX_MEMO || k == AX_CODEEDIT)) {        /* TMemo.Lines: the text, a line each */
        if (in)
            ax_set_text(c, v_str(in));
        else
            out_str(out, ax_text(c));
        return AX_MEMBER_OK;
    }
    return AX_MEMBER_NONE;
#undef IS
}

/* a property: got (in NULL) or set */
/* the words of VB6's drawing a form has too (the others are asked for without making it a surface) */
static int surface_word(const char *m)
{
    static const char *const words[] = { "ForeColor", "FillColor", "FillStyle", "DrawWidth", "DrawStyle", "DrawMode", "AutoRedraw",
        "CurrentX", "CurrentY", "ScaleWidth", "ScaleHeight", "ScaleMode", "FontName", "FontSize", "FontBold", "FontItalic",
        "FontUnderline", "FontStrikethru", "Cls", "PSet", "Line", "Circle", "Print", "TextWidth", "TextHeight", "Point" };
    for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++)
        if (!strcmp(m, words[i]))
            return 1;
    return 0;
}

static void font_limits(AxControl *c)       /* a font dialog's, with its Options' limitsize */
{
    int bits = atoi(kept_or(c, "Options", "4")), on = bits & 0x2000;
    ax_set_font_limits(c, on ? atoi(kept_or(c, "MinFontSize", "0")) : 0, on ? atoi(kept_or(c, "MaxFontSize", "0")) : 0,
                       (bits & 4) != 0);
}

static int prop(AxControl *c, const char *m, const NCMember *mem, const AxValue *args, int nargs, const AxValue *in,
                AxValue *out)
{
#define IS(n) ieq(m, n)
    AxKind k = c->kind;
    int v = c->variant;
    int more = more_prop(c, m, in, out);
    if (more != AX_MEMBER_NONE)
        return more;

    /* every control's */
    if (IS("Name")) {
        if (in)
            return AX_MEMBER_READONLY;
        out_str(out, c->name);
        return AX_MEMBER_OK;
    }
    if (IS("Enabled")) {
        if (in) {
            ax_set_enabled(c, v_bool(in));
            if (c->buddy_label)
                ax_set_enabled(c->buddy_label, v_bool(in));
        } else
            out_bool(out, ax_enabled(c));
        return AX_MEMBER_OK;
    }
    if (IS("Visible")) {
        if (in) {
            ax_set_visible(c, v_bool(in));
            if (c->buddy_label)
                ax_set_visible(c->buddy_label, v_bool(in));
        } else
            out_bool(out, ax_visible(c));
        return AX_MEMBER_OK;
    }
    if (IS("Index")) {                      /* VB6's: a control array's index (none here: 0) */
        if (in)
            return AX_MEMBER_READONLY;
        out_int(out, 0);
        return AX_MEMBER_OK;
    }
    if (IS("Tag")) {                        /* a number; VB6's is a text, kept beside it */
        const char *s = in ? NULL : kept_or(c, "Tag", NULL);
        if (in) {
            ax_set_tag(c, (intptr_t)v_int(in));
            kept_set(c, "Tag", in->type == AXV_STR ? v_str(in) : NULL);
        } else {
            if (s && *s && out)
                out_str(out, s);
            if (out)
                out->type = AXV_INT, out->i = (long long)ax_tag(c), out->r = (double)out->i;
        }
        return AX_MEMBER_OK;
    }
    if ((IS("Left") || IS("Top") || IS("Width") || IS("Height") || IS("Length")) && k != AX_IMAGELIST) {
        if (AX_NONVISUAL(k))
            return AX_MEMBER_NONE;
        int len = IS("Length"), w = IS("Width") || (len && v == VAR_HLINE), h = IS("Height") || (len && v == VAR_VLINE);
        if (in) {
            int n = (int)v_int(in);
            if (IS("Left"))
                ax_set_left(c, n);
            else if (IS("Top"))
                ax_set_top(c, n);
            else if (w)
                ax_set_width(c, n);
            else if (h)
                ax_set_height(c, n);
        } else
            out_int(out, IS("Left") ? ax_left(c) : IS("Top") ? ax_top(c) : w ? ax_width(c) : ax_height(c));
        return AX_MEMBER_OK;
    }
    if (IS("TabOrder") || IS("TabStop")) {
        if (in)
            IS("TabOrder") ? ax_set_tab_order(c, (int)v_int(in)) : ax_set_tab_stop(c, v_bool(in));
        else
            out_int(out, IS("TabOrder") ? ax_tab_order(c) : ax_tab_stop(c));
        return AX_MEMBER_OK;
    }

    /* text */
    if (IS("Caption") || IS("Text")) {
        if (k == AX_LISTBOX || k == AX_CHECKLISTBOX) {          /* the chosen item's */
            if (in)
                return AX_MEMBER_READONLY;
            int i = ax_item_index(c);
            out_str(out, i >= 0 ? ax_item(c, i) : "");
            return AX_MEMBER_OK;
        }
        if (k == AX_STATUSBAR)
            goto simple;
        if (v == VAR_WEBBROWSER)
            return AX_MEMBER_NONE;
        if (in && *kept_or(c, "EditMask", "")) {    /* a mask edit's: through its mask */
            char t[1024];
            mask_format(kept_or(c, "EditMask", ""), v_str(in), t, sizeof(t));
            ax_set_text(c, t);
        } else if (in)
            ax_set_text(c, v_str(in));
        else
            out_str(out, ax_text(c));
        return AX_MEMBER_OK;
    }
    if (IS("EditLabel.Caption")) {
        if (!c->buddy_label)
            return AX_MEMBER_NONE;
        if (in) {
            ax_set_caption(c->buddy_label, v_str(in));
            le_place(c);
        } else
            out_str(out, ax_caption(c->buddy_label));
        return AX_MEMBER_OK;
    }
    if (IS("TextHint") && (k == AX_EDIT || k == AX_MEMO || k == AX_COMBOBOX)) {   /* (A6b) */
        if (in)
            ax_set_text_hint(c, v_str(in));
        else
            out_str(out, ax_text_hint(c));
        return AX_MEMBER_OK;
    }
    if (IS("Alignment")) {
        if (k == AX_LABEL || k == AX_PANEL || k == AX_EDIT || k == AX_COMBOBOX || k == AX_CHECKBOX || k == AX_RADIOBUTTON) {   /* (an edit's, a combo's: A6b) */
            if (in)
                ax_set_alignment(c, align_to_ax(v_enum(in, "left|center|right")));
            else
                out_enum(out, align_of_ax(ax_alignment(c)), "left|center|right");
            return AX_MEMBER_OK;
        }
        return kept_member(c, m, mem, in ? &(AxValue){ AXV_INT, v_enum(in, "left|center|right"), 0, NULL } : NULL, out);
    }

    /* a button, a check box, a radio button */
    if (IS("Checked")) {
        if (k == AX_RADIOBUTTON || k == AX_CHECKBOX || k == AX_MENUITEM || k == AX_ACTION) {
            if (in)
                ax_set_checked(c, v_bool(in));
            else
                out_bool(out, ax_checked(c));
            return AX_MEMBER_OK;
        }
        return AX_MEMBER_NONE;
    }
    if (IS("Value")) {
        if (k == AX_CHECKBOX) {             /* VB6's: 0 unchecked, 1 checked, 2 grayed */
            if (in)
                ax_set_state(c, (int)v_int(in));
            else
                out_int(out, ax_state(c));
            return AX_MEMBER_OK;
        }
        if (k == AX_RADIOBUTTON) {
            if (in)
                ax_set_checked(c, v_bool(in));
            else
                out_bool(out, ax_checked(c));
            return AX_MEMBER_OK;
        }
        if (k == AX_BUTTON || k == AX_BITBTN) {   /* VB6's: True clicks it */
            if (in) {
                if (v_bool(in))
                    ax_click(c);
            } else
                out_bool(out, 0);
            return AX_MEMBER_OK;
        }
        if (k == AX_SPEEDBUTTON || k == AX_TOOLBUTTON) {
            if (in)
                ax_set_down(c, v_bool(in));
            else
                out_bool(out, ax_down(c));
            return AX_MEMBER_OK;
        }
        return AX_MEMBER_NONE;
    }

    /* an edit field */
    if ((IS("ReadOnly") && c->variant != VAR_DATABAR) || IS("Locked")) {
        if (in)
            ax_set_read_only(c, v_bool(in));
        else
            out_bool(out, ax_read_only(c));
        return AX_MEMBER_OK;
    }
    if (IS("Password")) {
        if (in)
            ax_set_password_char(c, v_bool(in) ? '*' : 0);
        else
            out_bool(out, ax_password_char(c) != 0);
        return AX_MEMBER_OK;
    }
    if (IS("MaxLength")) {
        if (in)
            ax_set_max_length(c, (int)v_int(in));
        else
            out_int(out, ax_max_length(c));
        return AX_MEMBER_OK;
    }
    if (IS("EditMask")) {
        if (in) {
            kept_set(c, "EditMask", v_str(in));
            int n = 0;                      /* (its room: the mask's characters, literals and all) */
            for (const char *p = v_str(in); *p && *p != ';'; p++)
                if (*p != '\\' && *p != '!' && *p != '<' && *p != '>')
                    n++;
            if (*ax_text(c)) {              /* the text it has, through the mask */
                char t[1024];
                mask_format(v_str(in), ax_text(c), t, sizeof(t));
                ax_set_text(c, t);
            }
            ax_set_max_length(c, n);
        } else
            out_str(out, kept_or(c, "EditMask", ""));
        return AX_MEMBER_OK;
    }
    if (IS("ClipText") || IS("IsComplete")) {
        if (in)
            return AX_MEMBER_READONLY;
        char clip[1024];
        int complete;
        mask_check(c, clip, sizeof(clip), &complete);
        if (IS("ClipText"))
            out_str(out, clip);
        else
            out_bool(out, complete);
        return AX_MEMBER_OK;
    }
    if (IS("SelText")) {
        if (in)
            ax_set_sel_text(c, v_str(in));
        else
            out_str(out, ax_sel_text(c));
        return AX_MEMBER_OK;
    }
    if (IS("SelStart") || IS("SelLength")) {
        if (in)
            IS("SelStart") ? ax_set_sel_start(c, (int)v_int(in)) : ax_set_sel_length(c, (int)v_int(in));
        else
            out_int(out, IS("SelStart") ? ax_sel_start(c) : ax_sel_length(c));
        return AX_MEMBER_OK;
    }

    /* lists */
    if (IS("Items") || IS("Tabs")) {
        if (v == VAR_RADIOGROUP) {
            if (in) {
                kept_set(c, "Items", v_str(in));
                rg_items(c, v_str(in));
            } else
                out_str(out, kept_or(c, "Items", ""));
            return AX_MEMBER_OK;
        }
        if (k == AX_TREEVIEW) {
            if (in) {
                ax_nodes_clear(c);
                const char *p = v_str(in), *line;
                int n;
                while ((n = next_line(&p, &line)) >= 0)
                    if (n)
                        tree_add_path(c, line, n);
            } else {
                char *t = NULL;
                size_t len = 0;
                int count = 0;
                tree_walk(c, -1, &count, &t, &len);
                out_take(out, t ? t : ax_strdup(""));
            }
            return AX_MEMBER_OK;
        }
        if (!is_list(c))
            return AX_MEMBER_NONE;
        if (in)
            ax_set_items_text(c, v_str(in));
        else
            out_take(out, join_items(c));
        return AX_MEMBER_OK;
    }
    if (IS("ItemIndex") || IS("TabIndex") || IS("ActivePageIndex")) {
        if (v == VAR_RADIOGROUP) {
            if (in) {
                int i = (int)v_int(in);
                for (int j = 0; j < c->nkids; j++)
                    if (j != i)
                        ax_set_state(c->kids[j], AX_CBUNCHECKED);
                if (i >= 0 && i < c->nkids)
                    ax_set_checked(c->kids[i], 1);
            } else
                out_int(out, rg_index(c));
            return AX_MEMBER_OK;
        }
        if (k == AX_TABCONTROL || k == AX_PAGECONTROL) {
            if (in) {
                int i = (int)v_int(in), n = k == AX_PAGECONTROL ? ax_page_count(c) : ax_items_count(c);
                if (i < -1 || i >= n)       /* (a page or tab it has not) */
                    return AX_MEMBER_BADVALUE;
                ax_set_tab_index(c, i);
            } else
                out_int(out, ax_tab_index(c));
            return AX_MEMBER_OK;
        }
        if (!is_list(c))
            return AX_MEMBER_NONE;
        if (in) {
            int i = (int)v_int(in);
            if (i < -1 || i >= ax_items_count(c))   /* (an item it has not: Delphi's list index error) */
                return AX_MEMBER_BADVALUE;
            ax_set_item_index(c, i);
        } else
            out_int(out, ax_item_index(c));
        return AX_MEMBER_OK;
    }
    if (IS("ListCount") || IS("Count") || IS("TabCount") || IS("PageCount") || IS("SectionCount")) {
        if (in)
            return AX_MEMBER_READONLY;
        int n = -1;
        if (v == VAR_RADIOGROUP)
            n = c->nkids;
        else if (k == AX_PAGECONTROL)
            n = ax_page_count(c);
        else if (k == AX_HEADERCONTROL || IS("SectionCount"))
            n = ax_sections_count(c);
        else if (k == AX_TREEVIEW) {
            n = 0;
            tree_walk(c, -1, &n, NULL, NULL);
        } else if (v == VAR_VALUELIST)
            n = vl_count(c);
        else if (k == AX_IMAGELIST)
            n = ax_images_count(c);
        else if (k == AX_ACTIONLIST || k == AX_POPUPMENU || k == AX_MAINMENU)
            n = ax_count(c);
        else if (is_list(c))
            n = ax_items_count(c);
        if (n < 0)
            return AX_MEMBER_NONE;
        out_int(out, n);
        return AX_MEMBER_OK;
    }
    if (IS("List") || IS("TabText") || IS("ColorNames")) {  /* (i) */
        if (in)
            return AX_MEMBER_READONLY;
        int i = arg_int(args, nargs, 0, -1);
        if (v == VAR_RADIOGROUP)
            out_str(out, i >= 0 && i < c->nkids ? ax_caption(c->kids[i]) : "");
        else if (is_list(c))
            out_str(out, i >= 0 && i < ax_items_count(c) ? ax_item(c, i) : "");
        else
            return AX_MEMBER_NONE;
        return AX_MEMBER_OK;
    }
    if (IS("MultiSelect")) {
        if (k == AX_LISTBOX || k == AX_CHECKLISTBOX || k == AX_LISTVIEW) {
            if (in) {
                ax_set_multi_select(c, v_bool(in));
                kept_set(c, "MultiSelect", v_bool(in) ? "1" : "0");
            } else
                out_bool(out, atoi(kept_or(c, "MultiSelect", "0")));
            return AX_MEMBER_OK;
        }
        return AX_MEMBER_NONE;
    }
    if (IS("CheckBoxes")) {                 /* a list box with check boxes: a check list box (the same class) */
        if (k == AX_LISTBOX || k == AX_CHECKLISTBOX) {
            if (in) {
                c->kind = v_bool(in) ? AX_CHECKLISTBOX : AX_LISTBOX;
                if (!c->vcl)
                    c->vcl = "TListBox";
                ax_invalidate(c);
            } else
                out_bool(out, k == AX_CHECKLISTBOX);
            return AX_MEMBER_OK;
        }
        if (k == AX_LISTVIEW) {
            if (in) {
                ax_set_check_boxes(c, v_bool(in));
                kept_set(c, "CheckBoxes", v_bool(in) ? "1" : "0");
            } else
                out_bool(out, atoi(kept_or(c, "CheckBoxes", "0")));
            return AX_MEMBER_OK;
        }
        return AX_MEMBER_NONE;
    }

    /* the file system's lists */
    if (IS("Drive") && v == VAR_DRIVELIST) {
        if (in) {
#ifdef _WIN32
            char d[4] = { (char)toupper((unsigned char)v_str(in)[0]), ':', SEP, 0 };
#else
            if (v_str(in)[0] != '/')
                return AX_MEMBER_BADVALUE;  /* one root, "/" */
            char d[2] = "/";
#endif
            kept_set(c, "Directory", d);
            fs_refresh(c);
            ax_fire(c, EV_CHANGE);
        } else {
            int i = ax_item_index(c);
            char d[2] = { i >= 0 ? ax_item(c, i)[0] : 0, 0 };
            out_str(out, d);
        }
        return AX_MEMBER_OK;
    }
    if (IS("Directory") && (v == VAR_DIRLIST || v == VAR_FILELIST)) {
        if (in) {
            fs_set_dir(c, v_str(in));
            if (v == VAR_DIRLIST)
                ax_fire(c, EV_CHANGE);
        } else
            out_str(out, fs_dir(c));
        return AX_MEMBER_OK;
    }
    if ((IS("Mask") || IS("Hidden") || IS("System")) && v == VAR_FILELIST) {
        if (in) {
            kept_set(c, m, IS("Mask") ? v_str(in) : v_bool(in) ? "1" : "0");
            fs_refresh(c);
        } else if (IS("Mask"))
            out_str(out, kept_or(c, "Mask", "*.*"));
        else
            out_bool(out, atoi(kept_or(c, m, "0")));
        return AX_MEMBER_OK;
    }
    if (IS("FileName") && v == VAR_FILELIST) {
        if (in) {
            const char *s = v_str(in), *slash = strrchr(s, SEP);
            if (!slash)
                slash = strrchr(s, '/');
            if (slash) {
                char d[1024];
                snprintf(d, sizeof(d), "%.*s", (int)(slash - s), s);
                fs_set_dir(c, d);
                s = slash + 1;
            }
            ax_set_item_index(c, ax_items_index_of(c, s));
        } else {
            int i = ax_item_index(c);
            const char *d = fs_dir(c);
            char full[1300] = "";
            if (i >= 0)
                snprintf(full, sizeof(full), "%s%s%s", d, d[0] && d[strlen(d) - 1] != SEP ? (char[]){ SEP, 0 } : "",
                         ax_item(c, i));
            out_str(out, full);
        }
        return AX_MEMBER_OK;
    }
    if (IS("Selected") && v == VAR_FILELIST) {  /* VB6's: the current item chosen */
        int i = ax_item_index(c);
        if (in) {
            if (i >= 0)
                ax_set_selected(c, i, v_bool(in));
        } else
            out_bool(out, i >= 0 && ax_selected(c, i));
        return AX_MEMBER_OK;
    }

    /* numbers: a track bar, a progress bar, an up-down, a scroll bar */
    if (k == AX_FORM && IS("Position"))
        return vcl_prop(c, m, in, out);
    if (IS("Position") || IS("Min") || IS("Max")) {
        if (k == AX_SPLITTER && IS("Position")) {
            AxControl *t = ax_splitter_target(c);
            int horz = c->align == AX_ALLEFT || c->align == AX_ALRIGHT;
            if (in && v_int(in) < 0)        /* (no size) */
                return AX_MEMBER_BADVALUE;
            if (!t)                         /* nothing beside it to resize */
                return kept_member(c, m, mem, in, out);
            if (in) {
                if (horz)
                    ax_set_width(t, (int)v_int(in));
                else
                    ax_set_height(t, (int)v_int(in));
                ax_realign(c->parent);      /* (the splitter beside its neighbour now: it is found there again) */
                ax_changed(c->parent);
            } else
                out_int(out, horz ? ax_width(t) : ax_height(t));
            return AX_MEMBER_OK;
        }
        if (!is_range(c))
            return AX_MEMBER_NONE;
        if (in) {
            double r = in->type == AXV_REAL ? in->r : (double)v_int(in);
            int n = (int)(r < 0 ? r - 0.5 : r + 0.5);
            if (IS("Position")) {           /* a fraction kept beside the whole position (NAppGUI's sliders have one) */
                char s[40] = "";
                if (r != (double)n)
                    snprintf(s, sizeof(s), "%.17g", r);
                kept_set(c, "Position.Exact", s[0] ? s : NULL);
            }
            IS("Position") ? ax_set_position(c, n) : IS("Min") ? ax_set_min(c, n) : ax_set_max(c, n);
            if (!IS("Position") && kept_get(c, "Steps"))   /* the ticks again */
                ax_set_frequency(c, (ax_max(c) - ax_min(c)) / (atoi(kept_get(c, "Steps")) > 0 ? atoi(kept_get(c, "Steps")) : 1));
        } else if (IS("Position") && *kept_or(c, "Position.Exact", "")) {
            double r = strtod(kept_get(c, "Position.Exact"), NULL);
            if ((int)(r < 0 ? r - 0.5 : r + 0.5) == ax_position(c))     /* (the user has not moved it since) */
                out_real(out, r);
            else
                out_int(out, ax_position(c));
        } else
            out_int(out, IS("Position") ? ax_position(c) : IS("Min") ? ax_min(c) : ax_max(c));
        return AX_MEMBER_OK;
    }
    if (IS("Steps") && k == AX_TRACKBAR) {  /* NAppGUI's: its positions; here its ticks */
        if (in) {
            int n = (int)v_int(in);
            char s[16];
            snprintf(s, sizeof(s), "%d", n);
            kept_set(c, "Steps", s);
            ax_set_frequency(c, n > 0 ? (ax_max(c) - ax_min(c)) / n : 0);
        } else
            out_int(out, atoi(kept_or(c, "Steps", "0")));
        return AX_MEMBER_OK;
    }
    if (IS("Vertical") || IS("Orientation")) {
        if (!is_range(c))
            return AX_MEMBER_NONE;
        if (in)
            ax_set_orientation(c, v_bool(in) ? AX_VERTICAL : AX_HORIZONTAL);
        else
            out_bool(out, ax_orientation(c) == AX_VERTICAL);
        return AX_MEMBER_OK;
    }

    /* a status bar */
    if (IS("SimpleText")) {
    simple:
        if (k != AX_STATUSBAR)
            return AX_MEMBER_NONE;
        if (in) {
            ax_set_simple_panel(c, 1);
            ax_set_simple_text(c, v_str(in));
        } else
            out_str(out, ax_simple_text(c));
        return AX_MEMBER_OK;
    }

    /* pictures */
    if (IS("Picture") || IS("Glyph")) {
        if (in) {
            const char *path = v_str(in);
            int ok = 0;
            if (k == AX_IMAGE)
                ok = ax_load_picture(c, path);
            else if (k == AX_SPEEDBUTTON || k == AX_BITBTN || k == AX_TOOLBUTTON)
                ok = ax_set_glyph(c, path);
            else if (v == VAR_PICTUREBOX || v == VAR_USERCONTROL) {
                struct pbxdata *d = c->ud;
                int w, h;
                uint32_t *px = *path ? ax_load_argb(path, &w, &h) : NULL;
                ok = px != NULL || !*path;
                if (ok) {
                    free(d->pic);
                    d->pic = px, d->pw = px ? w : 0, d->ph = px ? h : 0;
                    ax_cv_free(d->cv);
                    d->cv = NULL, d->dropped = 0;
                    ax_invalidate(c);
                }
            } else
                return AX_MEMBER_NONE;
            if (!ok)
                return AX_MEMBER_BADVALUE;
            kept_set(c, "Picture", path);
        } else
            out_str(out, kept_or(c, "Picture", ""));
        return AX_MEMBER_OK;
    }
    if (IS("Stretch") || IS("Proportional") || IS("Center")) {
        if (k != AX_IMAGE)
            return AX_MEMBER_NONE;
        if (in) {
            int on = v_bool(in);
            IS("Stretch") ? ax_set_stretch(c, on) : IS("Center") ? ax_set_center(c, on) : ax_set_proportional(c, on);
            kept_set(c, m, on ? "1" : "0");
        } else
            out_bool(out, atoi(kept_or(c, m, "0")));
        return AX_MEMBER_OK;
    }

    /* a data bar: its database's and records' are kept for who opens them (gxBasic's Data, gx/basic/gxdata.c); a
     * control's DataSource and DataField too */
    if (v == VAR_DATABAR) {
        static const char *const own[] = { "Connect", "DatabaseName", "DefaultCursorType", "DefaultType", "Exclusive", "Options",
                                           "ReadOnly", "RecordSource", "RecordsetType", "BOFAction", "EOFAction" };
        if (IS("Button")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_int(out, ax_data_button(c));
            return AX_MEMBER_OK;
        }
        for (size_t i = 0; i < sizeof(own) / sizeof(own[0]); i++)
            if (IS(own[i]))
                return kept_member(c, own[i], NULL, in, out);
    } else if (v == VAR_USERCONTROL && (IS("ControlClass") || IS("Props")))   /* (which one it is, its own properties: gxBasic's) */
        return kept_member(c, IS("Props") ? "Props" : "ControlClass", NULL, in, out);
    else if (IS("DataSource") || IS("DataField"))
        return kept_member(c, IS("DataField") ? "DataField" : "DataSource", NULL, in, out);

    /* a line */
    if (v == VAR_LINE) {
        struct linedata *d = c->ud;
        int e[4], n = (int)strlen(m) == 2 && (m[0] == 'X' || m[0] == 'x' || m[0] == 'Y' || m[0] == 'y') && (m[1] == '1' || m[1] == '2')
                    ? (m[1] == '2' ? 2 : 0) + (m[0] == 'Y' || m[0] == 'y') : -1;
        line_ends(c, e);
        if (n >= 0) {
            if (in) {
                double r = v_real(in);
                if (!(r >= -32768 && r <= 32767))
                    return AX_MEMBER_BADVALUE;
                e[n] = (int)(r < 0 ? r - 0.5 : r + 0.5);
                line_place(c, e);
            } else
                out_real(out, e[n]);
            return AX_MEMBER_OK;
        }
        if (IS("Pen.Color")) {
            if (in)
                d->pen = v_color(in);
            else
                out_color(out, d->pen);
        } else if (IS("Pen.Width")) {
            if (in) {
                double r = v_real(in);
                if (!(r >= 1 && r <= 8192))
                    return AX_MEMBER_BADVALUE;
                d->pen_w = (int)(r + 0.5);
                line_place(c, e);
            } else
                out_real(out, d->pen_w);
        } else if (IS("BorderStyle")) {
            long long i = in ? v_int(in) : 0;
            if (i < 0 || i > 6)
                return AX_MEMBER_BADVALUE;
            if (in)
                d->style = (int)i;
            else
                out_int(out, d->style);
        } else
            return AX_MEMBER_NONE;
        ax_invalidate(c);
        return AX_MEMBER_OK;
    }

    /* a shape */
    if (k == AX_SHAPE) {
        struct shapedata *d = c->ud;
        if (IS("Shape")) {
            if (in) {
                int i = v_enum(in, SHAPES);
                if (i < 0 || i > SH_ROUNDSQUARE)
                    return AX_MEMBER_BADVALUE;
                d->shape = i;
            } else
                out_enum(out, d->shape, SHAPES);
        } else if (IS("Pen.Style")) {
            static const char *ps = "solid|dash|dot|dashdot|dashdotdot|clear|insideframe";
            if (in) {
                int i = v_enum(in, ps);
                if (i < 0 || i > 6)
                    return AX_MEMBER_BADVALUE;
                d->pen_style = i;
            } else
                out_enum(out, d->pen_style, ps);
        } else if (IS("Brush.Style")) {
            static const char *bs = "solid|clear|horizontal|vertical|fdiagonal|bdiagonal|cross|diagcross";
            if (in) {
                int i = v_enum(in, bs);
                if (i < 0 || i > 7)
                    return AX_MEMBER_BADVALUE;
                d->brush_style = i, d->fill_style = i == 1;
            } else
                out_enum(out, d->brush_style, bs);
        } else if (IS("Pen.Color") || IS("Brush.Color") || IS("BackColor")) {
            uint32_t *p = IS("Pen.Color") ? &d->pen : IS("Brush.Color") ? &d->brush : &d->back;
            if (in)
                *p = v_color(in);
            else
                out_color(out, *p);
        } else if (IS("Pen.Width") || IS("FillStyle") || IS("BackStyle")) {
            int *p = IS("Pen.Width") ? &d->pen_w : IS("FillStyle") ? &d->fill_style : &d->back_style;
            if (in)
                *p = (int)v_int(in);
            else if (IS("Pen.Width"))
                out_real(out, *p);
            else
                out_int(out, *p);
        } else
            return AX_MEMBER_NONE;
        ax_invalidate(c);
        return AX_MEMBER_OK;
    }

    /* a picture box, a form (what is drawn on it: its colours are its own) */
    if (v == VAR_PICTUREBOX || v == VAR_USERCONTROL || (k == AX_FORM && surface_word(m))) {
        struct pbxdata *d = surface(c, 1);
        if (k == AX_FORM && !strncmp(m, "Font", 4)) {   /* what is written on it: its controls' fonts are theirs */
            int bit = IS("FontBold") ? AX_FSBOLD : IS("FontItalic") ? AX_FSITALIC : IS("FontUnderline") ? AX_FSUNDERLINE
                    : IS("FontStrikethru") ? AX_FSSTRIKEOUT : 0;
            if (!d->own_font) {
                snprintf(d->font, sizeof(d->font), "%s", ax_font_name(c));
                d->points = ax_font_size(c), d->fstyle = ax_font_style(c);
            }
            if (in && IS("FontSize") && v_real(in) <= 0)
                return AX_MEMBER_BADVALUE;
            if (in) {
                d->own_font = 1;
                if (IS("FontName"))
                    snprintf(d->font, sizeof(d->font), "%s", v_str(in));
                else if (IS("FontSize"))
                    d->points = (int)(v_real(in) + .5);
                else
                    d->fstyle = v_bool(in) ? d->fstyle | bit : d->fstyle & ~bit;
            } else if (IS("FontName"))
                out_str(out, d->font);
            else if (IS("FontSize"))
                out_real(out, d->points);
            else
                out_bool(out, (d->fstyle & bit) != 0);
            return AX_MEMBER_OK;
        }
        if (IS("DrawStyle") || IS("DrawMode")) {
            int *p = IS("DrawStyle") ? &d->draw_style : &d->draw_mode;
            if (in && (v_int(in) < (IS("DrawMode") ? 1 : 0) || v_int(in) > (IS("DrawMode") ? 16 : 6)))
                return AX_MEMBER_BADVALUE;
            if (in)
                *p = (int)v_int(in);
            else
                out_int(out, *p);
            return AX_MEMBER_OK;
        }
        if (IS("Font.Color") || IS("ForeColor") || ((IS("Color") || IS("BackColor")) && k != AX_FORM) || IS("FillColor")) {
            uint32_t *p = IS("Font.Color") || IS("ForeColor") ? &d->fore : IS("FillColor") ? &d->fill : &d->back;
            if (in) {
                *p = v_color(in);
                ax_invalidate(c);
            } else
                out_color(out, *p);
            return AX_MEMBER_OK;
        }
        if (IS("FillStyle") || IS("DrawWidth") || IS("AutoRedraw")) {
            int *p = IS("FillStyle") ? &d->fill_style : IS("DrawWidth") ? &d->draw_width : &d->auto_redraw;
            long long n = in && !IS("AutoRedraw") ? v_int(in) : 0;
            if (in && ((IS("FillStyle") && (n < 0 || n > 7)) || (IS("DrawWidth") && (n < 1 || n > 32767))))
                return AX_MEMBER_BADVALUE;
            if (in)                         /* (FillStyle: 0 solid, 1 transparent; VB6's patterns 2-7 solid here) */
                *p = IS("AutoRedraw") ? v_bool(in) : IS("FillStyle") && n > 1 ? 0 : (int)n;
            else if (IS("AutoRedraw"))
                out_bool(out, *p);
            else
                out_int(out, *p);
            return AX_MEMBER_OK;
        }
        if (IS("CurrentX") || IS("CurrentY")) {
            double *p = IS("CurrentX") ? &d->cx : &d->cy;
            if (in)
                *p = v_real(in);
            else
                out_real(out, *p);
            return AX_MEMBER_OK;
        }
        if (IS("ScaleWidth") || IS("ScaleHeight")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_real(out, d->page_w ? (IS("ScaleWidth") ? d->page_w : d->page_h) : k == AX_FORM ? (IS("ScaleWidth") ? ax_client_width(c) : ax_client_height(c))
                                       : IS("ScaleWidth") ? c->width : c->height);
            return AX_MEMBER_OK;
        }
        if (IS("ScaleMode")) {              /* pixels (VB6's vbPixels, 3) only */
            if (in && v_int(in) != 3)
                return AX_MEMBER_BADVALUE;
            if (!in)
                out_int(out, 3);
            return AX_MEMBER_OK;
        }
    }

    /* a bevel */
    if (k == AX_BEVEL && (IS("Shape") || IS("Style"))) {
        static const char *shapes = "box|frame|topline|bottomline|leftline|rightline|spacer", *styles = "lowered|raised";
        if (in) {
            int i = v_enum(in, IS("Shape") ? shapes : styles);
            if (i < 0 || i > (IS("Shape") ? AX_SHSPACER : 1))
                return AX_MEMBER_BADVALUE;
            IS("Shape") ? ax_set_shape(c, i) : ax_set_bevel_style(c, i + AX_BVLOWERED);
            char s[8];
            snprintf(s, sizeof(s), "%d", i);
            kept_set(c, m, s);
        } else
            out_enum(out, atoi(kept_or(c, m, IS("Shape") ? "0" : "0")), IS("Shape") ? shapes : styles);
        return AX_MEMBER_OK;
    }

    /* sections, columns */
    if (IS("Sections") || (IS("Columns") && v != VAR_RADIOGROUP)) {
        if (k != AX_HEADERCONTROL && k != AX_LISTVIEW)
            return AX_MEMBER_NONE;
        if (in) {
            ax_sections_clear(c);
            const char *p = v_str(in), *line;
            int n;
            char buf[256];
            while ((n = next_line(&p, &line)) >= 0) {
                snprintf(buf, sizeof(buf), "%.*s", n, line);
                ax_sections_add(c, buf, k == AX_LISTVIEW ? 100 : 80);
            }
        } else {
            size_t room = 1;
            int n = ax_sections_count(c);
            for (int i = 0; i < n; i++)
                room += strlen(ax_section_text(c, i)) + 1;
            char *s = malloc(room), *w = s;
            for (int i = 0; i < n; i++)
                w += sprintf(w, "%s%s", i ? "\n" : "", ax_section_text(c, i));
            *w = 0;
            out_take(out, s);
        }
        return AX_MEMBER_OK;
    }
    if (IS("SectionText")) {
        if (in)
            return AX_MEMBER_READONLY;
        out_str(out, ax_section_text(c, arg_int(args, nargs, 0, -1)));
        return AX_MEMBER_OK;
    }
    if (IS("ClickedSection")) {
        if (in)
            return AX_MEMBER_READONLY;
        out_int(out, ax_clicked_section(c));
        return AX_MEMBER_OK;
    }

    /* grids */
    if (k == AX_STRINGGRID || k == AX_DRAWGRID) {
        int fc, fr, dw, dh;
        ax_grid_info(c, &fc, &fr, &dw, &dh);
        struct { const char *n; int val; void (*set)(AxControl *, int); } g[] = {
            { "ColCount", ax_col_count(c), ax_set_col_count }, { "RowCount", ax_row_count(c), ax_set_row_count },
            { "FixedCols", fc, ax_set_fixed_cols }, { "FixedRows", fr, ax_set_fixed_rows },
            { "DefaultColWidth", dw, ax_set_default_col_width }, { "DefaultRowHeight", dh, ax_set_default_row_height },
            { "Col", ax_col(c), ax_set_col }, { "Row", ax_row(c), ax_set_row } };
        for (int i = 0; i < (int)(sizeof(g) / sizeof(g[0])); i++)
            if (IS(g[i].n)) {
                if (in) {
                    int n = (int)v_int(in);
                    if ((i == 0 && n < fc + 1) || (i == 1 && n < fr + 1) ||         /* a row and column past the fixed */
                        (i == 2 && (n < 0 || n >= ax_col_count(c))) || (i == 3 && (n < 0 || n >= ax_row_count(c))) ||
                        (i >= 4 && i < 6 && n < 0) ||
                        (i == 6 && (n < fc || n >= ax_col_count(c))) || (i == 7 && (n < fr || n >= ax_row_count(c))))
                        return AX_MEMBER_BADVALUE;          /* (Delphi's grid index out of range) */
                    g[i].set(c, n);
                    if (v == VAR_VALUELIST && i == 4)
                        vl_layout(c);
                } else
                    out_int(out, g[i].val);
                return AX_MEMBER_OK;
            }
        if (IS("Cells")) {
            int cx = arg_int(args, nargs, 0, 0), cy = arg_int(args, nargs, 1, 0);
            if (cx < 0 || cy < 0 || cx >= ax_col_count(c) || cy >= ax_row_count(c))
                return AX_MEMBER_BADINDEX;
            if (in)
                ax_set_cell(c, cx, cy, v_str(in));
            else
                out_str(out, ax_cell(c, arg_int(args, nargs, 0, 0), arg_int(args, nargs, 1, 0)));
            return AX_MEMBER_OK;
        }
        if (IS("Strings") && v == VAR_VALUELIST) {
            if (in) {
                ax_set_row_count(c, 2);
                ax_set_cell(c, 0, 1, ""), ax_set_cell(c, 1, 1, "");
                const char *p = v_str(in), *line;
                int n;
                while ((n = next_line(&p, &line)) >= 0) {
                    char key[512], *eq;
                    snprintf(key, sizeof(key), "%.*s", n, line);
                    eq = strchr(key, '=');
                    if (eq)
                        *eq++ = 0;
                    vl_put(c, key, eq ? eq : "", 1);
                }
            } else {
                int n = vl_count(c);
                size_t room = 1;
                for (int r = 1; r <= n; r++)
                    room += strlen(ax_cell(c, 0, r)) + strlen(ax_cell(c, 1, r)) + 2;
                char *s = malloc(room), *w = s;
                for (int r = 1; r <= n; r++)
                    w += sprintf(w, "%s%s=%s", r > 1 ? "\n" : "", ax_cell(c, 0, r), ax_cell(c, 1, r));
                *w = 0;
                out_take(out, s);
            }
            return AX_MEMBER_OK;
        }
        if (v == VAR_VALUELIST && (IS("Keys") || IS("Values"))) {
            if (IS("Keys")) {
                int i = arg_int(args, nargs, 0, -1);
                if (in) {
                    if (i < 0 || i + 1 >= ax_row_count(c))      /* (row 0 is the titles) */
                        return AX_MEMBER_BADINDEX;
                    ax_set_cell(c, 0, i + 1, v_str(in));
                } else
                    out_str(out, i >= 0 && i < vl_count(c) ? ax_cell(c, 0, i + 1) : "");
            } else {
                const char *key = arg_str(args, nargs, 0);
                if (in)
                    vl_put(c, key, v_str(in), 0);
                else {
                    int r = vl_row(c, key);
                    out_str(out, r > 0 ? ax_cell(c, 1, r) : "");
                }
            }
            return AX_MEMBER_OK;
        }
        /* OnDrawCell's (A6a): the cell drawn, else none (-1) and the grid's default cell size */
        if (k == AX_DRAWGRID && (IS("DrawCol") || IS("DrawRow") || IS("CellWidth") || IS("CellHeight"))) {
            int col = -1, row = -1, x1, y1, x2, y2;
            if (in)
                return AX_MEMBER_READONLY;
            if (IS("DrawCol") || IS("DrawRow")) {
                ax_drawing_cell(c, &col, &row, &x1, &y1, &x2, &y2);
                out_int(out, IS("DrawCol") ? col : row);
            }
            else
                out_real(out, IS("CellWidth") ? dw : dh);
            return AX_MEMBER_OK;
        }
        if (k == AX_DRAWGRID && IS("Canvas.Font.Color")) {
            int r = kept_member(c, m, mem, in, out);
            if (in)
                ax_cv_font(ax_canvas(c), "", 0, 0, v_color(in));
            return r == AX_MEMBER_KEPT ? AX_MEMBER_OK : r;
        }
    }

    /* a tree */
    if (k == AX_TREEVIEW) {
        if (IS("ItemText") || IS("ParentIndex")) {
            int i = arg_int(args, nargs, 0, -1);
            if (in) {
                if (IS("ParentIndex"))
                    return AX_MEMBER_READONLY;
                ax_node_set_text(c, i, v_str(in));
                if (strcmp(ax_node_text(c, i), v_str(in)))      /* (a node it has not) */
                    return AX_MEMBER_BADINDEX;
            } else if (IS("ItemText"))
                out_str(out, ax_node_text(c, i));
            else
                out_int(out, ax_node_parent(c, i));
            return AX_MEMBER_OK;
        }
        if (IS("Selected")) {
            if (in) {
                int n = 0, i = (int)v_int(in);
                tree_walk(c, -1, &n, NULL, NULL);
                if (i < -1 || i >= n)       /* (a node it has not) */
                    return AX_MEMBER_BADVALUE;
                ax_node_select(c, (AxNode)i);
            } else
                out_int(out, ax_selected_node(c));
            return AX_MEMBER_OK;
        }
        if (IS("SelectedPath")) {
            if (in)
                return AX_MEMBER_READONLY;
            char path[1024] = "";
            if (ax_selected_node(c) >= 0)
                node_path(c, ax_selected_node(c), path, sizeof(path));
            out_str(out, path);
            return AX_MEMBER_OK;
        }
    }

    /* dates and times */
    if (k == AX_MONTHCALENDAR || k == AX_DATETIMEPICKER) {
        int y, mo, d, h = 0, mi = 0, s = 0;
        ax_date(c, &y, &mo, &d);
        if (k == AX_DATETIMEPICKER)
            ax_time(c, &h, &mi, &s);
        if (IS("Date") || IS("Time") || IS("DateTime")) {
            if (in && in->type != AXV_STR) {    /* a TDateTime: days since 1899-12-30 */
                double t = v_real(in);
                long long days = (long long)floor(t);
                int secs = (int)((t - (double)days) * 86400 + .5);
                if (secs >= 86400)
                    secs = 0, days++;
                if (!IS("Time")) {
                    int n = day_ymd(days);
                    if (!n)
                        return AX_MEMBER_BADVALUE;
                    ax_set_date(c, n / 10000, n / 100 % 100, n % 100);
                }
                if (!IS("Date") && k == AX_DATETIMEPICKER)
                    ax_set_time(c, secs / 3600, secs / 60 % 60, secs % 60);
                return AX_MEMBER_OK;
            }
            if (IS("DateTime"))
                return AX_MEMBER_NONE;
            if (in) {
                int a = 0, b = 0, e = 0;
                if (sscanf(v_str(in), IS("Date") ? "%d-%d-%d" : "%d:%d:%d", &a, &b, &e) < (IS("Date") ? 3 : 2))
                    return AX_MEMBER_BADVALUE;
                if (IS("Date") ? b < 1 || b > 12 || e < 1 || e > days_in(a, b)       /* a day the calendar has not */
                               : a < 0 || a > 23 || b < 0 || b > 59 || e < 0 || e > 59)
                    return AX_MEMBER_BADVALUE;
                if (IS("Date"))
                    ax_set_date(c, a, b, e);
                else if (k == AX_DATETIMEPICKER)
                    ax_set_time(c, a, b, e);
                else
                    return AX_MEMBER_NONE;
            } else {
                char t[16];
                if (IS("Date"))
                    snprintf(t, sizeof(t), "%04d-%02d-%02d", y, mo, d);
                else
                    snprintf(t, sizeof(t), "%02d:%02d:%02d", h, mi, s);
                out_str(out, t);
            }
            return AX_MEMBER_OK;
        }
        static const char *parts[] = { "Year", "Month", "Day", "Hour", "Minute", "Second" };
        int *val[] = { &y, &mo, &d, &h, &mi, &s };
        for (int i = 0; i < 6; i++)
            if (IS(parts[i])) {
                if (i >= 3 && k != AX_DATETIMEPICKER)
                    return AX_MEMBER_NONE;
                if (!in) {
                    out_int(out, *val[i]);
                    return AX_MEMBER_OK;
                }
                *val[i] = (int)v_int(in);
                if (i == 2 && (d < 1 || d > days_in(y, mo)))   /* a day its month has not */
                    return AX_MEMBER_BADVALUE;
                if (i >= 3 && (h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59))
                    return AX_MEMBER_BADVALUE;
                if (i < 3) {
                    if (mo < 1 || mo > 12)
                        return AX_MEMBER_BADVALUE;
                    if (d > days_in(y, mo))     /* (a year or month past its day: its last day) */
                        d = days_in(y, mo);
                    ax_set_date(c, y, mo, d);
                } else
                    ax_set_time(c, h, mi, s);
                return AX_MEMBER_OK;
            }
        if (IS("DayOfWeek")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_int(out, day_of_week(y, mo, d));
            return AX_MEMBER_OK;
        }
        if (IS("Kind") && k == AX_DATETIMEPICKER) {
            if (in) {
                int i = v_enum(in, "date|time");
                if (i < 0 || i > 1)
                    return AX_MEMBER_BADVALUE;
                ax_set_date_kind(c, i);
                kept_set(c, "Kind", i ? "1" : "0");
            } else
                out_enum(out, atoi(kept_or(c, "Kind", "0")), "date|time");
            return AX_MEMBER_OK;
        }
        if (IS("FirstDayOfWeek")) {
            static const char *days = "monday|tuesday|wednesday|thursday|friday|saturday|sunday";
            if (in) {
                int i = v_enum(in, days);
                if (i < 0 || i > 6)
                    return AX_MEMBER_BADVALUE;
                ax_set_first_day_of_week(c, i);
                char t[4];
                snprintf(t, sizeof(t), "%d", i);
                kept_set(c, m, t);
            } else
                out_enum(out, atoi(kept_or(c, m, "0")), days);
            return AX_MEMBER_OK;
        }
    }

    /* a colour box */
    if (k == AX_COLORBOX) {
        if (IS("Style")) {
            if (in) {
                int i = v_enum(in, "standard|extended");
                if (i < 0 || i > 1)
                    return AX_MEMBER_BADVALUE;
                ax_set_color_style(c, i);
            } else
                out_enum(out, ax_color_style(c), "standard|extended");
            return AX_MEMBER_OK;
        }
        if (IS("Selected")) {
            if (in && bad_color(in))
                return AX_MEMBER_BADVALUE;
            if (in)
                ax_set_selected_color(c, v_color(in) & 0xFFFFFF);
            else
                out_color(out, ax_selected_color(c));
            return AX_MEMBER_OK;
        }
        if (IS("Colors")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_color(out, ax_color_at(c, arg_int(args, nargs, 0, -1)));
            return AX_MEMBER_OK;
        }
        if (IS("CustomColors")) {
            if (in) {
                const char *p = v_str(in), *line;
                int n;
                while ((n = next_line(&p, &line)) >= 0) {
                    char one[256], *eq, *sp;
                    snprintf(one, sizeof(one), "%.*s", n, line);
                    eq = strchr(one, '=');
                    sp = !eq && one[0] == '#' ? strchr(one, ' ') : NULL;    /* the .nform's "#RRGGBB Name" */
                    const char *name = eq ? one : sp ? sp + 1 : NULL, *col = eq ? eq + 1 : one;
                    if (eq)
                        *eq = 0;
                    if (sp)
                        *sp = 0;
                    uint32_t rgb = v_color(&(AxValue){ AXV_STR, 0, 0, col });
                    ax_colors_add(c, name ? name : col, rgb);
                }
                kept_set(c, m, v_str(in));
            } else
                out_str(out, kept_or(c, m, ""));
            return AX_MEMBER_OK;
        }
    }

    /* tabs, pages */
    if (IS("Pages") && k == AX_PAGECONTROL) {
        if (in) {
            const char *p = v_str(in), *line;
            int n, i = 0;
            while ((n = next_line(&p, &line)) >= 0) {
                char cap[256];
                snprintf(cap, sizeof(cap), "%.*s", n, line);
                AxControl *s = i < ax_page_count(c) ? ax_page(c, i) : NULL;
                if (!s) {
                    char name[80];
                    snprintf(name, sizeof(name), "%s_Page%d", c->name, i + 1);
                    s = ax_create(AX_TABSHEET, c, name);
                }
                if (s)
                    ax_set_caption(s, cap);
                i++;
            }
            while (ax_page_count(c) > i)
                ax_free(ax_page(c, ax_page_count(c) - 1));
        } else {
            size_t room = 1;
            int n = ax_page_count(c);
            for (int i = 0; i < n; i++)
                room += strlen(ax_caption(ax_page(c, i))) + 1;
            char *s = malloc(room), *w = s;
            for (int i = 0; i < n; i++)
                w += sprintf(w, "%s%s", i ? "\n" : "", ax_caption(ax_page(c, i)));
            *w = 0;
            out_take(out, s);
        }
        return AX_MEMBER_OK;
    }

    /* a timer */
    if (IS("Interval") && k == AX_TIMER) {
        if (in)
            ax_set_interval(c, (int)v_int(in));
        else
            out_int(out, ax_interval(c));
        return AX_MEMBER_OK;
    }

    /* dialogs */
    if (is_dialog(c)) {
        struct { const char *n; void (*set)(AxControl *, const char *); } s[] = {
            { "Title", ax_set_title }, { "Filter", ax_set_filter }, { "InitialDir", ax_set_initial_dir },
            { "DefaultExt", ax_set_default_ext } };
        for (int i = 0; i < 4; i++)
            if (IS(s[i].n)) {
                if (in) {
                    s[i].set(c, v_str(in));
                    kept_set(c, m, v_str(in));
                } else
                    out_str(out, kept_or(c, m, ""));
                return AX_MEMBER_OK;
            }
        if (IS("FileName")) {
            if (in)
                ax_set_file_name(c, v_str(in));
            else
                out_str(out, ax_file_name(c));
            return AX_MEMBER_OK;
        }
        if (IS("FileTitle")) {
            if (in)
                return AX_MEMBER_READONLY;
            const char *f = ax_file_name(c), *a = strrchr(f, '\\'), *b = strrchr(f, '/');
            out_str(out, a > b ? a + 1 : b ? b + 1 : f);
            return AX_MEMBER_OK;
        }
        if (IS("FilterIndex")) {
            if (in) {
                int i = (int)v_int(in), n = 1;              /* 1 the first; as many as the filter's pairs */
                for (const char *p = kept_or(c, "Filter", ""); *p; p++)
                    n += *p == '|';
                if (i < 1 || i > (n + 1) / 2)
                    return AX_MEMBER_BADVALUE;
                ax_set_filter_index(c, i);
            } else
                out_int(out, ax_filter_index(c));
            return AX_MEMBER_OK;
        }
        if (IS("Options") && k != AX_FINDDIALOG && k != AX_REPLACEDIALOG) {  /* Delphi's set, or its bits */
            static const char *const words[] = {
                "readonly|overwriteprompt|hidereadonly|nochangedir|showhelp|novalidate|allowmultiselect|extensiondifferent|"
                "pathmustexist|filemustexist|createprompt|shareaware|noreadonlyreturn|notestfilecreate|nonetworkbutton|"
                "nolongnames|oldstyledialog|nodereferencelinks|enableincludenotify|enablesizing|dontaddtorecent|forceshowhidden",
                "fullopen|preventfullopen|showhelp|solidcolor|anycolor",
                "ansionly|truetypeonly|effects|fixedpitchonly|forcefontexist|nofacesel|nooemfonts|nosimulations|nosizesel|"
                "nostylesel|novectorfonts|showhelp|wysiwyg|limitsize|scalableonly|applybutton" };
            int w = k == AX_COLORDIALOG ? 1 : k == AX_FONTDIALOG ? 2 : 0, o = ax_options(c);
            int bits = atoi(kept_or(c, "Options", w == 1 ? "1" : w == 2 ? "4" : "524292"));
            if (in) {
                bits = in->type == AXV_STR ? set_bits(in, words[w], NULL) : (int)v_int(in);
                char n[16];
                snprintf(n, sizeof(n), "%d", bits);
                kept_set(c, "Options", n);
                if (w == 1)
                    ax_set_options(c, bits & (AX_CDFULLOPEN | AX_CDPREVENTFULLOPEN));
                else if (w == 2) {
                    ax_set_options(c, bits & 8 ? AX_FDFIXEDPITCHONLY : 0);
                    font_limits(c);
                } else
                    ax_set_options(c, (o & AX_OFPREVIEW) | AX_OFASK | (bits & 2 ? AX_OFOVERWRITEPROMPT : 0) |
                                      (bits & 0x40 ? AX_OFALLOWMULTISELECT : 0) | (bits & 0x100 ? AX_OFPATHMUSTEXIST : 0) |
                                      (bits & 0x200 ? AX_OFFILEMUSTEXIST : 0));
                return AX_MEMBER_OK;
            }
            if (w == 0)                     /* (a program's ax_set_options too) */
                bits = (bits & ~0x342) | (o & AX_OFOVERWRITEPROMPT ? 2 : 0) | (o & AX_OFALLOWMULTISELECT ? 0x40 : 0) |
                       (o & AX_OFPATHMUSTEXIST ? 0x100 : 0) | (o & AX_OFFILEMUSTEXIST ? 0x200 : 0);
            out_int(out, bits);
            return AX_MEMBER_OK;
        }
        if (k == AX_FONTDIALOG && (IS("MinFontSize") || IS("MaxFontSize"))) {
            if (in) {
                char n[16];
                snprintf(n, sizeof(n), "%d", (int)v_int(in));
                kept_set(c, IS("MinFontSize") ? "MinFontSize" : "MaxFontSize", n);
                font_limits(c);
            } else
                out_int(out, atoi(kept_or(c, m, "0")));
            return AX_MEMBER_OK;
        }
        if (IS("Color") && k == AX_COLORDIALOG) {
            if (in && bad_color(in))
                return AX_MEMBER_BADVALUE;
            if (in)
                ax_set_color(c, v_color(in));
            else
                out_color(out, ax_color(c));
            return AX_MEMBER_OK;
        }
        if (k == AX_FONTDIALOG) {
            int st = ax_font_style(c);
            if (IS("Font.Name")) {
                if (in)
                    ax_set_font(c, v_str(in), 0, st);
                else
                    out_str(out, ax_font_name(c));
                return AX_MEMBER_OK;
            }
            if (IS("Font.Size")) {
                if (in)
                    ax_set_font(c, NULL, (int)v_int(in), st);
                else
                    out_real(out, ax_font_size(c));
                return AX_MEMBER_OK;
            }
            int bit = IS("Font.Bold") ? AX_FSBOLD : IS("Font.Italic") ? AX_FSITALIC : IS("Font.Underline") ? AX_FSUNDERLINE
                    : IS("Font.StrikeOut") ? AX_FSSTRIKEOUT : 0;
            if (bit) {
                if (in)
                    ax_set_font(c, NULL, 0, v_bool(in) ? st | bit : st & ~bit);
                else
                    out_bool(out, (st & bit) != 0);
                return AX_MEMBER_OK;
            }
        }
        if (k == AX_FINDDIALOG || k == AX_REPLACEDIALOG) {
            if (IS("FindText") || IS("ReplaceText")) {
                if (in)
                    IS("FindText") ? ax_set_find_text(c, v_str(in)) : ax_set_replace_text(c, v_str(in));
                else
                    out_str(out, IS("FindText") ? ax_find_text(c) : ax_replace_text(c));
                return AX_MEMBER_OK;
            }
            int o = ax_find_options(c);
            int bit = IS("MatchCase") ? AX_FRMATCHCASE : IS("WholeWord") ? AX_FRWHOLEWORD : IS("Up") ? AX_FRDOWN
                    : IS("ReplaceAll") ? AX_FRREPLACEALL : 0;
            if (bit) {
                int inv = bit == AX_FRDOWN;     /* Up: not frDown */
                if (in) {
                    if (bit == AX_FRREPLACEALL)
                        return AX_MEMBER_READONLY;
                    ax_set_find_options(c, (v_bool(in) != inv) ? o | bit : o & ~bit);
                } else
                    out_bool(out, ((o & bit) != 0) != inv);
                return AX_MEMBER_OK;
            }
        }
    }

    /* an image list */
    if (k == AX_IMAGELIST) {
        if (IS("Width") || IS("Height")) {
            int w, h, *one = IS("Width") ? &w : &h;
            ax_images_size(c, &w, &h);
            if (in) {
                if ((int)v_int(in) < 1)
                    return AX_MEMBER_BADVALUE;
                if (*one != (int)v_int(in)) {               /* (the VCL's: another size clears it) */
                    *one = (int)v_int(in);
                    ax_images_clear(c);
                    ax_set_image_size(c, w, h);
                }
            } else
                out_int(out, *one);
            return AX_MEMBER_OK;
        }
        if (IS("Images")) {
            if (in) {
                ax_images_clear(c);
                const char *p = v_str(in), *line;
                int n, bad = 0;
                while ((n = next_line(&p, &line)) >= 0) {
                    char f[1024];
                    snprintf(f, sizeof(f), "%.*s", n, line);
                    if (*f && ax_images_add_name(c, f) < 0)     /* (a file not there: kept by its name) */
                        bad = 1;
                }
                return bad ? AX_MEMBER_BADVALUE : AX_MEMBER_OK;
            }
            int n = ax_images_count(c);
            size_t room = 1;
            const char *f;
            for (int i = 0; i < n; i++)
                ax_images_file(c, i, &f), room += strlen(f) + 1;
            char *s = malloc(room), *w = s;
            for (int i = 0; i < n; i++)
                ax_images_file(c, i, &f), w += sprintf(w, "%s%s", i ? "\n" : "", f);
            *w = 0;
            out_take(out, s);
            return AX_MEMBER_OK;
        }
        if (IS("FileNames")) {
            if (in)
                return AX_MEMBER_READONLY;
            const char *f;
            ax_images_file(c, arg_int(args, nargs, 0, -1), &f);
            out_str(out, f);
            return AX_MEMBER_OK;
        }
    }

    /* an action list */
    if (k == AX_ACTIONLIST) {
        if (IS("Actions")) {
            if (in) {
                const char *p = v_str(in), *line;
                int n;
                while ((n = next_line(&p, &line)) >= 0) {
                    char name[64];
                    snprintf(name, sizeof(name), "%.*s", n, line);
                    int have = 0;
                    for (int i = 0; i < c->nkids; i++)
                        have |= !strcmp(c->kids[i]->name, name);
                    if (*name && !have) {
                        AxControl *a = ax_create(AX_ACTION, c, name);
                        if (a)
                            ax_set_caption(a, name);
                    }
                }
            } else {
                size_t room = 1;
                for (int i = 0; i < c->nkids; i++)
                    room += strlen(c->kids[i]->name) + 1;
                char *s = malloc(room), *w = s;
                for (int i = 0; i < c->nkids; i++)
                    w += sprintf(w, "%s%s", i ? "\n" : "", c->kids[i]->name);
                *w = 0;
                out_take(out, s);
            }
            return AX_MEMBER_OK;
        }
        if (IS("ActionNames")) {
            if (in)
                return AX_MEMBER_READONLY;
            int i = arg_int(args, nargs, 0, -1);
            out_str(out, i >= 0 && i < c->nkids ? c->kids[i]->name : "");
            return AX_MEMBER_OK;
        }
        if (IS("ActionName")) {
            if (in)
                return AX_MEMBER_READONLY;
            out_str(out, kept_or(c, "ActionName", ""));
            return AX_MEMBER_OK;
        }
    }

    {                                       /* the VCL's common members beyond the table */
        int r = vcl_prop(c, m, in, out);
        if (r != AX_MEMBER_NONE)
            return r;
    }

    /* a web browser: its page is A6's */
    if (v == VAR_WEBBROWSER && IS("URL")) {
        if (in) {
            ax_set_caption(c, v_str(in));
            kept_set(c, "URL", v_str(in));
            return AX_MEMBER_KEPT;
        }
        out_str(out, kept_or(c, "URL", ""));
        return AX_MEMBER_KEPT;
    }

    /* A6b: Hint (VB6's ToolTipText), Font (VB6's FontName, FontSize, FontBold..., ForeColor), Color (BackColor),
     * ParentFont, ParentColor */
    if (IS("Hint") || IS("ToolTipText")) {
        if (in)
            ax_set_hint(c, v_str(in));
        else
            out_str(out, ax_hint(c));
        return AX_MEMBER_OK;
    }
    if ((!AX_NONVISUAL(k) || k == AX_FONTDIALOG) &&    /* (a font dialog's Font.Color: here, the rest above) */
        (!strncmp(m, "Font.", 5) || IS("FontName") || IS("FontSize") || IS("FontBold") || IS("FontItalic") ||
         IS("FontUnderline") || IS("FontStrikethru") || IS("ForeColor"))) {
        int st = ax_font_style(c);
        if (IS("Font.Name") || IS("FontName")) {
            if (in)
                ax_set_font(c, v_str(in), 0, st);
            else
                out_str(out, ax_font_name(c));
            return AX_MEMBER_OK;
        }
        if (IS("Font.Size") || IS("FontSize")) {
            if (in && v_real(in) <= 0)
                return AX_MEMBER_BADVALUE;
            if (in)
                ax_set_font(c, NULL, (int)(v_real(in) + .5), st);
            else
                out_real(out, ax_font_size(c));
            return AX_MEMBER_OK;
        }
        if (IS("Font.Height")) {            /* Delphi's: pixels at 96 dpi, negative the character's own */
            if (in && v_int(in) != 0)
                ax_set_font(c, NULL, (int)((v_int(in) < 0 ? -v_int(in) : v_int(in) * 3 / 4) * 72 + 48) / 96, st);
            else if (!in)
                out_int(out, -((ax_font_size(c) * 96 + 36) / 72));
            return AX_MEMBER_OK;
        }
        if (IS("Font.Color") || IS("ForeColor")) {
            if (in && bad_color(in))
                return AX_MEMBER_BADVALUE;
            if (in)
                ax_set_font_color(c, v_color(in));
            else
                out_color(out, ax_font_color(c) == AX_CLNONE ? AX_CLWINDOWTEXT : ax_font_color(c));
            return AX_MEMBER_OK;
        }
        if (IS("Font.Style")) {             /* a set: [fsBold, fsItalic] */
            if (in) {
                const char *s = v_str(in);
                ax_set_font(c, NULL, 0, (strstr(s, "fsBold") ? AX_FSBOLD : 0) | (strstr(s, "fsItalic") ? AX_FSITALIC : 0) |
                            (strstr(s, "fsUnderline") ? AX_FSUNDERLINE : 0) | (strstr(s, "fsStrikeOut") ? AX_FSSTRIKEOUT : 0));
            } else {
                char t[64];
                snprintf(t, sizeof(t), "[%s%s%s%s]", st & AX_FSBOLD ? "fsBold," : "", st & AX_FSITALIC ? "fsItalic," : "",
                         st & AX_FSUNDERLINE ? "fsUnderline," : "", st & AX_FSSTRIKEOUT ? "fsStrikeOut," : "");
                size_t n = strlen(t);
                if (n > 2 && t[n - 2] == ',')
                    t[n - 2] = ']', t[n - 1] = '\0';
                out_str(out, t);
            }
            return AX_MEMBER_OK;
        }
        int bit = IS("Font.Bold") || IS("FontBold") ? AX_FSBOLD : IS("Font.Italic") || IS("FontItalic") ? AX_FSITALIC
                : IS("Font.Underline") || IS("FontUnderline") ? AX_FSUNDERLINE
                : IS("Font.StrikeOut") || IS("FontStrikethru") ? AX_FSSTRIKEOUT : 0;
        if (bit) {
            if (in)
                ax_set_font(c, NULL, 0, v_bool(in) ? st | bit : st & ~bit);
            else
                out_bool(out, (st & bit) != 0);
            return AX_MEMBER_OK;
        }
        if (in)                             /* (Font.Charset, Font.Pitch, Font.Quality: the system's) */
            return AX_MEMBER_OK;
        out_int(out, 0);
        return AX_MEMBER_OK;
    }
    if (!AX_NONVISUAL(k) && (IS("Color") || IS("BackColor"))) {
        if (in && bad_color(in))
            return AX_MEMBER_BADVALUE;
        if (in)
            ax_set_color(c, v_color(in));
        else
            out_color(out, ax_color(c));
        return AX_MEMBER_OK;
    }
    if (!AX_NONVISUAL(k) && (IS("ParentFont") || IS("ParentColor"))) {
        if (in) {
            if (IS("ParentFont"))
                ax_set_parent_font(c, v_bool(in));
            else if (v_bool(in))
                ax_set_color(c, AX_CLNONE);
        } else
            out_bool(out, IS("ParentFont") ? ax_parent_font(c) : !c->own_back);
        return AX_MEMBER_OK;
    }

    if (IS("WordWrap") && (k == AX_LABEL || k == AX_BUTTON || k == AX_CHECKBOX || k == AX_RADIOBUTTON || k == AX_MEMO)) {  /* (A6b; a memo's: Windows's own control wraps) */
        if (in)
            ax_set_word_wrap(c, v_bool(in));
        else
            out_bool(out, ax_word_wrap(c));
        return AX_MEMBER_OK;
    }

    /* kept: what nothing shows yet (A6g: a rich edit's styles; a paint box's scroll bars) */
    if (mem && (IS("TextHint") || IS("MultiLine") || IS("WordWrap") || IS("Scrollbars") || IS("Style") ||
                !strncmp(m, "SelAttributes.", 14)))
        return kept_member(c, m, mem, in, out);
    return AX_MEMBER_NONE;
#undef IS
}

/* a method */
static int call(AxControl *c, const char *m, const AxValue *a, int na, AxValue *out)
{
#define IS(n) ieq(m, n)
    AxKind k = c->kind;
    int v = c->variant;
    if (out)
        out->type = AXV_NONE;
    if (IS("SetFocus")) {
        ax_set_focus(c);
        return AX_MEMBER_OK;
    }
    if (IS("Refresh") || IS("Repaint")) {
        if (v == VAR_DRIVELIST || v == VAR_DIRLIST || v == VAR_FILELIST)
            fs_refresh(c);
        ax_repaint(c);
        return AX_MEMBER_OK;
    }
    if (IS("Clear")) {
        if (k == AX_TREEVIEW)
            ax_nodes_clear(c);
        else if (k == AX_IMAGELIST)
            ax_images_clear(c);
        else if (is_list(c))
            ax_items_clear(c);
        else if (k == AX_EDIT || k == AX_MEMO)
            ax_clear(c);
        else
            return AX_MEMBER_NONE;
        return AX_MEMBER_OK;
    }
    if (IS("AddItem")) {
        if (!is_list(c))
            return AX_MEMBER_NONE;
        int at = na > 1 ? (int)v_int(&a[1]) : -1;
        if (at >= 0)
            ax_items_insert(c, at, arg_str(a, na, 0));
        else
            ax_items_add(c, arg_str(a, na, 0));
        return AX_MEMBER_OK;
    }
    if (IS("RemoveItem")) {
        if (!is_list(c))
            return AX_MEMBER_NONE;
        ax_items_delete(c, arg_int(a, na, 0, -1));
        return AX_MEMBER_OK;
    }
    /* a rich edit's */
    if (IS("Append")) {
        ax_append_text(c, arg_str(a, na, 0));
        return AX_MEMBER_OK;
    }
    if (IS("Select") && (k == AX_MEMO || k == AX_EDIT)) {
        ax_set_sel_start(c, arg_int(a, na, 0, 0));
        ax_set_sel_length(c, arg_int(a, na, 1, 0));
        return AX_MEMBER_OK;
    }
    if (IS("ApplyToSelection"))
        return AX_MEMBER_KEPT;              /* (the styles: A6's rich text) */
    /* a web browser's: A6 */
    if (IS("Navigate") && v == VAR_WEBBROWSER) {
        kept_set(c, "URL", arg_str(a, na, 0));
        ax_set_caption(c, arg_str(a, na, 0));
        return AX_MEMBER_KEPT;
    }
    /* a picture box's drawing, a form's */
    if (v == VAR_PICTUREBOX || v == VAR_USERCONTROL || (k == AX_FORM && surface_word(m))) {
        struct pbxdata *d = surface(c, 1);
        uint32_t col = d->fore;
        if (IS("Cls")) {
            pbx_cls(d);
            surface_changed(c);
            return AX_MEMBER_OK;
        }
        /* VB6's graphics methods (NappBuilder's nbdraw.c's rules): PSet(X, Y[, Color]); Line(X1, Y1, X2, Y2[, Color
         * [, B: 0 a line, 1 a box (filled when FillStyle is 0), 2 a box filled with its colour]]); Circle(X, Y,
         * Radius[, Color[, Start[, End[, Aspect]]]]): the radius along the longer axis, with Start or End an arc (a
         * negative angle: a pie line to the centre); a missing value (AXV_NONE) or Color -1 as if not given.  Each
         * leaves CurrentX, CurrentY where VB6 does */
        if (IS("PSet") || IS("Line") || IS("Circle")) {
            int nc = IS("PSet") ? 2 : IS("Line") ? 4 : 3;
            if (na > nc && a[nc].type != AXV_NONE && v_int(&a[nc]) != -1)
                col = v_color(&a[nc]);
            int box = IS("Line") && na > 5 && a[5].type != AXV_NONE ? (int)v_int(&a[5]) : 0;
            int arc = IS("Circle") && ((na > 4 && a[4].type != AXV_NONE) || (na > 5 && a[5].type != AXV_NONE));
            double aspect = IS("Circle") && na > 6 && a[6].type != AXV_NONE ? v_real(&a[6]) : 1;
            if (box < 0 || box > 2 || aspect <= 0)
                return AX_MEMBER_BADVALUE;
            struct op *o = pbx_op(c, IS("PSet") ? OP_PSET : IS("Line") ? (box ? OP_BOX : OP_LINE) : arc ? OP_ARC : OP_ELLIPSE);
            o->color = col;
            o->x1 = na > 0 ? (int)lround(v_real(&a[0])) : 0, o->y1 = na > 1 ? (int)lround(v_real(&a[1])) : 0;
            if (IS("Line")) {
                o->x2 = na > 2 ? (int)lround(v_real(&a[2])) : 0, o->y2 = na > 3 ? (int)lround(v_real(&a[3])) : 0;
                d->cx = na > 2 ? v_real(&a[2]) : 0, d->cy = na > 3 ? v_real(&a[3]) : 0;
                o->fill = box == 2 || (box == 1 && d->fill_style == 0);
                o->fill_color = box == 2 ? col : d->fill;
            } else if (IS("Circle")) {
                double r = na > 2 ? v_real(&a[2]) : 0;
                o->x2 = (int)lround(aspect > 1 ? r / aspect : r), o->y2 = (int)lround(aspect > 1 ? r : r * aspect);
                o->r = o->x2;
                if (arc) {
                    double s = na > 4 && a[4].type != AXV_NONE ? v_real(&a[4]) : 0;
                    double e = na > 5 && a[5].type != AXV_NONE ? v_real(&a[5]) : 2 * 3.14159265358979;
                    o->pie = s < 0 || e < 0;
                    o->a = fabs(s), o->b = fabs(e);
                }
                o->fill = d->fill_style == 0 && (!arc || o->pie);
                d->cx = na > 0 ? v_real(&a[0]) : 0, d->cy = na > 1 ? v_real(&a[1]) : 0;
            } else
                d->cx = na > 0 ? v_real(&a[0]) : 0, d->cy = na > 1 ? v_real(&a[1]) : 0;
            surface_changed(c);
            return AX_MEMBER_OK;
        }
        if (IS("TextWidth") || IS("TextHeight")) {
            int w, h;
            surface_text(c, d, arg_str(a, na, 0), &w, &h);
            out_int(out, IS("TextWidth") ? w : h);
            return AX_MEMBER_OK;
        }
        if (IS("Point")) {                  /* Point(X, Y): the colour there, -1 outside */
            uint32_t px = ax_surface_point(c, na > 0 ? (int)lround(v_real(&a[0])) : 0, na > 1 ? (int)lround(v_real(&a[1])) : 0);
            if (px == AX_CLNONE)
                out_int(out, -1);
            else
                out_color(out, px);
            return AX_MEMBER_OK;
        }
        /* Print(Text[, NewLine]): at CurrentX, CurrentY; then the next line's start, or after the text (VB6's ';') */
        if (IS("Print")) {
            const char *t = arg_str(a, na, 0);
            int nl = na > 1 && a[1].type != AXV_NONE ? v_bool(&a[1]) : 1;
            int lh = 0, tw = 0, drawn = 0;
            for (;; ) {                     /* (each of its lines: at the left, the next line below) */
                const char *e = strpbrk(t, "\r\n");
                size_t n = e ? (size_t)(e - t) : strlen(t);
                char *line = malloc(n + 1);
                memcpy(line, t, n), line[n] = 0;
                surface_text(c, d, line, &tw, &lh);
                if (n) {
                    struct op *o = pbx_op(c, OP_TEXT);
                    o->x1 = (int)lround(d->cx), o->y1 = (int)lround(d->cy), o->text = line;
                    surface_font(c, d, o->font, &o->points, &o->fstyle);
                    if (surface_own_font(c, d))
                        op_pixels(d, o);
                    drawn = 1;
                } else
                    free(line);
                if (!e)
                    break;
                t = e + (e[0] == '\r' && e[1] == '\n' ? 2 : 1);
                d->cx = 0, d->cy += lh;
            }
            if (nl)
                d->cx = 0, d->cy += lh;
            else
                d->cx += tw;
            if (drawn)
                surface_changed(c);
            return AX_MEMBER_OK;
        }
    }
    /* a header's */
    if (IS("AddSection")) {
        if (k != AX_HEADERCONTROL)
            return AX_MEMBER_NONE;
        ax_sections_add(c, arg_str(a, na, 0), 80);
        return AX_MEMBER_OK;
    }
    if (IS("ClearSections")) {
        ax_sections_clear(c);
        return AX_MEMBER_OK;
    }
    /* grids */
    if (IS("SetCell") && (k == AX_STRINGGRID || k == AX_DRAWGRID)) {
        int cx = arg_int(a, na, 0, 0), cy = arg_int(a, na, 1, 0);
        if (cx < 0 || cy < 0 || cx >= ax_col_count(c) || cy >= ax_row_count(c))
            return AX_MEMBER_BADINDEX;
        ax_set_cell(c, cx, cy, arg_str(a, na, 2));
        return AX_MEMBER_OK;
    }
    if ((IS("FillCell") || IS("TextOut") || IS("Line")) && k == AX_DRAWGRID) {  /* only while a cell is drawn (A6a) */
        int col, row, x1, y1, x2, y2;
        AxCanvas *cv = ax_canvas(c);
        if (!ax_drawing_cell(c, &col, &row, &x1, &y1, &x2, &y2))
            return AX_MEMBER_NOTNOW;
        if (IS("FillCell")) {                   /* FillCell color */
            ax_cv_brush(cv, na > 0 ? v_color(&a[0]) : AX_CLWINDOW, AX_BSSOLID);
            ax_cv_fill_rect(cv, x1, y1, x2, y2);
        }
        else if (IS("TextOut")) {               /* TextOut x, y, text: in the cell */
            ax_cv_brush(cv, AX_CLWINDOW, AX_BSCLEAR);
            ax_cv_text_out(cv, x1 + (int)(na > 0 ? v_real(&a[0]) : 0), y1 + (int)(na > 1 ? v_real(&a[1]) : 0),
                           arg_str(a, na, 2));
        }
        else {                                  /* Line x1, y1, x2, y2, color: in the cell */
            ax_cv_pen(cv, na > 4 ? v_color(&a[4]) : AX_CLWINDOWTEXT, 1, AX_PSSOLID);
            ax_cv_line(cv, x1 + (int)(na > 0 ? v_real(&a[0]) : 0), y1 + (int)(na > 1 ? v_real(&a[1]) : 0),
                       x1 + (int)(na > 2 ? v_real(&a[2]) : 0), y1 + (int)(na > 3 ? v_real(&a[3]) : 0));
        }
        return AX_MEMBER_OK;
    }
    if ((IS("SetValue") || IS("InsertRow")) && v == VAR_VALUELIST) {
        vl_put(c, arg_str(a, na, 0), na > 1 ? v_str(&a[1]) : "", IS("InsertRow"));
        return AX_MEMBER_OK;
    }
    /* a tree's */
    if (k == AX_TREEVIEW) {
        if (IS("AddChild")) {
            out_int(out, ax_node_add(c, arg_int(a, na, 0, -1), arg_str(a, na, 1)));
            return AX_MEMBER_OK;
        }
        if (IS("Expand") || IS("Collapse")) {
            ax_node_expand(c, arg_int(a, na, 0, -1), IS("Expand"));
            return AX_MEMBER_OK;
        }
    }
    /* a colour box's */
    if (IS("AddColor") && k == AX_COLORBOX) {
        ax_colors_add(c, arg_str(a, na, 1), na > 0 ? v_color(&a[0]) & 0xFFFFFF : 0);
        return AX_MEMBER_OK;
    }
    /* dialogs */
    if (IS("Execute") && is_dialog(c)) {
        out_bool(out, ax_execute(c));
        return AX_MEMBER_OK;
    }
    if (IS("CloseDialog") && (k == AX_FINDDIALOG || k == AX_REPLACEDIALOG)) {
        ax_close_dialog(c);
        return AX_MEMBER_OK;
    }
    /* an image list's */
    if (k == AX_IMAGELIST) {
        if (IS("Add")) {
            int i = ax_images_add_name(c, arg_str(a, na, 0));
            out_int(out, i);
            return i < 0 ? AX_MEMBER_BADVALUE : AX_MEMBER_OK;
        }
        if (IS("Delete")) {
            int i = arg_int(a, na, 0, -1);
            if (i < 0 || i >= ax_images_count(c))
                return AX_MEMBER_BADVALUE;
            ax_images_delete(c, i);
            return AX_MEMBER_OK;
        }
    }
    /* an action list's: actions by name */
    if (k == AX_ACTIONLIST) {
        AxControl *act = NULL;
        for (int i = 0; i < c->nkids; i++)
            if (!strcmp(c->kids[i]->name, arg_str(a, na, 0)))
                act = c->kids[i];
        if (IS("Add")) {
            if (act || !*arg_str(a, na, 0))     /* (one it has: a name is one action's) */
                return AX_MEMBER_BADVALUE;
            act = ax_create(AX_ACTION, c, arg_str(a, na, 0));
            if (act)
                ax_set_caption(act, act->name);
            return AX_MEMBER_OK;
        }
        if (IS("Execute") || IS("IsEnabled") || IS("SetEnabled")) {
            if (!act)
                return AX_MEMBER_BADVALUE;
            if (IS("SetEnabled")) {
                ax_set_enabled(act, na > 1 && v_bool(&a[1]));
                return AX_MEMBER_OK;
            }
            if (IS("IsEnabled")) {
                out_bool(out, ax_enabled(act));
                return AX_MEMBER_OK;
            }
            if (!ax_enabled(act)) {
                out_bool(out, 0);
                return AX_MEMBER_OK;
            }
            kept_set(c, "ActionName", act->name);
            if (act->ev[EV_EXECUTE].fn)
                ax_execute_action(act);
            else
                ax_fire(c, EV_EXECUTE);     /* the list's OnExecute: ActionName says which */
            out_bool(out, 1);
            return AX_MEMBER_OK;
        }
    }
    /* a pop-up menu's */
    if (k == AX_POPUPMENU) {
        if (IS("Popup")) {
            if (!ax_window(ax_form_of(c)))  /* (its form's window not open: nothing to show it over) */
                return AX_MEMBER_NOTNOW;
            ax_popup(c, arg_int(a, na, 0, 0), arg_int(a, na, 1, 0));
            return AX_MEMBER_OK;
        }
        if (IS("PopupAtCursor")) {
            if (!ax_window(ax_form_of(c)))
                return AX_MEMBER_NOTNOW;
            short mx, my, mb, ks;
            graf_mkstate(&mx, &my, &mb, &ks);
            ax_popup(c, mx, my);
            return AX_MEMBER_OK;
        }
    }
    if (IS("Click")) {
        ax_click(c);
        return AX_MEMBER_OK;
    }
    return AX_MEMBER_NONE;
#undef IS
}

static const char *canonical(AxControl *c, const char *name, int nargs, const NCMember **mem)
{
    *mem = find_member(comp_of(c), name, nargs);
    return *mem ? ((*mem)->name ? (*mem)->name : (*mem)->basic) : name;
}

int ax_member_get(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out)
{
    if (!c || !name)
        return AX_MEMBER_NONE;
    const NCMember *mem;
    const char *m = canonical(c, name, nargs, &mem);
    if (mem && (mem->flags & NCM_METHOD))
        return AX_MEMBER_NONE;
    AxValue dummy;
    return prop(c, m, mem, args, nargs < 0 ? 0 : nargs, NULL, out ? out : &dummy);
}

int ax_member_set(AxControl *c, const char *name, const AxValue *args, int nargs, const AxValue *value)
{
    if (!c || !name || !value)
        return AX_MEMBER_NONE;
    const NCMember *mem;
    const char *m = canonical(c, name, nargs, &mem);
    if (mem && (mem->flags & NCM_METHOD))
        return AX_MEMBER_NONE;
    if (mem && !(mem->flags & (NCM_SET | NCM_DESIGN)))
        return AX_MEMBER_READONLY;
    if (nargs < 0)
        nargs = 0;
    if (mem) {                              /* Cells = "x" without its column and row: no cell */
        nctype_t types[8];
        uint32_t req;
        if (ncomp_params(mem, types, 8, &req) > (uint32_t)nargs)
            return AX_MEMBER_BADINDEX;
    }
    return prop(c, m, mem, args, nargs, value, NULL);
}

int ax_member_call(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out)
{
    if (!c || !name)
        return AX_MEMBER_NONE;
    const NCMember *mem;
    const char *m = canonical(c, name, nargs, &mem);
    if (mem && !(mem->flags & NCM_METHOD))
        return AX_MEMBER_NONE;
    return call(c, m, args, nargs < 0 ? 0 : nargs, out);
}
