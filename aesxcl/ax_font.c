/* AESXCL (A6b): a control's Font and Color -- its own, or its parent's font (the VCL's ParentFont), down to the form's;
 * none: the theme's.  The AES asks for an object's as it draws it (aes_obfont.h's hook, patched into objc.c, and the
 * native look's buttons): its text in that font and colour, its ground (a label's, a panel's) in its Color.  The
 * editor objects (an edit's, a memo's) take the font through edit_set_font.  Colours become VDI pens from a pool.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"
#include "aes_obfont.h"

/* ---- VDI fonts by family ------------------------------------------------------------------------------------- */

static int ieq(const char *a, const char *b)
{
    for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b); a++, b++)
        ;
    return tolower((unsigned char)*a) == tolower((unsigned char)*b);
}

/* a family's VDI font id (its regular style: the family's name alone); the UI font's when it has none */
short ax_font_id(const char *family)
{
    static struct { char name[64]; short id; } cache[32];
    static int ncache, nfonts;
    short pts;
    if (!family || !*family)
        return ax_ui_font(&pts);
    for (int i = 0; i < ncache; i++)
        if (ieq(cache[i].name, family))
            return cache[i].id;
    short vh = aes_screen_handle(), id = 0;
    if (!nfonts) {
        ax_ui_font(&pts);                   /* (it loads the fonts) */
        nfonts = 1 + vst_load_fonts(vh, 0);
    }
    for (short k = 2; k <= nfonts && !id; k++) {
        char name[64] = "";
        short f = vqt_name(vh, k, name);
        if (ieq(name, family))
            id = f;
    }
    /* (A7b2) by its family: a VDI with every style a font of its own (GemX's, D99: "Noto Sans Bold" a name) -- the
     * family's regular, upright, normal width face nearest; bold and italic are the VDI's effects (its bold face) */
    if (!id) {
        int best = -1;
        for (short k = 2; k <= nfonts; k++) {
            char fam[50] = "", sty[50] = "";
            short wt = 400, wd = 5, it = 0, mono = 0;
            short f = vqt_xname(vh, k, fam, sty, &wt, &wd, &it, &mono);
            if (f <= 0 || !ieq(fam, family))
                continue;
            int score = (wt > 400 ? wt - 400 : 400 - wt) + (wd > 5 ? wd - 5 : 5 - wd) * 100 + (it ? 1000 : 0);
            if (best < 0 || score < best)
                best = score, id = f;
        }
    }
    if (!id)
        id = ax_ui_font(&pts);
    int i = ncache < 32 ? ncache++ : 31;
    snprintf(cache[i].name, sizeof(cache[i].name), "%s", family);
    cache[i].id = id;
    return id;
}

/* (A13) the families the VDI has, each once, by name: Screen.Fonts */
static char **g_families;
static int g_nfamilies = -1;

static int by_name(const void *a, const void *b)
{
    return strcasecmp(*(char *const *)a, *(char *const *)b);
}

int ax_font_count(void)
{
    if (g_nfamilies >= 0)
        return g_nfamilies;
    short pts, vh = aes_screen_handle();
    ax_ui_font(&pts);                       /* (it loads the fonts) */
    int n = 1 + vst_load_fonts(vh, 0), k = 0;
    g_families = calloc((size_t)n + 1, sizeof(*g_families));
    for (short i = 1; i <= n; i++) {
        char name[64] = "", fam[50] = "", sty[50] = "";
        short wt, wd, it, mono;
        if (vqt_xname(vh, i, fam, sty, &wt, &wd, &it, &mono) <= 0 || !fam[0])
            vqt_name(vh, i, name);
        const char *s = fam[0] ? fam : name;
        int there = !*s;
        for (int j = 0; j < k && !there; j++)
            there = ieq(g_families[j], s);
        if (there)
            continue;
        size_t len = strlen(s) + 1;
        memcpy(g_families[k++] = malloc(len), s, len);
    }
    qsort(g_families, (size_t)k, sizeof(*g_families), by_name);
    return g_nfamilies = k;
}

const char *ax_font_family(int i)
{
    return i >= 0 && i < ax_font_count() ? g_families[i] : NULL;
}

/* ---- a control's font ---------------------------------------------------------------------------------------- */

/* whose font it draws with: its own, or a parent's; NULL the theme's */
static const AxControl *owner(const AxControl *c)
{
    while (c && !c->own_font)
        c = c->parent;
    return c;
}

int ax_font_spec(const AxControl *c, const char **family, short *points, short *style)
{
    const AxControl *o = owner(c);
    const struct theme_font_spec *ui = &look()->font[TF_UI];
    *family = o && o->font_name[0] ? o->font_name : ui->family;
    *points = (short)(o && o->font_size > 0 ? o->font_size : ui->points > 0 ? ui->points : 10);
    *style = (short)(o ? o->font_style : 0);
    return o != NULL;
}

static short effects_of(int style)
{
    return (short)(((style & AX_FSBOLD) ? 1 : 0) | ((style & AX_FSITALIC) ? 4 : 0) | ((style & AX_FSUNDERLINE) ? 8 : 0));
}

/* the VDI's text font set to the control's (NULL: the theme's), left top aligned */
void ax_font_on(const AxControl *c)
{
    const char *fam;
    short pts, sty, cw, ch, bw, bh, ha, va, vh = aes_screen_handle();
    int own = ax_font_spec(c, &fam, &pts, &sty);
    vst_font(vh, own ? ax_font_id(fam) : ax_ui_font(&pts));
    vst_point(vh, pts, &cw, &ch, &bw, &bh);
    vst_effects(vh, own ? effects_of(sty) : 0);
    vst_alignment(vh, 0, 5, &ha, &va);
}

int ax_text_width_of(const AxControl *c, const char *s)
{
    if (!owner(c))
        return ax_text_width(s ? s : "");
    short vh = aes_screen_handle(), ext[8];
    ax_font_on(c);
    vqt_extent(vh, (char *)(s ? s : ""), ext);
    vst_font(vh, 1);
    vst_effects(vh, 0);
    return ext[2] - ext[0];
}

int ax_line_height_of(const AxControl *c)
{
    if (!owner(c))
        return ax_line_height();
    short vh = aes_screen_handle(), ext[8];
    ax_font_on(c);
    vqt_extent(vh, "Ag", ext);
    vst_font(vh, 1);
    vst_effects(vh, 0);
    int h = ext[5] - ext[1];
    return h > 0 ? h : ax_line_height();
}

/* ---- colours as pens ----------------------------------------------------------------------------------------- */

#define PEN_FIRST 160
#define PEN_COUNT 32

short ax_rgb_pen(uint32_t color)
{
    static uint32_t rgb[PEN_COUNT];
    static int set[PEN_COUNT], next;
    color = ax_rgb(color);
    for (int i = 0; i < PEN_COUNT; i++)
        if (set[i] && rgb[i] == color)
            return (short)(PEN_FIRST + i);
    int i = next;
    next = (next + 1) % PEN_COUNT;
    short v[3] = { (short)(((color >> 16) & 255) * 1000 / 255), (short)(((color >> 8) & 255) * 1000 / 255),
                   (short)((color & 255) * 1000 / 255) };
    vs_color(aes_screen_handle(), (short)(PEN_FIRST + i), v);
    rgb[i] = color, set[i] = 1;
    return (short)(PEN_FIRST + i);
}

/* ---- what the AES asks ----------------------------------------------------------------------------------------- */

static int obfont(void *tree, short obj, struct aes_obfont *f)
{
    AxControl *form = NULL;
    for (int i = 0; i < ax_nforms && !form; i++)
        if (ax_forms[i]->f && ax_forms[i]->f->tree == tree)
            form = ax_forms[i];
    AxControl *c = form ? ax_control_of(form, obj) : NULL;
    if (!c)
        return 0;
    const AxControl *o = owner(c);
    int any = 0;
    if (o) {
        short sty;
        ax_font_spec(c, &f->family, &f->points, &sty);
        f->font = ax_font_id(f->family);
        f->style = sty;
        f->effects = effects_of(sty);
        if (o->font_color != AX_CLNONE && ax_effectively_enabled(c)) {
            f->ink_rgb = (long)ax_rgb(o->font_color);
            f->ink = ax_rgb_pen(o->font_color);
        }
        any = 1;
    }
    if (c->own_back && c->back_color != AX_CLNONE && !ax_more(c, AM_TRANSPARENT)) {
        f->back = ax_rgb_pen(c->back_color);
        f->back_rgb = (long)ax_rgb(c->back_color);
        any = 1;
    } else if (c->kind == AX_GROUPBOX) {    /* (its title on the ground it stands on: a parent's own colour) */
        for (const AxControl *p = c->parent; p; p = p->parent)
            if (p->own_back && p->back_color != AX_CLNONE) {
                f->back_rgb = (long)ax_rgb(p->back_color);
                any = 1;
                break;
            }
    }
    return any;
}

void ax_font_init(void)
{
    aes_obfont_hook = obfont;
}

/* ---- the calls ------------------------------------------------------------------------------------------------- */

/* a control's font changed: what it holds (its children's, with ParentFont) laid out and drawn again */
static void font_changed(AxControl *c)
{
    ax_font_applied(c);
    ax_changed(c);
}

void ax_ctl_set_font(AxControl *c, const char *name, int size, int style)
{
    if (!c)
        return;
    if (c->kind == AX_CODEEDIT && (!name || !*name) && size <= 0) {
        c->own_font = 0;                    /* (B14a) TCodeEdit's: the system's fixed-pitch font again */
        c->font_name[0] = 0, c->font_size = 0, c->font_style = 0;
        font_changed(c);
        return;
    }
    if (name)
        snprintf(c->font_name, sizeof(c->font_name), "%s", name);
    if (size > 0)
        c->font_size = (short)size;
    if (style >= 0)
        c->font_style = (short)style;
    c->own_font = 1;
    font_changed(c);
}

void ax_set_font_color(AxControl *c, uint32_t color)
{
    if (!c)
        return;
    if (!c->own_font) {                     /* (its parent's font, its own colour) */
        const char *fam;
        short pts, sty;
        int had = ax_font_spec(c, &fam, &pts, &sty);
        snprintf(c->font_name, sizeof(c->font_name), "%s", had ? fam : "");
        c->font_size = had ? pts : 0, c->font_style = had ? sty : 0;
        c->own_font = 1;
    }
    c->font_color = color;
    font_changed(c);
}

uint32_t ax_font_color(const AxControl *c)
{
    const AxControl *o = owner(c);
    return o ? o->font_color : AX_CLNONE;
}

void ax_set_parent_font(AxControl *c, int on)
{
    if (!c || (on != 0) == !c->own_font)
        return;
    if (on)
        c->own_font = 0;
    else {
        const char *fam;
        short pts, sty;
        int had = ax_font_spec(c, &fam, &pts, &sty);
        uint32_t col = ax_font_color(c);
        snprintf(c->font_name, sizeof(c->font_name), "%s", had ? fam : "");
        c->font_size = had ? pts : 0, c->font_style = had ? sty : 0, c->font_color = col;
        c->own_font = 1;
    }
    font_changed(c);
}

int ax_parent_font(const AxControl *c) { return c && !c->own_font; }

const char *ax_ctl_font_name(const AxControl *c)
{
    const char *fam;
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    return fam;
}

int ax_ctl_font_size(const AxControl *c)
{
    const char *fam;
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    return pts;
}

int ax_ctl_font_style(const AxControl *c)
{
    const char *fam;
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    return sty;
}

void ax_ctl_set_color(AxControl *c, uint32_t color)
{
    if (!c)
        return;
    c->back_color = color;
    c->own_back = color != AX_CLNONE;
    ax_changed(c);
}

/* the ink its font gives it; AX_CLNONE the system's */
uint32_t ax_ctl_ink(const AxControl *c)
{
    const AxControl *o = owner(c);
    return o ? o->font_color : AX_CLNONE;
}

uint32_t ax_ctl_color(const AxControl *c)
{
    if (c && c->own_back)
        return c->back_color;
    return c && (c->kind == AX_EDIT || c->kind == AX_MEMO || c->kind == AX_LISTBOX ||
                 c->kind == AX_CHECKLISTBOX || c->kind == AX_COMBOBOX || c->kind == AX_LISTVIEW || c->kind == AX_TREEVIEW) ? AX_CLWINDOW : AX_CLBTNFACE;
}

/* an editor object's font and colours: its control's (an edit's, a memo's) */
void ax_edit_font(void *tree, short obj, const AxControl *c)
{
    const char *fam;
    short pts, sty;
    int own = ax_font_spec(c, &fam, &pts, &sty);
    short id = own ? ax_font_id(fam) : ax_ui_font(&pts);
    edit_set_font(tree, obj, id, pts, (short)ax_line_height_of(c), 0);
    const AxControl *o = owner(c);
    int ink = o && o->font_color != AX_CLNONE, ground = c->own_back && c->back_color != AX_CLNONE;
    if (ink || ground || c->own_font || c->own_back)  /* (the AES's own colours unless the control has its own) */
        edit_set_colour(tree, obj, ink ? ax_rgb_pen(o->font_color) : BLACK, ground ? ax_rgb_pen(c->back_color) : WHITE);
}
