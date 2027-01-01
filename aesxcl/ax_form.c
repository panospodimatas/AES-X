/* AESXCL: the forms -- AES windows, drawn through their rectangle lists -- and the application's event loop:
 * the mouse (a button pressed and let go over it clicks it, an edit field's cursor and selection, the control
 * under the mouse drawn "hot"), the keys (the focus, Tab and Shift+Tab in TabOrder, the arrows, Alt with a
 * caption's letter, Return for the default button, Escape for the cancel one, Space), the windows' messages
 * (redrawn, moved, sized: Align and Anchors again, closed: OnCloseQuery, OnClose), modal forms.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ax_int.h"
#include "look.h"

static int g_terminate, g_ready;
static AxControl *g_modal[16];
static int g_nmodal;
static AxControl *g_focus, *g_hot;          /* the look's hints */
static void tip_hide(int done);             /* (A6b: a Hint's tool tip, below) */
static AxControl *g_free[16];               /* forms to free once their events are done */
static int g_nfree;

#ifdef AESXCL_GDI
void aesw_look_focus(void *tree, short obj);
void aesw_look_hot(void *tree, short obj);
#endif

void ax_look_focus(AxControl *c)
{
    g_focus = c;
#ifdef AESXCL_GDI
    aesw_look_focus(c ? c->form->f->tree : NULL, c ? c->obj : -1);
#endif
}

#ifdef AESXCL_GDI
void aesw_cursor(int which);                /* (spike\aes_win.c: Windows's own sizing cursors) */
void aesw_cursor_shape(void *hcursor);
void *aesw_cursor_new(const uint32_t *argb, int w, int h, int hotx, int hoty);
void aesw_cursor_free(void *hcursor);
void *aesw_cursor_of(int which);
#else
/* the sizing mouse forms, as GEM draws them (white mask, black data): two bars with arrows out of them */
static const MFORM g_split_forms[2] = {
    { 7, 7, 1, 0, 1,                        /* across: an alLeft or alRight splitter's (the VCL's crHSplit) */
      { 0x0000, 0x0000, 0x07E0, 0x07E0, 0x3FFC, 0x7FFE, 0xFFFF, 0xFFFF, 0xFFFF, 0x7FFE, 0x3FFC, 0x07E0, 0x07E0, 0x0000,
        0x0000, 0x0000 },
      { 0x0000, 0x0000, 0x0000, 0x0240, 0x0240, 0x1248, 0x324C, 0x7E7E, 0x324C, 0x1248, 0x0240, 0x0240, 0x0000, 0x0000,
        0x0000, 0x0000 } },
    { 7, 7, 1, 0, 1,                        /* up and down: an alTop or alBottom one's (crVSplit) */
      { 0x0380, 0x07C0, 0x0FE0, 0x0FE0, 0x0FE0, 0x3FF8, 0x3FF8, 0x3FF8, 0x3FF8, 0x3FF8, 0x3FF8, 0x0FE0, 0x0FE0, 0x0FE0,
        0x07C0, 0x0380 },
      { 0x0000, 0x0100, 0x0380, 0x07C0, 0x0100, 0x0100, 0x1FF0, 0x0000, 0x0000, 0x1FF0, 0x0100, 0x0100, 0x07C0, 0x0380,
        0x0100, 0x0000 } } };
#endif

static AxControl *g_under;                  /* the control under the mouse, hot or not: hot_pointer's */
static int g_edge;                          /* (A13 V7) the mouse is on an MDI child's border: AX_CR* */
static int g_link;                          /* (A13) the mouse is on a link label's link */
static int g_screen_cursor;                 /* (A13) the whole program's, over every control's own; 0 none */

/* the mouse's form over the control under it: its Cursor or its parents' (the VCL's), a splitter's the sizing pointer
 * (crHSplit, crVSplit) unless it has one of its own; the program's own form back when it leaves (M_SAVE, M_RESTORE: a
 * busy bee stays a busy bee) */
static int g_pointer;                       /* the pointer now: AX_CR*, a program's own; 0 the program's form */

/* (A13) the program's own pointers, by number */
static struct { int cursor; void *shape; } *g_shapes;
static int g_nshapes;

static void **shape_of(int cursor)
{
    for (int i = 0; i < g_nshapes; i++)
        if (g_shapes[i].cursor == cursor)
            return &g_shapes[i].shape;
    return NULL;
}

static void hot_pointer(AxControl *c)
{
    int want = g_screen_cursor ? g_screen_cursor : c ? 0 : g_edge;
    g_under = c;
    if (!want && c && g_link)
        want = AX_CRHANDPOINT;
    for (const AxControl *a = c; a && !want; a = a->parent)
        want = a->cursor ? a->cursor : a->kind != AX_SPLITTER ? 0
             : a->align == AX_ALTOP || a->align == AX_ALBOTTOM ? AX_CRVSPLIT : AX_CRHSPLIT;
    if (want == g_pointer)
        return;
    void **own = want ? shape_of(want) : NULL;
#ifdef AESXCL_GDI
    if (own)
        aesw_cursor_shape(*own);
    else
        aesw_cursor(want);
#else
    if (g_pointer)
        graf_mouse(M_RESTORE, NULL);
    if (want)
        graf_mouse(M_SAVE, NULL);
    if (own)
        graf_mouse(USER_DEF, *own);
    else switch (want) {                    /* GEM's nearest */
    case 0: break;
    case AX_CRHSPLIT: case AX_CRSIZEWE: graf_mouse(USER_DEF, &g_split_forms[0]); break;
    case AX_CRVSPLIT: case AX_CRSIZENS: graf_mouse(USER_DEF, &g_split_forms[1]); break;
    case AX_CRCROSS: graf_mouse(THIN_CROSS, NULL); break;
    case AX_CRIBEAM: graf_mouse(TEXT_CRSR, NULL); break;
    case AX_CRSIZEALL: case AX_CRSIZENESW: case AX_CRSIZENWSE: graf_mouse(OUTLN_CROSS, NULL); break;
    case AX_CRHOURGLASS: case AX_CRAPPSTART: graf_mouse(BUSYBEE, NULL); break;
    case AX_CRHANDPOINT: case AX_CRHELP: graf_mouse(POINT_HAND, NULL); break;
    default: graf_mouse(ARROW, NULL); break;
    }
#endif
    if (!want)
        ax_trace("pointer the program's");
    else if (want == AX_CRHSPLIT || want == AX_CRVSPLIT)
        ax_trace("pointer %s", want == AX_CRHSPLIT ? "across" : "up and down");
    else
        ax_trace("pointer %d", want);
    g_pointer = want;
}

void ax_set_cursor_shape(int cursor, void *shape)
{
    void **own = shape_of(cursor);
    if (!cursor || (own ? *own : NULL) == shape)
        return;
    if (own && shape)
        *own = shape;
    else if (own) {
        int i = (int)((char *)own - (char *)g_shapes) / (int)sizeof(*g_shapes);
        g_shapes[i] = g_shapes[--g_nshapes];
    } else {
        g_shapes = realloc(g_shapes, (size_t)(g_nshapes + 1) * sizeof(*g_shapes));
        g_shapes[g_nshapes].cursor = cursor, g_shapes[g_nshapes++].shape = shape;
    }
    if (g_pointer == cursor) {              /* (it is the one on the screen) */
#ifdef AESXCL_GDI
        g_pointer = 0;
#else
        graf_mouse(M_RESTORE, NULL);
        g_pointer = 0;
#endif
        hot_pointer(g_under);
    }
}

void *ax_cursor_shape(int cursor)
{
    void **own = shape_of(cursor);
#ifdef AESXCL_GDI
    if (!own)
        return aesw_cursor_of(cursor);
#endif
    return own ? *own : NULL;
}

void *ax_cursor_new(const uint32_t *argb, int w, int h, int hotx, int hoty)
{
    if (!argb || w < 1 || h < 1)
        return NULL;
#ifdef AESXCL_GDI
    return aesw_cursor_new(argb, w, h, hotx, hoty);
#else
    /* the part that has something, in 16 x 16: as it is when it fits, else each pixel the most of the k x k in it */
    int x0 = w, y0 = h, x1 = 0, y1 = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (argb[y * w + x] >> 31) {
                x0 = x < x0 ? x : x0, y0 = y < y0 ? y : y0;
                x1 = x >= x1 ? x + 1 : x1, y1 = y >= y1 ? y + 1 : y1;
            }
    if (x0 >= x1)
        x0 = y0 = 0, x1 = y1 = 1;
    x0 = w <= 16 ? 0 : x0, y0 = h <= 16 ? 0 : y0;
    int side = x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0, k = (side + 15) / 16;
    MFORM *m = calloc(1, sizeof(*m));
    m->mf_xhot = (short)((hotx - x0) / k), m->mf_yhot = (short)((hoty - y0) / k);
    m->mf_xhot = m->mf_xhot < 0 ? 0 : m->mf_xhot > 15 ? 15 : m->mf_xhot;
    m->mf_yhot = m->mf_yhot < 0 ? 0 : m->mf_yhot > 15 ? 15 : m->mf_yhot;
    m->mf_nplanes = 1, m->mf_fg = 0, m->mf_bg = 1;
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int in = 0, dark = 0;
            for (int j = 0; j < k * k; j++) {
                int px = x0 + x * k + j % k, py = y0 + y * k + j / k;
                uint32_t c = px < w && py < h ? argb[py * w + px] : 0;
                if (!(c >> 31))
                    continue;
                in++;
                dark += (c >> 16 & 255) * 3 + (c >> 8 & 255) * 6 + (c & 255) < 1280;
            }
            if (in * 3 < k * k || !in)      /* (a third: a line of one pixel is seen) */
                continue;
            m->mf_mask[y] |= 0x8000 >> x;
            if (dark * 2 >= in)
                m->mf_data[y] |= 0x8000 >> x;
        }
    return m;
#endif
}

void ax_cursor_free(void *shape)
{
#ifdef AESXCL_GDI
    aesw_cursor_free(shape);
#else
    free(shape);
#endif
}

/* Screen.Cursor: at once (a program sets its hourglass and works on), till it is AX_CRDEFAULT again */
void ax_set_screen_cursor(int cursor)
{
    g_screen_cursor = cursor;
    hot_pointer(g_under);
}

int ax_screen_cursor(void) { return g_screen_cursor; }

AxControl *ax_popup_control(const AxControl *menu)
{
    for (AxControl *a = g_under; a; a = a->parent)
        if (a->popup)
            return a->popup == menu ? a : NULL;
    return NULL;
}

/* the Hint where the mouse is: the control's under it, else the nearest of its parents'; "" none */
const char *ax_hint_here(void)
{
    for (const AxControl *a = g_under; a; a = a->parent)
        if (a->hint && *a->hint)
            return a->hint;
    return "";
}

void ax_set_cursor(AxControl *c, int cursor)
{
    if (!c || c->cursor == cursor)
        return;
    c->cursor = cursor;
    for (AxControl *a = g_under; a; a = a->parent)
        if (a == c) {                       /* the mouse is over it now */
            hot_pointer(g_under);
            break;
        }
}

int ax_cursor(const AxControl *c) { return c ? c->cursor : 0; }

static void look_hot(AxControl *c)
{
    g_hot = c;
#ifdef AESXCL_GDI
    aesw_look_hot(c ? c->form->f->tree : NULL, c ? c->obj : -1);
#endif
}

void ax_look_hot(AxControl *c)
{
    look_hot(c);
    if (!c)
        hot_pointer(NULL);
}

/* a control freed, with what it holds (a form too): the hints no longer name it.  (A form's own hot control,
 * f->hot, is not always the look's: a control the mouse is over -- a TCodeEdit -- can be g_hot alone, and the loop
 * reads g_hot while the mouse stays on it, ax_evnt_m1) */
void ax_hints_forget(AxControl *c)
{
    for (AxControl *a = g_hot; a; a = a->parent)
        if (a == c) {
            ax_trace("hot %s forgotten (freed)", ax_trace_name(g_hot));
            ax_look_hot(NULL);
            break;
        }
    for (AxControl *a = g_under; a; a = a->parent)
        if (a == c) {
            hot_pointer(NULL);
            break;
        }
    for (AxControl *a = g_focus; a; a = a->parent)
        if (a == c) {
            ax_look_focus(NULL);
            break;
        }
}

/* the tree was built again: the hints name its objects */
void ax_hints_again(AxControl *form)
{
    if (g_focus && g_focus->form == form)
        ax_look_focus(g_focus);
    if (g_hot && g_hot->form == form)
        ax_look_hot(g_hot);
}

short ax_wkind(int border_style)
{
    switch (border_style) {
    case AX_BSNONE:
        return 0;
    case AX_BSSIZEABLE:
    case AX_BSSIZETOOLWIN:
        return NAME | CLOSER | MOVER | SIZER | FULLER | SMALLER;
    case AX_BSSINGLE:
        return NAME | CLOSER | MOVER | SMALLER;
    default:
        return NAME | CLOSER | MOVER;
    }
}

/* a form's window's kind: its border style's, and where the program's menu bar is in each window (Windows, X11)
 * none in a dialog's -- bsDialog, bsToolWindow, bsSizeToolWin, or one shown modally (as Windows's dialogs have none);
 * a form with a main menu of its own keeps it */
short ax_form_wkind(const AxControl *form)
{
    const struct ax_form *f = form->f;
    short k = ax_wkind(f->border_style);
    int icons = ax_more(form, AM_BORDERICONS);
    if (!(icons & 1))
        k = (short)(k & ~(CLOSER | SMALLER | FULLER));
    if (!(icons & 2))
        k = (short)(k & ~SMALLER);
    if (!(icons & 4))
        k = (short)(k & ~FULLER);
    if (k && f->wbar[AX_SBVERTICAL])        /* its own sliders (ax_form_scrollbar) */
        k = (short)(k | UPARROW | DNARROW | VSLIDE);
    if (k && f->wbar[AX_SBHORIZONTAL])
        k = (short)(k | LFARROW | RTARROW | HSLIDE);
#if defined(_WIN32) || !(defined(__GEMX__) || defined(__EMSCRIPTEN__) || defined(AESXCL_TOS))  /* (A12: TOS's one bar) */
    int b = f->border_style;
    if (k && !f->menu && (b == AX_BSDIALOG || b == AX_BSTOOLWINDOW || b == AX_BSSIZETOOLWIN || f->modal))
        k = (short)(k | AX_NOBAR);
#endif
    return k;
}

/* ---- the status bar in the window's frame ---------------------------------------------------------------- */

/* wind_set(h, WF_STATUSBAR, height, grip): the AES lays its sliders and sizer above and beside the last rows of the
 * window, which are the program's status bar.  The work area is then all of the window's inside, the sliders in it (the
 * rectangle list leaves them out); the client area stays what it is without that: all but the bar is placed as ever.
 * 0: this AES has it not (the Atari's, X11's); 1 GEM's frame; 2 Windows's, whose sizer is the bar's own grip */
static int foot_aes(void)
{
#ifdef AESXCL_TOS
    return 0;
#else
    static int has = -1;
    if (has < 0) {
        short a = 0, b, c, d;
        has = wind_get(0, WF_STATUSBAR, &a, &b, &c, &d) && (a == 1 || a == 2) ? a : 0;
    }
    return has;
#endif
}

#define FOOT_SLIDES (UPARROW | DNARROW | VSLIDE | LFARROW | RTARROW | HSLIDE)

AxControl *ax_form_foot(const AxControl *form, int *right, int *bottom, int *gap)
{
    if (!form || form->kind != AX_FORM || form->f->style == AX_FSMDICHILD || form->f->scroll || form->variant)
        return NULL;
    AxControl *bar = NULL;
    for (int i = 0; i < form->nkids; i++) {
        AxControl *k = form->kids[i];
        if (k->align == AX_ALBOTTOM && k->visible && (!bar || k->top > bar->top || (k->top == bar->top && k->kind == AX_STATUSBAR)))
            bar = k;
    }
    if (!bar || bar->kind != AX_STATUSBAR || bar->height <= 0)
        return NULL;
    short k = ax_form_wkind(form);
    if (!(k & (FOOT_SLIDES | SIZER)) || !foot_aes())
        return NULL;
    if (right || bottom) {
        short x, y, w0, h0, w1, h1, inner = foot_aes() == 1 ? (short)(k & ~SIZER) : k;
        wind_calc(WC_WORK, (short)(inner & ~FOOT_SLIDES), 0, 0, 1000, 1000, &x, &y, &w0, &h0);
        wind_calc(WC_WORK, inner, 0, 0, 1000, 1000, &x, &y, &w1, &h1);
        if (right)
            *right = w0 - w1;
        if (bottom)
            *bottom = h0 - h1;
    }
    if (gap)
        *gap = (k & SIZER) && foot_aes() == 1 ? 18 : 0;
    return bar;
}

int ax_foot_has_sizer(const AxControl *form)
{
    return foot_aes() == 1 && (ax_form_wkind(form) & SIZER) && ax_form_foot(form, NULL, NULL, NULL);
}

short ax_foot_kind(const AxControl *form)
{
    short k = ax_form_wkind(form);
    return ax_foot_has_sizer(form) ? (short)(k & ~SIZER) : k;
}

/* a program sets its form's client size, then makes the status bar: the window was made wider by the sizer's column,
 * which the bar then takes in.  The window is narrowed by it (or widened again, the bar gone), so the client area stays
 * what was asked for; not when the window's own size was set since */
void ax_foot_fit(AxControl *form)
{
    struct ax_form *f = form->f;
    if (!f->cs_w || f->whandle || foot_aes() != 1 || form->width != f->cs_w || form->height != f->cs_h)
        return;
    int has = ax_foot_has_sizer(form);
    if (has == f->cs_foot)
        return;
    short k = ax_form_wkind(form), x, y, w0, h0, w1, h1;
    wind_calc(WC_WORK, (short)(k & ~SIZER), 0, 0, 1000, 1000, &x, &y, &w0, &h0);
    wind_calc(WC_WORK, (short)(k | SIZER), 0, 0, 1000, 1000, &x, &y, &w1, &h1);
    form->width += has ? w1 - w0 : w0 - w1;
    form->height += has ? h1 - h0 : h0 - h1;
    f->cs_w = form->width, f->cs_h = form->height, f->cs_foot = has;
}

int ax_foot_grip(const AxControl *bar)
{
    const AxControl *form = bar->form;
    return foot_aes() == 2 && ax_form_foot(form, NULL, NULL, NULL) == bar && (ax_form_wkind(form) & SIZER) &&
           ax_window_state((AxControl *)form) != AX_WSMAXIMIZED;
}

/* the AES told the bar's height when it is another */
void ax_foot_sync(AxControl *form, short h)
{
    struct ax_form *f = form->f;
    AxControl *bar = ax_form_foot(form, NULL, NULL, NULL);
    int foot = bar ? bar->height : 0;
    if (h <= 0 || foot == f->foot)
        return;
    f->foot = foot;
    wind_set(h, WF_STATUSBAR, (short)foot, (short)(bar && ax_size_grip(bar)), 0, 0);
}

/* ---- the window's own sliders --------------------------------------------------------------------------- */

/* the form's window's slider, as the VCL's TForm.VertScrollBar and HorzScrollBar: a TScrollBar that is never laid
 * out or drawn in the form -- its numbers (Min, Max, PageSize, Position, SmallChange, LargeChange) are the window's
 * slider's, which moves it (WM_ARROWED, WM_VSLID, WM_HSLID: its OnScroll and OnChange, as a TScrollBar's).  The
 * window has the slider and its arrows from the first call; the form's client size stays as it was (its window,
 * already open, has them the next time it opens).  GemX's AES and Windows's have them; X11's and the web's frames
 * not yet (doc/a8-plan.md's L2): NULL there, the program's own TScrollBars instead */
AxControl *ax_form_scrollbar(AxControl *form, int kind)
{
#if !(defined(__GEMX__) || defined(_WIN32) || defined(AESXCL_TOS))     /* (A12: the Atari's AES has them) */
    (void)form, (void)kind;
    return NULL;
#endif
    if (!form || form->kind != AX_FORM || form->f->style == AX_FSMDICHILD || (kind != AX_SBHORIZONTAL && kind != AX_SBVERTICAL))
        return NULL;
    struct ax_form *f = form->f;
    if (f->wbar[kind])
        return f->wbar[kind];
    int x, y, w, h;
    ax_client_area(form, &x, &y, &w, &h);
    AxControl *c = ax_create(AX_SCROLLBAR, form, kind == AX_SBVERTICAL ? "VertScrollBar" : "HorzScrollBar");
    if (!c)
        return NULL;
    ax_set_sb_kind(c, kind);
    ax_set_tab_stop(c, 0);
    ax_set_visible(c, 0);
    f->wbar[kind] = c;
    f->wsl[kind][0] = f->wsl[kind][1] = -1;
    if (!f->whandle)
        ax_set_client_size(form, w, h);
    return c;
}

static int wbar_kind(const AxControl *c)
{
    const struct ax_form *f = c && c->form && c->form->kind == AX_FORM ? c->form->f : NULL;
    if (!f)
        return -1;
    return f->wbar[AX_SBVERTICAL] == c ? AX_SBVERTICAL : f->wbar[AX_SBHORIZONTAL] == c ? AX_SBHORIZONTAL : -1;
}

/* its numbers the window's slider's: its place and size in the AES's thousandths, set when they changed */
void ax_wbar_sync(AxControl *c)
{
    int k = wbar_kind(c);
    if (k < 0)
        return;
    struct ax_form *f = c->form->f;
    if (!f->whandle)
        return;
    const struct ax_sb *s = c->ud;
    long long span = (long long)s->max - s->min + 1;
    int pm = ax_sb_posmax(s);
    int size = s->page > 0 && span > 0 ? (int)(s->page * 1000LL / span) : -1;      /* -1: the AES's square */
    if (size > 1000)
        size = 1000;
    else if (s->page > 0 && size < 1)
        size = 1;
    int pos = pm > s->min ? (int)(((long long)(s->pos - s->min) * 1000 + (pm - s->min) / 2) / (pm - s->min)) : 0;
    short vs = k == AX_SBVERTICAL;
    if (f->wsl[k][1] != size) {
        f->wsl[k][1] = (short)size;
        wind_set(f->whandle, vs ? WF_VSLSIZE : WF_HSLSIZE, (short)size, 0, 0, 0);
    }
    if (f->wsl[k][0] != pos) {
        f->wsl[k][0] = (short)pos;
        wind_set(f->whandle, vs ? WF_VSLIDE : WF_HSLIDE, (short)pos, 0, 0, 0);
    }
}

/* the window's arrows, its track (a page) and its slider dragged: the bar's position, its OnScroll */
static void wbar_message(AxControl *form, const short *m)
{
    int k = m[0] == WM_ARROWED ? (m[4] <= WA_DNLINE ? AX_SBVERTICAL : AX_SBHORIZONTAL)
                               : m[0] == WM_VSLID ? AX_SBVERTICAL : AX_SBHORIZONTAL;
    AxControl *c = form->f->wbar[k];
    if (!c || !ax_effectively_enabled(c))
        return;
    struct ax_sb *s = c->ud;
    int was = s->pos;
    if (m[0] == WM_ARROWED) {
        static const int part[8] = { SBH_PAGEDEC, SBH_PAGEINC, SBH_DEC, SBH_INC,
                                     SBH_PAGEDEC, SBH_PAGEINC, SBH_DEC, SBH_INC };
        if (m[4] < 0 || m[4] > 7)
            return;
        ax_sb_step(s, part[m[4]]);
    } else {
        int pm = ax_sb_posmax(s), v = m[4] < 0 ? 0 : m[4] > 1000 ? 1000 : m[4];
        s->pos = s->min + (int)(((long long)v * (pm - s->min) + 500) / 1000);
    }
    ax_trace("control %s scrolled to %d", ax_trace_name(c), s->pos);
    if (s->pos == was) {
        form->f->wsl[k][0] = -1;            /* (the slider back where the position is) */
        ax_wbar_sync(c);
        return;
    }
    ax_wbar_sync(c);
    ax_fire(c, EV_SCROLL);
    ax_fire(c, EV_CHANGE);
}

/* the form shown modally or not any more: its kind's bar comes or goes (AX_NOBAR), its client size kept while it
 * has no window */
static void set_modal(AxControl *form, int on)
{
    int x, y, w, h;
    if (form->f->whandle) {
        form->f->modal = on;
        return;
    }
    ax_client_area(form, &x, &y, &w, &h);
    form->f->modal = on;
    ax_set_client_size(form, w, h);
}

static AxControl *form_of_handle(short h)
{
    for (int i = 0; i < ax_nforms; i++)
        if (ax_forms[i]->f->whandle == h && h > 0)
            return ax_forms[i];
    return NULL;
}

static AxControl *modal_top(void)
{
    return g_nmodal ? g_modal[g_nmodal - 1] : NULL;
}

/* ---- drawing -------------------------------------------------------------------------------------------- */

void ax_form_place_root(AxControl *form)
{
    struct ax_form *f = form->f;
    if (!f->whandle || !f->tree)
        return;
    short x, y, w, h;
    wind_get(f->whandle, WF_WORKXYWH, &x, &y, &w, &h);
    f->tree[0].ob_x = x, f->tree[0].ob_y = y;
    f->tree[0].ob_width = w, f->tree[0].ob_height = h;
}

static int inter(const GRECT *a, const GRECT *b, GRECT *r)
{
    short x0 = a->g_x > b->g_x ? a->g_x : b->g_x, y0 = a->g_y > b->g_y ? a->g_y : b->g_y;
    short x1 = (short)(a->g_x + a->g_w < b->g_x + b->g_w ? a->g_x + a->g_w : b->g_x + b->g_w);
    short y1 = (short)(a->g_y + a->g_h < b->g_y + b->g_h ? a->g_y + a->g_h : b->g_y + b->g_h);
    r->g_x = x0, r->g_y = y0, r->g_w = (short)(x1 - x0), r->g_h = (short)(y1 - y0);
    return r->g_w > 0 && r->g_h > 0;
}

/* the components with a window of the system's own: shown at their control's place, or hidden (open 0: the form's
 * window goes) */
static void native_sync(AxControl *p, int open)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (AX_NONVISUAL(c->kind))
            continue;
        if (ax_nat_kind(c))
            ax_nat_sync(c, !open ? -1 : ax_effectively_visible(c) && ax_scroll_shows(c));
        if (c->cls && c->cls->sync) {
            short x = 0, y = 0;
            int shown = !open ? -1 : ax_effectively_visible(c) && ax_scroll_shows(c);     /* -1: the window goes */
            if (shown > 0)
                ax_abs_xy(c, &x, &y);
            c->cls->sync(c, shown, x, y);
        }
        if (c->nkids)
            native_sync(c, open);
    }
}

void ax_native_sync(AxControl *form, int open)
{
    native_sync(form, open);
}

long ax_nfull, ax_npart;                    /* (AXSTATS: whole forms painted, parts) */

void ax_form_paint(AxControl *form, const GRECT *clip)
{
    struct ax_form *f = form->f;
    if (!f->whandle)
        return;
    if (f->locked) {                        /* ax_begin_update: painted once, at ax_end_update -- the areas held */
        if (!clip)
            f->pending = 2;
        else if (f->pending == 0)
            f->pending = 1, f->pend = *clip;
        else if (f->pending == 1) {
            short x1 = f->pend.g_x + f->pend.g_w, y1 = f->pend.g_y + f->pend.g_h;
            short cx1 = clip->g_x + clip->g_w, cy1 = clip->g_y + clip->g_h;
            f->pend.g_x = f->pend.g_x < clip->g_x ? f->pend.g_x : clip->g_x;
            f->pend.g_y = f->pend.g_y < clip->g_y ? f->pend.g_y : clip->g_y;
            f->pend.g_w = (short)((x1 > cx1 ? x1 : cx1) - f->pend.g_x);
            f->pend.g_h = (short)((y1 > cy1 ? y1 : cy1) - f->pend.g_y);
        }
        return;
    }
    if (clip)
        ax_npart++;
    else
        ax_nfull++;
    if (ax_nat_under(form))                 /* (all of it: a control drawn otherwise can be beside the part) */
        f->dirty = 1, clip = NULL;
    if (f->dirty || !f->tree) {
        ax_tree_build(form);
        ax_hints_again(form);
    }
    ax_foot_sync(form, f->whandle);
    ax_form_place_root(form);
    native_sync(form, ax_mdi_state(form) != AX_WSMINIMIZED);
    GRECT work, area, r, part;
    wind_get(f->whandle, WF_WORKXYWH, &work.g_x, &work.g_y, &work.g_w, &work.g_h);
    if (!clip)
        area = work;
    else if (!inter(clip, &work, &area))
        return;
    wind_update(BEG_UPDATE);
    wind_get(f->whandle, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    while (r.g_w > 0 && r.g_h > 0) {
        if (inter(&r, &area, &part))
            ax_scroll_draw(form, &part);
        wind_get(f->whandle, WF_NEXTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
    }
    ax_nat_painted(form, &area);
    wind_update(END_UPDATE);
    if (f->mdi)
        ax_mdi_painted(form, clip);
}

/* BeginUpdate, EndUpdate (as the VCL's WM_SETREDRAW): a form's changes painted once, at the end */
void ax_begin_update(AxControl *c)
{
    if (c && c->form)
        c->form->f->locked++;
}

void ax_end_update(AxControl *c)
{
    if (!c || !c->form || c->form->f->locked <= 0)
        return;
    struct ax_form *f = c->form->f;
    if (--f->locked == 0 && f->pending) {
        int whole = f->pending == 2;
        GRECT r = f->pend;
        f->pending = 0;
        ax_form_paint(c->form, whole ? NULL : &r);
        if (whole && f->mdi) {              /* (what was held may have been a part with children in it) */
            wind_get(f->whandle, WF_WORKXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
            ax_mdi_painted(c->form, &r);
        }
    }
}

void ax_invalidate(AxControl *c)
{
    if (c)
        ax_nat_stale(c);
    if (!c || c->painting)
        return;
    struct ax_form *f = c->form->f;
    if (!f->whandle || !f->tree || c->obj < 0 || f->dirty) {
        if (f->whandle)
            ax_form_paint(c->form, NULL);
        return;
    }
    if (c->kind == AX_FORM) {
        ax_form_paint(c, NULL);
        return;
    }
    if (ax_nat_covers(c)) {                 /* (Windows's own control shows it: what is under it waits for the form's) */
        ax_nat_defer(c);
        return;
    }
    ax_form_place_root(c->form);
    short x, y;
    objc_offset(f->tree, c->obj, &x, &y);
    GRECT r = { (short)(x - 3), (short)(y - 3), (short)(c->width + 6), (short)(c->height + 6) };
    ax_form_paint(c->form, &r);
}

/* a part of a control drawn again, x, y its own (TCodeEdit's caret, a line changed: not its whole picture) */
void ax_invalidate_rect(AxControl *c, short x, short y, short w, short h)
{
    if (!c || w <= 0 || h <= 0)
        return;
    struct ax_form *f = c->form->f;
    if (!f->whandle || !f->tree || c->obj < 0 || f->dirty || c->kind == AX_FORM) {
        ax_invalidate(c);
        return;
    }
    ax_form_place_root(c->form);
    short ox, oy;
    objc_offset(f->tree, c->obj, &ox, &oy);
    GRECT r = { (short)(ox + x), (short)(oy + y), w, h };
    ax_form_paint(c->form, &r);
}

/* ---- the focus ---------------------------------------------------------------------------------------------- */

static int takes_focus(const AxControl *c)
{
    return c->kind == AX_BUTTON || c->kind == AX_EDIT || c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON ||
           (c->cls && c->cls->focusable && ((c->kind != AX_PAINTBOX && c->variant != VAR_USERCONTROL) || c->tab_stop) &&
            !ax_mdi_part(c));
}

/* (A13 V7) a user control that has c in it has the focus too: its OnEnter and OnExit, as the focus comes into it from
 * outside and leaves it */
static int within(const AxControl *c, const AxControl *p)
{
    while (c && c != p)
        c = c->parent;
    return c != NULL;
}

static void fire_around(AxControl *of, const AxControl *other, int ev)
{
    AxControl *list[16];
    int n = 0;
    for (AxControl *p = of ? of->parent : NULL; p && n < 16; p = p->parent)
        if (p->variant == VAR_USERCONTROL && !within(other, p))
            list[n++] = p;
    for (int i = 0; i < n; i++)             /* (out of the inner one first, into the outer one first) */
        ax_fire(list[ev == EV_EXIT ? i : n - 1 - i], ev);
}

int ax_takes_focus(const AxControl *c)
{
    return c && takes_focus(c);
}

int ax_can_focus(const AxControl *c)
{
    return c && takes_focus(c) && ax_effectively_visible(c) && ax_effectively_enabled(c) &&
           (c->form->visible || c->form->f->whandle);
}

/* the default buttons: their ring shows where the focus is not on another button */
static void invalidate_defaults(AxControl *p)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *k = p->kids[i];
        if ((k->kind == AX_BUTTON || k->kind == AX_BITBTN) && k->is_default)
            ax_invalidate(k);
        if (k->nkids && !AX_NONVISUAL(k->kind))
            invalidate_defaults(k);
    }
}

void ax_focus_to(AxControl *form, AxControl *c, int by_key)
{
    struct ax_form *f = form->f;
    AxControl *old = f->active;
    if (c && (f->mdi || f->style == AX_FSMDICHILD))
        ax_mdi_focus(form);                 /* (A13 V7: an MDI form's own or a child's have the keys) */
    if (old == c)
        return;
    f->active = c;
    if (c)
        ax_scroll_in_view(c);
    OBJECT *t = f->tree;
    if (old && old->kind == AX_EDIT && t && old->xe_ready && !f->keys_off)
        edit_close(t, old->obj);
    if (c && c->kind == AX_EDIT && t && c->xe_ready && !f->keys_off) {
        edit_open(t, c->obj);
        if (by_key && ax_more(c, AM_AUTOSELECT))        /* TEdit.AutoSelect: the text selected when Tab brings the focus */
            edit_x_select(t, c->obj, 0, (long)strlen(c->ebuf));
    }
    if (!g_nmodal || modal_top() == form)
        ax_look_focus(c);
    if (t)
        ax_tree_sync(form);                 /* the default button's ring follows the focus */
    if (old && old->cls && old->cls->focus && f->whandle)
        old->cls->focus(old, 0);
    if (c && c->cls && c->cls->focus && f->whandle)
        c->cls->focus(c, 1);
    if (f->whandle) {                       /* what shows the focus: the two controls, the default buttons' rings */
        ax_begin_update(form);
        if (old)
            ax_invalidate(old);
        if (c)
            ax_invalidate(c);
        invalidate_defaults(form);
        ax_end_update(form);
        ax_nat_push(c);
        ax_nat_focus(form);
    }
    if (old && old->edges)
        ax_edges_leave(old);
    /* (a list's editor left, come to from elsewhere: the list is) */
    AxControl *out = old && old->inner && !within(c, old->parent) ? old->parent : NULL;
    if (old && !within(c, old))
        ax_fire(old, EV_EXIT);
    if (out && ax_alive(out))
        ax_fire(out, EV_EXIT);
    fire_around(old, c, EV_EXIT);
    fire_around(c, old, EV_ENTER);
    if (c && ax_alive(c) && c->inner && !within(old, c->parent))
        ax_fire(c->parent, EV_ENTER);
    if (c && !within(old, c))
        ax_fire(c, EV_ENTER);
}

void ax_set_focus(AxControl *c)
{
    if (c && ax_can_focus(c))
        ax_focus_to(c->form, c, 1);
}

int ax_has_keys(const AxControl *c)
{
    return c->form->f->active == c && !c->form->f->keys_off;
}

int ax_focused(const AxControl *c)
{
    return c && ax_has_keys(c);
}

AxControl *ax_active_control(const AxControl *form)
{
    AxControl *a = form && form->f ? form->f->active : NULL;
    return a && a->inner ? a->parent : a;
}

/* the controls the focus visits, in TabOrder, depth first */
static void tab_list(AxControl *p, AxControl **out, int *n, int max)
{
    AxControl *k[256];
    int m = 0;
    for (int i = 0; i < p->nkids && m < 256; i++)
        k[m++] = p->kids[i];
    for (int i = 1; i < m; i++)             /* by TabOrder, stable */
        for (int j = i; j > 0 && k[j - 1]->tab_order > k[j]->tab_order; j--) {
            AxControl *x = k[j];
            k[j] = k[j - 1], k[j - 1] = x;
        }
    for (int i = 0; i < m; i++) {
        AxControl *c = k[i];
        if (!c->visible || !c->enabled || AX_NONVISUAL(c->kind))
            continue;
        if (takes_focus(c) && c->tab_stop && *n < max) {
            int skip = 0;
            if (c->kind == AX_RADIOBUTTON && !c->checked)   /* a group's checked radio only, if it has one */
                for (int j = 0; j < p->nkids; j++)
                    if (p->kids[j]->kind == AX_RADIOBUTTON && p->kids[j]->checked && p->kids[j]->visible)
                        skip = 1;
            if (!skip)
                out[(*n)++] = c;
        }
        if (c->nkids)
            tab_list(c, out, n, max);
    }
}

static void tab(AxControl *form, int back)
{
    AxControl *list[512];
    int n = 0, at = -1;
    tab_list(form, list, &n, 512);
    if (!n)
        return;
    for (int i = 0; i < n; i++)
        if (list[i] == form->f->active)
            at = i;
    int next = at < 0 ? (back ? n - 1 : 0) : back ? (at - 1 + n) % n : (at + 1) % n;
    ax_focus_to(form, list[next], 1);
}

/* ---- clicks ---------------------------------------------------------------------------------------------- */

void ax_do_click(AxControl *c)
{
    switch (c->kind) {
    case AX_CHECKBOX: {
        int st = c->checked == AX_CBUNCHECKED ? (c->allow_grayed ? AX_CBGRAYED : AX_CBCHECKED)      /* (the VCL's order) */
               : c->checked == AX_CBGRAYED ? AX_CBCHECKED : AX_CBUNCHECKED;
        ax_set_state(c, st);                /* (OnClick) */
        break;
    }
    case AX_RADIOBUTTON:
        if (!c->checked)
            ax_set_state(c, AX_CBCHECKED);
        break;
    case AX_BUTTON:
        if (c->modal_result)                /* TButton.Click: the form's ModalResult first */
            c->form->modal_result = c->modal_result;
        if (c->modal_result && c->rsc_obj >= 0)     /* a resource's EXIT button: which (ax_rsc_exit_object) */
            c->form->f->exit_obj = c->rsc_obj;
        ax_fire(c, EV_CLICK);
        break;
    default:
        if (!ax_tool_click(c))              /* a tool, speed or bitmap button's Down, group, ModalResult */
            ax_fire(c, EV_CLICK);
        break;
    }
}

static AxControl *control_at(AxControl *form, short mx, short my)
{
    struct ax_form *f = form->f;
    if (!f->tree || f->dirty)
        ax_form_paint(form, NULL);
    ax_form_place_root(form);
    AxControl *c, *line[32];
    int n = 0;
    for (;;) {                              /* (a TLine takes no mouse: what is under its box does) */
        short obj = ax_scroll_find(form, mx, my);
        c = obj >= 0 && obj < f->nobj ? f->objctl[obj] : NULL;
        if (!c || c->variant != VAR_LINE || n == 32)
            break;
        line[n++] = c;
        f->tree[obj].ob_flags |= OF_HIDETREE;
    }
    while (n > 0)
        f->tree[line[--n]->obj].ob_flags &= ~OF_HIDETREE;
    return c;
}

static AxControl *form_at(short mx, short my)
{
    return form_of_handle(wind_find(mx, my));
}

static AxControl *g_mup;                    /* (A13) the control whose OnMouseUp a press waits to tell */
static int g_mup_button;
static void mouse_up_now(short mx, short my, short ks);

/* the button held down on c: 1 let go over it.  pressed: c drawn pressed while the mouse is over it */
static int track(AxControl *c, int pressed)
{
    struct ax_form *f = c->form->f;
    short x, y, mx, my, mb, ks, key, clk, msg[16];
    ax_form_place_root(c->form);
    objc_offset(f->tree, c->obj, &x, &y);
    short w = (short)c->width, h = (short)c->height;
    int inside = 1;
#ifdef _WIN32
    ax_nat_held = c, ax_nat_push(c);        /* (shown now: the program's loop waits for the button) */
#endif
    if (pressed) {
        f->tree[c->obj].ob_state |= OS_SELECTED;
        ax_invalidate(c);
    }
    for (;;) {
        short ev = evnt_multi(MU_BUTTON | MU_M1, 1, 1, 0, (short)(inside ? 1 : 0), x, y, w, h, 0, 0, 0, 0, 0, msg, 0,
                              &mx, &my, &mb, &ks, &key, &clk);
        if (ev & MU_BUTTON) {
            inside = mx >= x && my >= y && mx < x + w && my < y + h;
#ifdef _WIN32
            ax_nat_held = NULL, ax_nat_push(c);
#endif
            mouse_up_now(mx, my, ks);       /* (A13: before its OnClick, as VB6's) */
            break;
        }
        if (ev & MU_M1) {
            inside = !inside;
#ifdef _WIN32
            ax_nat_held = inside ? c : NULL, ax_nat_push(c);
#endif
            if (pressed) {
                if (inside)
                    f->tree[c->obj].ob_state |= OS_SELECTED;
                else
                    f->tree[c->obj].ob_state &= (unsigned short)~OS_SELECTED;
                ax_invalidate(c);
            }
        }
    }
    if (pressed) {
        f->tree[c->obj].ob_state &= (unsigned short)~OS_SELECTED;
        ax_invalidate(c);
    }
    return inside;
}

void ax_wait_release(void)
{
    short mx, my, mb, ks, key, clk, msg[16];
    evnt_multi(MU_BUTTON, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, msg, 0, &mx, &my, &mb, &ks, &key, &clk);
}

/* an edit field's selection with the mouse held */
static void drag_select(AxControl *c)
{
    struct ax_form *f = c->form->f;
    short mx, my, mb, ks, key, clk, msg[16];
    graf_mkstate(&mx, &my, &mb, &ks);
    for (;;) {
        short ev = evnt_multi(MU_BUTTON | MU_M1, 1, 1, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg, 0, &mx, &my, &mb, &ks,
                              &key, &clk);
        ax_form_place_root(c->form);
        if (!ax_nat_pointed(c, 0)) {
            edit_x_point(f->tree, c->obj, f->whandle, mx, my, 1, 0);
            ax_nat_push(c);
        }
        if (ev & MU_BUTTON)
            break;
    }
    mouse_up_now(mx, my, ks);
}

int ax_is_hot(const AxControl *c)
{
    return c && c == g_hot;
}

void ax_abs_xy(const AxControl *c, short *x, short *y)
{
    struct ax_form *f = c->form->f;
    if (f->tree && c->obj >= 0 && !f->dirty) {
        ax_form_place_root(c->form);
        objc_offset(f->tree, c->obj, x, y);
        return;
    }
    short wx = 0, wy = 0, ww, wh;
    if (f->whandle)
        wind_get(f->whandle, WF_WORKXYWH, &wx, &wy, &ww, &wh);
    int cx, cy, cw, ch;
    ax_client_rect(c, &cx, &cy, &cw, &ch);
    *x = (short)(wx + cx), *y = (short)(wy + cy);
}

int ax_mouse_button = AX_MBLEFT;
static int g_clicks = 1;
static long long run_timers(int fire);
static int alive(const AxControl *c);

int ax_mouse_clicks(void)
{
    return g_clicks;
}

/* ---- drag and drop (A13): the VCL's.  A press on a control whose DragMode is automatic, or whose handler called
 * ax_begin_drag, moved far enough: the program is told where it goes (EV_DRAG: the source's) until it is let go;
 * Escape: nothing dropped.  drag_go: 1 it was dragged, the press is over */
static struct { AxControl *c; int threshold, on, stop; } g_drag;

void ax_begin_drag(AxControl *c, int threshold)
{
    short mx, my, b, ks;
    graf_mkstate(&mx, &my, &b, &ks);
    if (c && c->ev[EV_DRAG].fn && (b & 3) && !g_drag.on)
        g_drag.c = c, g_drag.threshold = threshold;
}

/* 1: dropped where it is, if it may be; 0: not */
void ax_end_drag(int drop)
{
    if (g_drag.on)
        g_drag.stop = drop ? 2 : 1;
    else
        g_drag.c = NULL;
}

int ax_dragging(const AxControl *c) { return g_drag.on && g_drag.c == c; }

static int drag_tell(AxControl *c, int what, AxControl *target, short mx, short my)
{
    short x = 0, y = 0;
    if (!alive(c) || !c->ev[EV_DRAG].fn)
        return 0;
    if (target)
        ax_abs_xy(target, &x, &y);
    return ((AxDragEvent)c->ev[EV_DRAG].fn)(c, what, target, mx - x, my - y, c->ev[EV_DRAG].data);
}

static int drag_go(short mask, short px, short py, int press)
{
    AxControl *c = g_drag.c, *over = NULL;
    int far = g_drag.threshold, takes = 0, moved = 1, was = g_screen_cursor, drop = 0;
    short mx, my, b, ks, key, clk, msg[16];
    if (!alive(c)) {                        /* (the handler that began it has freed it) */
        g_drag.c = NULL;
        return 0;
    }
    graf_mkstate(&mx, &my, &b, &ks);
    while (far > 0 && abs(mx - px) < far && abs(my - py) < far) {
        if (!(b & mask) || !alive(c) || g_drag.c != c) {    /* let go where it was: a click */
            g_drag.c = NULL;
            return 0;
        }
        if (evnt_multi(MU_BUTTON | MU_M1 | MU_TIMER, 1, mask, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg, 50, &mx, &my, &b,
                       &ks, &key, &clk) & MU_BUTTON)
            b = 0;
        run_timers(1);
    }
    if (press && c->cls && c->cls->mouse &&     /* a list's row is chosen first, as the VCL's */
        (c->kind == AX_LISTBOX || c->kind == AX_LISTVIEW || c->kind == AX_TREEVIEW || c->kind == AX_STRINGGRID)) {
        short x, y;
        ax_abs_xy(c, &x, &y);
        c->cls->mouse(c, AXM_DOWN, px - x, py - y, 1, ks);
        if (alive(c))
            c->cls->mouse(c, AXM_UP, px - x, py - y, 1, ks);
        if (!alive(c)) {
            g_drag.c = NULL;
            return 1;
        }
    }
    tip_hide(1);
    g_drag.on = 1, g_drag.stop = 0;
    int cursor = ax_more(c, AM_DRAGCURSOR);
    drag_tell(c, AX_DRAGSTART, NULL, mx, my);
    while (alive(c) && !g_drag.stop) {
        if (moved) {
            AxControl *form = form_at(mx, my);
            AxControl *t = form && !(g_nmodal && form != modal_top()) ? control_at(form, mx, my) : NULL;
            if (t != over) {
                if (over && alive(over))
                    drag_tell(c, AX_DRAGLEAVE, over, mx, my);
                over = t;
                takes = t ? drag_tell(c, AX_DRAGENTER, t, mx, my) : 0;
            } else if (t)
                takes = drag_tell(c, AX_DRAGMOVE, t, mx, my);
            g_screen_cursor = takes ? cursor : AX_CRNODROP;
            hot_pointer(g_under);
        }
        if (!(b & mask)) {
            drop = 1;
            break;
        }
        short ev = evnt_multi(MU_BUTTON | MU_M1 | MU_TIMER | MU_KEYBD, 1, mask, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg,
                              50, &mx, &my, &b, &ks, &key, &clk);
        moved = (ev & (MU_M1 | MU_BUTTON)) != 0;
        if ((ev & MU_KEYBD) && (key & 0xFF) == 0x1B)
            break;
        if (ev & MU_BUTTON)
            b = 0;
        run_timers(1);
    }
    if (g_drag.stop)
        drop = g_drag.stop == 2;
    g_screen_cursor = was;
    hot_pointer(g_under);
    if (over && !alive(over))
        over = NULL;
    if (over && !(drag_tell(c, AX_DRAGLEAVE, over, mx, my) && drop && alive(over)))
        over = NULL;                        /* (left before a drop too, as the VCL: its answer says whether) */
    g_drag.on = 0, g_drag.c = NULL;
    if (over)
        drag_tell(c, AX_DRAGDROP, over, mx, my);
    drag_tell(c, AX_DRAGEND, over && alive(over) ? over : NULL, mx, my);
    if (b & mask)                           /* (ended with the button still down) */
        ax_wait_release();
    return 1;
}

/* a self-drawn component's mouse: pressed, held (moved, or every 50 ms: its repeats), let go (the left button, or
 * the right: BUTTON) */
static void ud_mouse(AxControl *c, short mx, short my, short clicks, short ks, int button)
{
    short x, y, mb, key, clk, msg[16];
    short mask = button == AX_MBRIGHT ? 2 : 1;
    ax_mouse_button = button;
    g_clicks = clicks > 0 ? clicks : 1;
    ax_abs_xy(c, &x, &y);
    c->cls->mouse(c, AXM_DOWN, mx - x, my - y, clicks, ks);
    if (alive(c) && (c->kind == AX_SCROLLBAR || c->kind == AX_BITBTN))
        ax_nat_push(c);                     /* (shown now: the program's loop waits for the button) */
    g_clicks = 1;
    for (;;) {
        if (g_drag.c) {                     /* (its handler began to drag it) */
            if (drag_go(mask, mx, my, 0))
                break;
        }
        if (!alive(c) || !c->form->f->whandle)
            break;
        short ev = evnt_multi(MU_BUTTON | MU_M1 | MU_TIMER, 1, mask, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg, 50, &mx,
                              &my, &mb, &ks, &key, &clk);
        ax_abs_xy(c, &x, &y);
        if (ev & MU_BUTTON) {
            c->cls->mouse(c, AXM_UP, mx - x, my - y, 1, ks);
            break;
        }
        c->cls->mouse(c, AXM_HOLD, mx - x, my - y, 1, ks);
        if (alive(c) && (c->kind == AX_SCROLLBAR || c->kind == AX_BITBTN))
            ax_nat_push(c);
        if (ax_fires_own_mouse(c))   /* (the program's timers go on while a button is held on it: the VCL's) */
            run_timers(1);
        else if (ax_tick_hook)              /* (a component's own: TCodeEdit's scroll while selecting past an edge) */
            ax_tick_hook(1);
    }
    ax_mouse_button = AX_MBLEFT;
}

/* the right button on a paint box with OnMouseDown or OnMouseUp and no PopupMenu (its own or a parent's): its mouse */
static int right_to_paintbox(AxControl *c)
{
    if (!ax_fires_own_mouse(c) || (!c->ev[EV_MOUSEDOWN].fn && !c->ev[EV_MOUSEUP].fn))
        return 0;
    for (AxControl *p = c; p; p = p->parent)
        if (p->popup)
            return 0;
    return 1;
}

/* the right button: the control's PopupMenu, or its parent's, at the mouse */
void ax_context_menu(AxControl *c, short mx, short my)
{
    for (; c; c = c->parent) {
        AxContextEvent fn = (AxContextEvent)c->ev[EV_CONTEXT].fn;
        if (fn) {                           /* OnContextPopup: its own */
            short x, y;
            ax_abs_xy(c, &x, &y);
            if (fn(c, mx - x, my - y, c->ev[EV_CONTEXT].data) || !alive(c))
                return;
        }
        if (c->popup) {
            ax_popup(c->popup, mx, my);
            return;
        }
    }
}

int ax_focus_came;

static void click_do(short mx, short my, short mb, short clicks, short ks)
{
    tip_hide(1);
    ax_item_edit_wait(NULL, 0);
    AxControl *form = form_at(mx, my);
    if (!form || (g_nmodal && form != modal_top()))
        return;
    AxControl *c = control_at(form, mx, my);
    if (!c || !ax_effectively_enabled(c))
        return;
    struct ax_form *f = form->f;
    if ((mb & 2) && !(mb & 1)) {
        if (takes_focus(c))
            ax_focus_to(form, c, 0);
        if (right_to_paintbox(c))
            ud_mouse(c, mx, my, clicks, ks, AX_MBRIGHT);
        else
            ax_context_menu(c, mx, my);
        return;
    }
    if (c->cls && c->cls->mouse) {
        ax_focus_came = f->active != c;
        if (takes_focus(c) && c->cls->focusable)
            ax_focus_to(form, c, 0);
        ud_mouse(c, mx, my, clicks, ks, AX_MBLEFT);
        if (clicks >= 2 && alive(c))
            ax_fire(c, EV_DBLCLICK);
        return;
    }
    switch (c->kind) {
    case AX_BUTTON:
        ax_focus_to(form, c, 0);
        if (track(c, 1))
            ax_do_click(c);
        break;
    case AX_CHECKBOX:
    case AX_RADIOBUTTON:
        ax_focus_to(form, c, 0);
        if (track(c, 0))
            ax_do_click(c);
        break;
    case AX_EDIT:
        ax_focus_to(form, c, 0);
        ax_form_place_root(form);
        if (!ax_nat_pointed(c, 0)) {
            edit_x_point(f->tree, c->obj, f->whandle, mx, my, (short)((ks & 3) != 0), (short)(clicks >= 2));
            ax_nat_push(c);
        }
        if (clicks < 2)
            drag_select(c);
        if (alive(c))
            ax_nat_pointed(c, 1);
        break;
    default:
        ax_fire(c, EV_CLICK);
        break;
    }
    if (clicks >= 2 && alive(c))            /* (its OnClick may have freed it) */
        ax_fire(c, EV_DBLCLICK);
}


static void fire_mouse(AxControl *c, int ev, int button, short ks, short mx, short my)
{
    short x, y;
    ax_abs_xy(c, &x, &y);
    ((AxMouseEvent)c->ev[ev].fn)(c, button, (unsigned)(ks & 0xFF), mx - x, my - y, c->ev[ev].data);
}

/* the OnMouseUp a press waits to tell (click): as the button is let go */
static void mouse_up_now(short mx, short my, short ks)
{
    AxControl *c = g_mup;
    g_mup = NULL;
    if (c && alive(c) && c->ev[EV_MOUSEUP].fn)
        fire_mouse(c, EV_MOUSEUP, g_mup_button, ks, mx, my);
}

/* (A13) the mouse on a control that is not a paint box (its own does this), or on a form where it has no control:
 * OnMouseDown, what a press does there, OnMouseMove as it moves held, OnMouseUp as it is let go -- VB6's order: a
 * button's, a check box's OnMouseUp as it is let go (track), before its OnClick; a label's, an image's, a form's
 * OnClick after its OnMouseUp */
static void click(short mx, short my, short mb, short clicks, short ks)
{
    AxControl *form = form_at(mx, my), *c = NULL;
    if (!g_nmodal && form && (form->f->style == AX_FSMDICHILD) && ax_mdi_press(mx, my, mb, clicks))
        return;                             /* (A13 V7: a child's title, border or button) */
    if (form && !(g_nmodal && form != modal_top()))
        c = control_at(form, mx, my);
    g_drag.c = NULL;
    if (c && (mb & 1) && clicks < 2 && ax_more(c, AM_DRAGMODE) && c->ev[EV_DRAG].fn && ax_effectively_enabled(c)) {
        g_drag.c = c, g_drag.threshold = 5;
        if (drag_go(1, mx, my, 1))
            return;
    }
    if (!c || ax_fires_own_mouse(c) || !ax_effectively_enabled(c) ||
        !(c->ev[EV_MOUSEDOWN].fn || c->ev[EV_MOUSEMOVE].fn || c->ev[EV_MOUSEUP].fn)) {
        click_do(mx, my, mb, clicks, ks);
        return;
    }
    int button = (mb & 2) && !(mb & 1) ? AX_MBRIGHT : AX_MBLEFT;
    int plain = button == AX_MBLEFT && !(c->cls && c->cls->mouse) && c->kind != AX_BUTTON && c->kind != AX_CHECKBOX &&
                c->kind != AX_RADIOBUTTON && c->kind != AX_EDIT;    /* (click_do's own: an OnClick, at once) */
    short mask = button == AX_MBRIGHT ? 2 : 1, px = mx, py = my, pks = ks, b, key, clk, msg[16];
    g_clicks = clicks > 0 ? clicks : 1;
    if (c->ev[EV_MOUSEDOWN].fn)
        fire_mouse(c, EV_MOUSEDOWN, button, ks, mx, my);
    g_clicks = 1;
    if (!alive(c) || (g_drag.c && drag_go(mask, mx, my, 1)))
        return;
    if (!plain) {
        g_mup = c, g_mup_button = button;
        click_do(px, py, mb, clicks, pks);
    }
    graf_mkstate(&mx, &my, &b, &ks);
    while ((b & mask) && alive(c) && c->form->f->whandle) {     /* still held: its moves, until let go */
        short ev = evnt_multi(MU_BUTTON | MU_M1 | MU_TIMER, 1, mask, 0, 1, mx, my, 1, 1, 0, 0, 0, 0, 0, msg, 50, &mx,
                              &my, &b, &ks, &key, &clk);
        if (ev & MU_BUTTON)
            break;
        if ((ev & MU_M1) && alive(c) && c->ev[EV_MOUSEMOVE].fn)
            fire_mouse(c, EV_MOUSEMOVE, button, ks, mx, my);
        if (g_drag.c && drag_go(mask, mx, my, 0))
            return;
        run_timers(1);
    }
    if (!plain) {
        mouse_up_now(mx, my, ks);           /* (when the press's own wait has not told it) */
        return;
    }
    if (!alive(c))
        return;
    if (c->ev[EV_MOUSEUP].fn)
        fire_mouse(c, EV_MOUSEUP, button, ks, mx, my);
    if (alive(c))
        click_do(px, py, mb, clicks, pks);
}

/* ---- hints (A6b): a tool tip, the mouse resting on a control with a Hint (or a parent's, as the VCL's) -------- */

void aesw_tooltip(const char *s, short x, short y);     /* (the shell's: tip_win.c) */
long long ax_now_ms(void);
static AxControl *g_tipc;                   /* the control whose hint the mouse is on */
static long long g_tip_since;               /* since when (shown: since then) */
static int g_tip_pause = 600, g_tip_time = 5000;
static int g_tip_state;                     /* 0 waiting, 1 shown, 2 done (a click, a key, its time over) */

static AxControl *hinted(AxControl *c)
{
    for (; c; c = c->kind == AX_FORM ? NULL : c->parent)
        if (c->hint && *c->hint)
            return c;
    return NULL;
}

static void tip_hide(int done)
{
    if (g_tip_state == 1)
        aesw_tooltip(NULL, 0, 0);
    g_tip_state = done ? 2 : 0;
}

static void tip_at(AxControl *form, short mx, short my)
{
    AxControl *c = form && form->f->tree && (!g_nmodal || form == modal_top()) ? hinted(control_at(form, mx, my)) : NULL;
    if (c && (!ax_hints() || !ax_shows_hint(c)))
        c = NULL;
    if (c == g_tipc)
        return;
    tip_hide(0);
    g_tipc = c;
    g_tip_since = ax_now_ms();
}

/* shown after 0.6 s at rest, gone after 5 s; a Hint's short part (before a '|') */
static void tip_tick(void)
{
    if (!g_tipc || g_tip_state == 2)
        return;
    long long now = ax_now_ms();
    if (g_tip_state == 0 && now - g_tip_since >= g_tip_pause) {
        char t[512];
        snprintf(t, sizeof(t), "%s", g_tipc->hint);
        char *bar = strchr(t, '|');
        if (bar)
            *bar = '\0';
        short mx, my, mb, mk;
        graf_mkstate(&mx, &my, &mb, &mk);
        aesw_tooltip(t, mx, (short)(my + 22));
        ax_trace("hint %s %s at %d,%d", ax_trace_name(g_tipc), ax_trace_q(t), mx, my + 22);
        g_tip_state = 1, g_tip_since = now;
    } else if (g_tip_state == 1 && now - g_tip_since >= g_tip_time)
        tip_hide(1);
}

void ax_set_hint_times(int pause, int hide)
{
    if (pause >= 0)
        g_tip_pause = pause;
    if (hide >= 0)
        g_tip_time = hide;
}

int ax_hint_pause(void) { return g_tip_pause; }
int ax_hint_hide_pause(void) { return g_tip_time; }

/* c goes (freed, hidden): its tip, or one of its controls', with it */
void ax_hint_forget(AxControl *c)
{
    for (AxControl *a = g_tipc; a; a = a->parent)
        if (a == c) {
            tip_hide(0);
            g_tipc = NULL;
            return;
        }
}

void ax_set_hint(AxControl *c, const char *s)
{
    if (!c)
        return;
    free(c->hint);
    c->hint = s && *s ? strdup(s) : NULL;
    ax_action_own(c, AXO_HINT);
    if (c->kind == AX_ACTION)
        ax_action_changed(c);
    if (c == g_tipc && !c->hint)
        ax_hint_forget(c);
}

const char *ax_hint(const AxControl *c) { return c && c->hint ? c->hint : ""; }

AxControl *ax_hint_shown(void) { return g_tip_state == 1 ? g_tipc : NULL; }

void ax_set_text_hint(AxControl *c, const char *s)
{
    if (!c)
        return;
    free(c->hint_text);
    c->hint_text = s && *s ? strdup(s) : NULL;
    ax_changed(c);
}

const char *ax_text_hint(const AxControl *c) { return c && c->hint_text ? c->hint_text : ""; }

/* ---- the control under the mouse ------------------------------------------------------------------------ */

/* the control under the mouse with OnMouseOver (no button held), or NULL */
static AxControl *over_at(AxControl *form, short mx, short my)
{
    if (!form || !form->f->tree || (g_nmodal && form != modal_top()))
        return NULL;
    AxControl *c = control_at(form, mx, my);
    return c && c->ev[EV_MOUSEOVER].fn && ax_effectively_enabled(c) ? c : NULL;
}

static AxControl *g_over;                   /* the control OnMouseOver last told, until the mouse leaves it */

/* C still one of the forms' controls (the one the mouse left may have gone meanwhile) */
static int alive_in(const AxControl *p, const AxControl *c)
{
    if (p == c)
        return 1;
    for (int i = 0; i < p->nkids; i++)
        if (alive_in(p->kids[i], c))
            return 1;
    return 0;
}

static int alive(const AxControl *c)
{
    for (int i = 0; i < ax_nforms; i++)
        if (alive_in(ax_forms[i], c))
            return 1;
    return 0;
}

int ax_alive(const AxControl *c)
{
    return alive(c);
}

static void mouse_over(AxControl *form, short mx, short my)
{
    static short lx = -1, ly = -1;
    short b, k, x, y;
    if (mx == lx && my == ly)
        return;
    lx = mx, ly = my;
    graf_mkstate(&x, &y, &b, &k);
    AxControl *c = b ? NULL : over_at(form, mx, my);
    if (g_over && g_over != c) {            /* the mouse left it: told once, x = y = -1 */
        AxControl *o = g_over;
        g_over = NULL;
        if (alive(o) && o->ev[EV_MOUSEOVER].fn)
            ((AxMouseEvent)o->ev[EV_MOUSEOVER].fn)(o, AX_MBNONE, (unsigned)(k & 0xFF), -1, -1,
                                                   o->ev[EV_MOUSEOVER].data);
    }
    if (!c)
        return;
    g_over = c;
    ax_abs_xy(c, &x, &y);
    ((AxMouseEvent)c->ev[EV_MOUSEOVER].fn)(c, AX_MBNONE, (unsigned)(k & 0xFF), mx - x, my - y,
                                           c->ev[EV_MOUSEOVER].data);
}

static void hot_at(short mx, short my)
{
    AxControl *form = form_at(mx, my), *c = NULL, *under = NULL;
    tip_at(form, mx, my);
    mouse_over(form, mx, my);
    if (form && form->f->tree && (!g_nmodal || form == modal_top())) {
        c = under = control_at(form, mx, my);
        if (c && (!(c->kind == AX_BUTTON || c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON || c->cls) ||
                  !ax_effectively_enabled(c)))
            c = NULL;
    }
    g_edge = under || g_nmodal ? 0 : ax_mdi_cursor(mx, my);
    short ux = 0, uy = 0;
    if (under)
        ax_abs_xy(under, &ux, &uy);
    g_link = under && ax_link_over(under, mx - ux, my - uy);
    hot_pointer(under);
    if (c == g_hot)
        return;
    AxControl *old = g_hot;
    look_hot(c);
    if (old)
        ax_invalidate(old);
    if (c)
        ax_invalidate(c);
}

/* ---- keys ----------------------------------------------------------------------------------------------- */

/* OnKeyDown: 0 the handler took the key (set it 0).  A key word 0 is a character with no byte of the program's set
 * and no key of GEM's (日, an input method's text; GemX's N9e) -- its Unicode alone: not taken for that (W7) */
static int key_down(AxControl *c, uint16_t *k, short ks)
{
    uint16_t was = *k;
    if (c && c->ev[EV_KEYDOWN].fn)
        ((AxKeyEvent)c->ev[EV_KEYDOWN].fn)(c, k, (unsigned)ks, c->ev[EV_KEYDOWN].data);
    return *k != 0 || !was;
}

static int key_press(AxControl *c, uint32_t *ch)
{
    if (c && c->ev[EV_KEYPRESS].fn)
        ((AxKeyPressEvent)c->ev[EV_KEYPRESS].fn)(c, ch, c->ev[EV_KEYPRESS].data);
    return *ch != 0;
}

static AxControl *find_accel(AxControl *p, unsigned letter)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (!c->visible || !c->enabled || AX_NONVISUAL(c->kind))
            continue;
        if (c->accel == letter)
            return c;
        AxControl *in = c->nkids ? find_accel(c, letter) : NULL;
        if (in)
            return in;
    }
    return NULL;
}

static AxControl *first_focus(AxControl *p)
{
    AxControl *list[512];
    int n = 0;
    tab_list(p, list, &n, 512);
    return n ? list[0] : NULL;
}

static AxControl *find_flag(AxControl *p, int cancel)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (!c->visible || !c->enabled)
            continue;
        if ((c->kind == AX_BUTTON || c->kind == AX_BITBTN) && (cancel ? c->is_cancel : c->is_default))
            return c;
        AxControl *in = c->nkids ? find_flag(c, cancel) : NULL;
        if (in)
            return in;
    }
    return NULL;
}

/* the next or the previous radio button of a's group */
static AxControl *radio_step(AxControl *a, int back)
{
    AxControl *p = a->parent;
    int at = -1;
    for (int i = 0; i < p->nkids; i++)
        if (p->kids[i] == a)
            at = i;
    for (int k = 1; k < p->nkids; k++) {
        AxControl *c = p->kids[(at + (back ? -k : k) + p->nkids * 2) % p->nkids];
        if (c->kind == AX_RADIOBUTTON && c->visible && c->enabled)
            return c;
    }
    return NULL;
}

/* (A13) the keys a program sends its own forms (ax_send_key): one is handled a round, after what the user typed */
static struct { uint16_t key; short ks; uint32_t ch; } g_sent[256];
static int g_sent_at, g_nsent;
static uint32_t g_sent_ch;                  /* the character of the one handled now, 0 the code's own */

void ax_send_key(uint16_t key, int ks, uint32_t ch)
{
    if (g_nsent == 256)
        return;
    int i = (g_sent_at + g_nsent++) % 256;
    g_sent[i].key = key, g_sent[i].ks = (short)ks, g_sent[i].ch = ch;
}

static void key_do(short key, short ks)
{
    tip_hide(1);
    ax_item_edit_wait(NULL, 0);
    short top, d1, d2, d3;
    wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
    AxControl *form = form_of_handle(top);
    static int log = -1;
    if (log < 0)
        log = getenv("AESXCL_KEYLOG") != NULL;
    if (log)
        fprintf(stderr, "key %04X ks %d top %d form %s active %s\n", (unsigned)(uint16_t)key, ks, top,
                form ? form->name : "-", form && form->f->active ? form->f->active->name : "-");
    if (!form || (g_nmodal && form != modal_top()))
        return;
    struct ax_form *f = form->f;
    AxControl *a = f->active;
    uint16_t k = ax_key_norm((uint16_t)key, ks);    /* (GemX's End, Alt and a letter: a PC's) */
    if ((ks & AX_SSCTRL) && ax_mdi_key(form, k, ks))
        return;
    if (ax_mdi_state(form) == AX_WSMINIMIZED) {     /* (a title alone: the menu's keys, Return opens it) */
        if (!ax_menu_key(ax_mdi_menu_form(form), k, ks) && (k & 0xFF) == 0x0D)
            ax_mdi_set_state(form, AX_WSNORMAL);
        return;
    }
    if (form->ev[EV_SHORTCUT].fn &&         /* OnShortCut: before all others */
        ((AxShortCutEvent)form->ev[EV_SHORTCUT].fn)(form, k, (unsigned)ks, form->ev[EV_SHORTCUT].data))
        return;
    if ((f->key_preview || !a) && !key_down(form, &k, ks))    /* (A13: a form with no control focused: its own) */
        return;
    if (a && !key_down(a, &k, ks))
        return;
    if (a && a->hot && k && ax_hotkey_key(a, k, ks))
        return;                             /* (a hot key field: a menu's shortcut too) */
    int scan = k >> 8, ascii = k & 0xFF;
    uint32_t ch = g_sent_ch ? g_sent_ch : (uint32_t)ot_key_char((short)k);
    /* a menu item's, an action's shortcut; GEM's Ctrl+Left and Ctrl+Right (73h, 74h, no character) as the arrows
     * with Ctrl, as a shortcut has them ("Ctrl+Right") */
    uint16_t sk = (uint16_t)(!ascii && scan == 0x73 ? 0x4B00 : !ascii && scan == 0x74 ? 0x4D00 : k);
    if (ax_menu_key(ax_mdi_menu_form(form), sk, ks) || ax_actions_key(form, sk, ks))
        return;
    if (scan == 0x44 && !(ks & (AX_SSCTRL | AX_SSALT | AX_SSSHIFT)) && ax_menu_letter(ax_mdi_menu_form(form), top, 0))
        return;                             /* (F10: Windows's menu bar) */
    if (ks & AX_SSALT) {                    /* Alt and a caption's letter */
        unsigned letter = ascii && ascii < 0x80 ? (unsigned)tolower(ascii) : 0;
        AxControl *c = letter ? find_accel(form, letter) : NULL;
        if (c && c->kind == AX_LABEL)
            c = c->focus_control;
        else if (c && (c->kind == AX_GROUPBOX || c->kind == AX_PANEL))
            c = first_focus(c);
        if (c && ax_can_focus(c)) {
            ax_focus_to(form, c, 1);
            if (c->kind == AX_BUTTON || c->kind == AX_CHECKBOX || c->kind == AX_RADIOBUTTON || c->kind == AX_BITBTN)
                ax_do_click(c);
            return;
        }
        if (c && (c->kind == AX_SPEEDBUTTON || c->kind == AX_TOOLBUTTON) && ax_effectively_enabled(c)) {
            ax_do_click(c);                 /* (they take no focus: clicked alone) */
            return;
        }
        if (letter && !c && ax_menu_letter(ax_mdi_menu_form(form), top, letter))
            return;
        if (!(a && a->cls && a->cls->key))
            return;                         /* (a self-drawn component may want Alt: a combo box's Alt+Down) */
    }
    if (ch >= ' ' || ch == 8 || ch == 13 || ch == 27) {    /* OnKeyPress: the form's first with KeyPreview */
        uint32_t was = ch;
        if (((f->key_preview || !a) && !key_press(form, &ch)) || (a && !key_press(a, &ch)))
            return;
        if (ch != was && ch < 0x80) {       /* (A13) the handler's character (VB6's KeyAscii changed): what an edit types */
            k = (uint16_t)((k & 0xFF00) | ch);
            ascii = (int)ch;
        }
    }
    if (a && a->kind == AX_EDIT && ax_more(a, AM_NUMBERSONLY) && ch >= ' ' && ch != 0x7F && !(ks & (AX_SSCTRL | AX_SSALT)) &&
        !(ch >= '0' && ch <= '9'))
        return;                             /* (A13: NumbersOnly) */
    if (a && a->edges && ch >= ' ' && ch != 0x7F && !(ks & (AX_SSCTRL | AX_SSALT)) && !ax_edges_char(a, ch))
        return;                             /* (a spin edit: digits and a sign) */
    if (scan == 0x0F && (ks & AX_SSCTRL)) { /* Ctrl+Tab: the page control's next page (Shift: the previous) */
        ax_pages_key(form, a, (ks & AX_SSSHIFT) != 0);
        return;
    }
    if (a && a->cls && a->cls->key && a->cls->key(a, k, ks, ch)) {
        if (alive(a))
            ax_nat_push(a);
        return;                             /* a self-drawn component's own keys */
    }
    if (ks & AX_SSALT)
        return;
    if (a && a->kind == AX_EDIT && ax_updown_key(a, k))
        return;                             /* an up-down's associate: Up and Down move its number */
    if (a && a->kind == AX_EDIT && f->tree && scan != 0x0F && ax_undo_key(a, k, ks))
        return;
    if (scan == 0x0F) {                     /* Tab */
        tab(form, (ks & AX_SSSHIFT) != 0);
        return;
    }
    if (a && a->kind == AX_EDIT && g_sent_ch >= 0x80) {     /* (the AES's edit asks the AES what a key's character is) */
        char s[5];
        int n = 0;
        if (ch >= 0x10000)
            s[n++] = (char)(0xF0 | ch >> 18), s[n++] = (char)(0x80 | (ch >> 12 & 0x3F));
        else if (ch >= 0x800)
            s[n++] = (char)(0xE0 | ch >> 12);
        if (ch >= 0x800)
            s[n++] = (char)(0x80 | (ch >> 6 & 0x3F));
        else
            s[n++] = (char)(0xC0 | ch >> 6);
        s[n++] = (char)(0x80 | (ch & 0x3F));
        s[n] = 0;
        ax_type_text(a, s);
        return;
    }
    if (a && a->kind == AX_EDIT && ax_nat_nav(a, k, ks))
        return;
    if (a && a->kind == AX_EDIT && f->tree) {
        EVNT ev;
        memset(&ev, 0, sizeof(ev));
        ev.mwhich = MU_KEYBD, ev.key = (short)k, ev.kstate = ks;
        long err = 0;
        if (edit_evnt(f->tree, a->obj, f->whandle, &ev, &err)) {
            long n = edit_x_changes(f->tree, a->obj);
            if (n != a->changes) {
                a->changes = n;
                ax_case_fix(a);
                ax_undo_after(a);
                ax_nat_push(a);
                ax_fire(a, EV_CHANGE);
            } else
                ax_nat_push(a);
            return;
        }
    }
    if (scan == 0x1C || scan == 0x72) {     /* Return: the focused button, else the default one */
        AxControl *b = a && (a->kind == AX_BUTTON || a->kind == AX_BITBTN) ? a : find_flag(form, 0);
        if (b)
            ax_do_click(b);
        return;
    }
    if (scan == 0x01) {                     /* Escape: the cancel button */
        AxControl *b = find_flag(form, 1);
        if (b)
            ax_do_click(b);
        return;
    }
    if (!a)
        return;
    if (ascii == ' ' && (a->kind == AX_BUTTON || a->kind == AX_CHECKBOX || a->kind == AX_RADIOBUTTON)) {
        ax_do_click(a);
        return;
    }
    int back = scan == 0x48 || scan == 0x4B, fwd = scan == 0x50 || scan == 0x4D;
    if (back || fwd) {                      /* the arrows: a group's radios, else the next control */
        if (a->kind == AX_RADIOBUTTON) {
            AxControl *r = radio_step(a, back);
            if (r) {
                ax_focus_to(form, r, 1);
                ax_do_click(r);
            }
        } else if (a->kind == AX_BUTTON || a->kind == AX_CHECKBOX) {
            tab(form, back);
        }
    }
}

/* (A13) a key, then its OnKeyUp (GEM has no release: once the key is done with), the form's first as it had the
 * key's OnKeyDown, then the control's that had the focus as the key came */
static void keyboard(short key, short ks)
{
    short top, d1, d2, d3;
    wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
    AxControl *form = form_of_handle(top);
    if (!form || (g_nmodal && form != modal_top())) {
        key_do(key, ks);
        return;
    }
    AxControl *a = form->f->active;
    int preview = form->f->key_preview || !a;
    uint16_t k = ax_key_norm((uint16_t)key, ks);
    key_do(key, ks);
    if (!alive(form))
        return;
    if (preview && form->ev[EV_KEYUP].fn) {
        ((AxKeyEvent)form->ev[EV_KEYUP].fn)(form, &k, (unsigned)ks, form->ev[EV_KEYUP].data);
        if (!k)
            return;
    }
    if (a && a != form && alive(a) && a->ev[EV_KEYUP].fn)
        ((AxKeyEvent)a->ev[EV_KEYUP].fn)(a, &k, (unsigned)ks, a->ev[EV_KEYUP].data);
}

static void sent_key(void)
{
    if (!g_nsent)
        return;
    int i = g_sent_at;
    g_sent_at = (g_sent_at + 1) % 256, g_nsent--;
    uint32_t was = g_sent_ch;
    g_sent_ch = g_sent[i].ch;
    keyboard((short)g_sent[i].key, g_sent[i].ks);
    g_sent_ch = was;
}

/* ---- the windows' messages ---------------------------------------------------------------------------------- */

/* the wheel: the self-drawn component under the mouse, or the nearest of its parents with a wheel */
static void wheel(AxControl *form, short mx, short my, int lines, int ks)
{
    if (g_nmodal && form != modal_top())
        return;
    AxControl *under = control_at(form, mx, my);
    for (AxControl *c = under; c; c = c->parent)
        if (c->ev[EV_MOUSEWHEEL].fn && ax_effectively_enabled(c)) {
            short x, y;
            int handled = 1;
            ax_abs_xy(c, &x, &y);
            ((AxMouseWheelEvent)c->ev[EV_MOUSEWHEEL].fn)(c, (unsigned)(ks & (0xFF | AX_SSHWHEEL)), lines, mx - x,
                                                          my - y, &handled,
                                                          c->ev[EV_MOUSEWHEEL].data);
            if (handled || !alive(c) || !alive(under))
                return;                     /* (else its parents' are asked, as the VCL does) */
        }
    for (AxControl *c = under; c; c = c->parent)
        if (c->cls && c->cls->wheel && ax_effectively_enabled(c)) {
            c->cls->wheel(c, lines, ks & 0xFF);
            return;
        }
}

/* 1: the message was AESXCL's */
static int message(short *m)
{
    if (m[0] == MN_SELECTED) {              /* the menu bar's item: AESXCL's when its main menu is the bar */
        if (!ax_menu_bar_form())
            return 0;
        if (!g_nmodal)
            ax_menu_selected(m[3], m[4]);
        return 1;
    }
    if (m[0] == AX_WM_NATIVE) {             /* a native component's news (TCodeEdit: changed, the caret moved) */
        if (ax_native_msg)
            ax_native_msg(m);
        ax_nat_msg();
        ax_tray_deliver();
        ax_find_deliver();
        return 1;
    }
#ifdef AP_LANG
    if (m[0] == AP_LANG) {                  /* GemX (A7a): the language chosen again, msg[4-7] its locale ("el_GR");
                                             * the AES has set LANG.  The program's words follow (its forms, then
                                             * each form's OnLanguageChange) */
        char loc[9];
        memcpy(loc, &m[4], 8);
        loc[8] = 0;
        ax_set_language(loc[0] ? loc : ax_system_language());
        return 0;                           /* (the program's own loop may want it too) */
    }
#endif
#ifdef AP_THEME
    if (m[0] == AP_THEME) {                 /* GemX (A7a): the theme chosen again -- the AES has read it; every
                                             * form drawn again in it */
        ax_trace("theme %s", look()->name);
        ax_colors_reload();                 /* (B14a: the schemes' files may be new too) */
        if (ax_theme_hook)
            ax_theme_hook();
        for (int i = 0; i < ax_nforms; i++)
            if (ax_forms[i]->f->whandle)
                ax_form_paint(ax_forms[i], NULL);
        return 0;
    }
#endif
    AxControl *form = form_of_handle(m[3]);
    if (!form)
        return 0;
    if (m[0] == WM_WHEEL) {
        if (form->f->mdi && form_at(m[4], m[5]))
            form = form_at(m[4], m[5]);     /* (a child's there) */
        wheel(form, m[4], m[5], m[7], m[6]);
        return 1;
    }
    struct ax_form *f = form->f;
    AxControl *mt = modal_top();
    switch (m[0]) {
    case WM_REDRAW: {
        GRECT r = { m[4], m[5], m[6], m[7] };
        ax_form_paint(form, &r);
        ax_form_onpaint(form);              /* (A13: after it is drawn) */
        for (int i = 0; ax_alive(form) && i < ax_mdi_count(form); i++)
            ax_form_onpaint(ax_mdi_child(form, i));
        break;
    }
    case WM_TOPPED:
        wind_set(mt && mt != form ? mt->f->whandle : f->whandle, WF_TOP, 0, 0, 0, 0);
        break;
    case WM_CLOSED:
        if (!mt || mt == form)
            ax_close(form);
        break;
    case WM_ARROWED:
    case WM_VSLID:
    case WM_HSLID:
        if (!mt || mt == form)
            wbar_message(form, m);
        break;
    case WM_MOVED:
        wind_set(f->whandle, WF_CURRXYWH, m[4], m[5], m[6], m[7]);
        form->left = m[4], form->top = m[5];
        ax_form_place_root(form);
        break;
    case WM_FULLED: {
        short cx, cy, cw, ch, fx, fy, fw, fh, px, py, pw, ph;
        wind_get(f->whandle, WF_CURRXYWH, &cx, &cy, &cw, &ch);
        wind_get(f->whandle, WF_FULLXYWH, &fx, &fy, &fw, &fh);
        wind_get(f->whandle, WF_PREVXYWH, &px, &py, &pw, &ph);
        short full = cx == fx && cy == fy && cw == fw && ch == fh;
        m[4] = full ? px : fx, m[5] = full ? py : fy, m[6] = full ? pw : fw, m[7] = full ? ph : fh;
    }
        /* fall through: sized to that */
    case WM_SIZED:
        if (f->sized) {
            f->sized = 0;
            if (m[0] == WM_SIZED && m[6] == f->sized_w && m[7] == f->sized_h && form->width == m[6] && form->height == m[7])
                break;
        }
        if (form->more || form->ev[EV_CONSTRAIN].fn) {
            int w = m[6], h = m[7];
            ax_constrain(form, &w, &h);
            m[6] = (short)w, m[7] = (short)h;
        }
        wind_set(f->whandle, WF_CURRXYWH, m[4], m[5], m[6], m[7]);
        form->left = m[4], form->top = m[5], form->width = m[6], form->height = m[7];
        ax_realign(form);
        if (f->dirty)
            ax_tree_build(form), ax_hints_again(form);
        else
            ax_tree_sync(form);
        ax_form_place_root(form);
        ax_form_paint(form, NULL);
        if (!ax_tell_sizes(form))           /* (the VCL's order: its controls, then itself) */
            break;
        ax_fire(form, EV_RESIZE);
        ax_trace_form(form);
        break;
    }
    return 1;
}

int ax_form_message(short *m)
{
    return message(m);
}

/* ---- timers ---------------------------------------------------------------------------------------------- */

#include <time.h>

long long ax_now_ms(void)
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/* P's first timer whose time has come, NULL: none */
static AxControl *timer_due(AxControl *p, long long now)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i], *t;
        if (c->kind == AX_TIMER) {
            if (c->enabled && c->interval > 0 && c->ev[EV_TIMER].fn && c->due && now >= c->due)
                return c;
        } else if (c->nkids && !AX_NONVISUAL(c->kind) && (t = timer_due(c, now)) != NULL) {
            return t;
        }
    }
    return NULL;
}

/* every timer's next tick; *soonest the time to the first (ms), -1 none */
static void timers(AxControl *p, long long now, long long *soonest)
{
    for (int i = 0; i < p->nkids; i++) {
        AxControl *c = p->kids[i];
        if (c->kind == AX_TIMER) {
            if (!c->enabled || c->interval <= 0 || !c->ev[EV_TIMER].fn) {
                c->due = 0;
                continue;
            }
            if (!c->due)
                c->due = now + c->interval;
            long long left = c->due - now;
            if (*soonest < 0 || left < *soonest)
                *soonest = left < 0 ? 0 : left;
        } else if (c->nkids && !AX_NONVISUAL(c->kind)) {
            timers(c, now, soonest);
        }
    }
}

long (*ax_tick_hook)(int fire);

static int g_busy = 1;                      /* something came since the last OnIdle */

static long long run_timers(int fire)
{
    long long soonest = -1, now = ax_now_ms();
    /* those due first, each looked for anew: an OnTimer may free its timer, its form or any other */
    for (int i = 0; fire && i < ax_nforms; i++) {
        AxControl *c = timer_due(ax_forms[i], now);
        if (!c)
            continue;
        c->due = now + c->interval;
        g_busy = 1;
        ax_fire(c, EV_TIMER);
        if (alive(c) && c->due)             /* due again from its handler's end: a slow one does not spin */
            c->due = ax_now_ms() + c->interval;
        i = -1;
    }
    for (int i = 0; i < ax_nforms; i++)
        timers(ax_forms[i], now, &soonest);
    if (ax_tick_hook) {                     /* (a component's own time: TCodeEdit's on GemX) */
        long t = ax_tick_hook(fire);
        if (t >= 0 && (soonest < 0 || t < soonest))
            soonest = t;
    }
    long e = ax_item_edit_tick(fire);       /* (an item to be edited when no double click comes) */
    if (e >= 0 && (soonest < 0 || e < soonest))
        soonest = e;
    return soonest;
}

void ax_set_interval(AxControl *c, int ms)
{
    if (c && c->kind == AX_TIMER) {
        c->interval = ms;
        c->due = 0;
    }
}

int ax_interval(const AxControl *c)
{
    return c ? c->interval : 0;
}

/* ---- the AES's model: the program's own evnt_multi loop ----------------------------------------------------- */

long ax_evnt_timeout(void)
{
    long long t = run_timers(0);
    if (g_nsent)
        return 0;
    return t < 0 ? 250 : t > 250 ? 250 : (long)t;
}

void ax_evnt_m1(short *x, short *y, short *w, short *h)
{
    short gb, gk;
    graf_mkstate(x, y, &gb, &gk);
    *w = *h = 1;
    if (over_at(form_at(*x, *y), *x, *y))
        return;
    if (g_hot && g_hot->form->f->tree && g_hot->obj >= 0) {   /* until the mouse leaves the hot control */
        ax_form_place_root(g_hot->form);
        objc_offset(g_hot->form->f->tree, g_hot->obj, x, y);
        *w = (short)g_hot->width, *h = (short)g_hot->height;
    }
}

/* (A13) the form whose window is on top, its OnActivate; the one that was, its OnDeactivate -- VB6's: only as
 * another of the program's forms comes to the top (not as it closes, not for another program's window) */
static AxControl *g_top_form;
static AxControl *g_top_frame;              /* (A13 V7) the MDI form that form is a child of, or is itself */

static void activation(void)
{
    short top, d1, d2, d3;
    wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
    AxControl *form = form_of_handle(top), *was = g_top_form, *frame = NULL, *left = g_top_frame;
    if (form && !form->visible)
        form = NULL;
    if (form && ax_mdi_active(form))        /* (a control of an MDI form's own has the keys: its child is still active) */
        form = ax_mdi_active(form);
    if (form)
        frame = form->f->mdi ? form : ax_mdi_frame(form);
    if (was && !(alive(was) && was->visible))
        g_top_form = was = NULL;            /* (closed, hidden: no OnDeactivate; shown again, OnActivate again) */
    if (left && !(alive(left) && left->visible))
        g_top_frame = left = NULL;
    if (!form || form == was)
        return;
    g_top_form = form, g_top_frame = frame;
    if (was && was != frame)
        ax_fire(was, EV_DEACTIVATE);
    if (left && left != frame && left != was && alive(left))
        ax_fire(left, EV_DEACTIVATE);
    if (frame && frame != left && frame != form)
        ax_fire(frame, EV_ACTIVATE);
    if (form != left && alive(form))        /* (the last child gone: the MDI form was active all the time) */
        ax_fire(form, EV_ACTIVATE);
}

static void (*g_watch)(void *data);
static void *g_watch_data;

void ax_on_round(void (*fn)(void *data), void *data)
{
    g_watch = fn, g_watch_data = data;
}

int ax_evnt(void *evnt)
{
    EVNT *e = evnt;
    short top, d1, d2, d3;
    if ((e->mwhich & MU_MESAG) && message(e->msg))
        e->mwhich &= (short)~MU_MESAG;
    if (e->mwhich & MU_KEYBD) {             /* keys before the click: one answer can hold both, the keys older */
        wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
        if (form_of_handle(top)) {
            keyboard(e->key, e->kstate);
            e->mwhich &= (short)~MU_KEYBD;
        }
    }
    if (e->mwhich & MU_BUTTON) {
        if (form_at(e->mx, e->my)) {
            click(e->mx, e->my, e->mbutton, e->mclicks, e->kstate);
            e->mwhich &= (short)~MU_BUTTON;
        }
    }
    sent_key();
    hot_at(e->mx, e->my);
    activation();
    run_timers(1);
    tip_tick();
    ax_actions_idle();                      /* the actions' OnUpdate */
    if (g_watch)
        g_watch(g_watch_data);
    ax_mdi_idle();
    while (g_nfree)
        ax_free(g_free[--g_nfree]);
    return !g_terminate;
}

void *ax_tree(const AxControl *form) { return form && form->f ? form->f->tree : NULL; }
short ax_object(const AxControl *c) { return c ? c->obj : -1; }
short ax_window(const AxControl *form) { return form && form->f ? form->f->whandle : 0; }

AxControl *ax_control_of(const AxControl *form, short obj)
{
    if (!form || !form->f || obj < 0 || obj >= form->f->nobj)
        return NULL;
    return form->f->objctl[obj];
}

AxControl *ax_form_of_window(short handle)
{
    return form_of_handle(handle);
}

/* ---- the application ------------------------------------------------------------------------------------- */

int ax_init(int argc, char **argv)
{
    if (g_ready)
        return 0;
    ax_trace_program(argc > 0 && argv ? argv[0] : NULL);
    if (appl_init() < 0)
        return -1;
#ifdef AESXCL_TOS
    if (!*ax_trace_program_name()) {        /* (no argv[0]: XaAES's shel_write gives none) the AES's own command */
        char cmd[256] = "", tail[128];
        if (shel_read(cmd, tail))
            ax_trace_program(cmd);
    }
#endif
    short d1, d2;
    /* the AES's 3D objects (a panel's bevel) on the theme's face, not GEM's light grey */
    objc_sysvar(SV_SET, ACTBUTCOL, LOOK_PEN(TC_PAPER), 0, &d1, &d2);
    objc_sysvar(SV_SET, INDBUTCOL, LOOK_PEN(TC_PAPER), 0, &d1, &d2);
    graf_mouse(ARROW, NULL);
    ax_font_init();                         /* (A6b: the controls' Font and Color, asked for by the AES) */
    g_ready = 1;
    return 0;
}

AxControl *ax_main_form(void)
{
    return ax_nforms ? ax_forms[0] : NULL;
}

AxControl *ax_active_form(void)
{
    short top = 0, d1, d2, d3;
    wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
    AxControl *form = form_of_handle(top), *kid = ax_mdi_active(form);
    return kid ? kid : form;                /* (VB6's: an MDI form's is its active child) */
}

/* one round of events, waiting ms the most: what came (MU_*); *on 0: the program ends */
static short round_of(long ms, int *on)
{
    EVNT e;
    memset(&e, 0, sizeof(e));
    short m1x, m1y, m1w, m1h;
    ax_evnt_m1(&m1x, &m1y, &m1w, &m1h);
    /* the buttons with bit 8 of the clicks (TOS 4's, MagiC's): (buttons & 3) NOT 0, the left or the right pressed;
     * two clicks the most */
    e.mwhich = evnt_multi(MU_MESAG | MU_KEYBD | MU_BUTTON | MU_M1 | MU_TIMER, 0x102, 3, 0, 1, m1x, m1y, m1w, m1h,
                          0, 0, 0, 0, 0, e.msg, (unsigned long)ms, &e.mx, &e.my, &e.mbutton, &e.kstate,
                          &e.key, &e.mclicks);
    short came = e.mwhich;
    *on = ax_evnt(&e);
    return came;
}

static AxIdleEvent g_idle;
static void *g_idle_data;

void ax_on_idle(AxIdleEvent fn, void *data)
{
    g_idle = fn, g_idle_data = data;
    g_busy = 1;
}

int ax_process_messages(void)
{
    int on;
    short came = round_of(g_idle && g_busy ? 0 : ax_evnt_timeout(), &on);
    if ((came & ~MU_TIMER) || g_nsent)
        g_busy = 1;
    else if (g_idle && on && g_busy) {      /* all that waited is handled: OnIdle, once -- or again and again (Done := False) */
        int done = 1;
        g_busy = 0;
        g_idle(&done, g_idle_data);
        if (!done)
            g_busy = 1;
    }
    return on;
}

/* (A13) all that waits now, a timer's turn with it: a mouse kept moving does not hold the program (100 rounds) */
int ax_process_waiting(void)
{
    int on = 1;
    for (int i = 0; i < 100 && on; i++)
        if (!(round_of(0, &on) & ~MU_TIMER) && !g_nsent)
            break;
    return on;
}

static void place(AxControl *form)
{
    struct ax_form *f = form->f;
    if (f->placed)
        return;
    f->placed = 1;
    short dx, dy, dw, dh;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    AxControl *main = ax_main_form();
    switch (f->position) {
    case AX_POSCREENCENTER:
    case AX_PODESKTOPCENTER:
        form->left = dx + (dw - form->width) / 2;
        form->top = dy + (dh - form->height) / 2;
        break;
    case AX_POMAINFORMCENTER:
    case AX_POOWNERFORMCENTER:
        if (main && main != form && main->f->whandle) {
            form->left = main->left + (main->width - form->width) / 2;
            form->top = main->top + (main->height - form->height) / 2;
        } else {
            form->left = dx + (dw - form->width) / 2;
            form->top = dy + (dh - form->height) / 2;
        }
        break;
    case AX_PODEFAULT:
    case AX_PODEFAULTPOSONLY: {             /* the system's: cascaded */
        static int n;
        form->left = dx + 40 + 30 * (n % 8);
        form->top = dy + 40 + 30 * (n % 8);
        n++;
        break;
    }
    default:
        break;
    }
    /* on the desktop: a form larger than it as large as it (its frame's closer and sizer reachable: GemX's screen
     * can be smaller than the form's designer's) */
    if (form->width > dw)
        form->width = dw;
    if (form->height > dh)
        form->height = dh;
    if (form->left + form->width > dx + dw)
        form->left = dx + dw - form->width;
    if (form->left < dx)
        form->left = dx;
    if (form->top + form->height > dy + dh)
        form->top = dy + dh - form->height;
    if (form->top < dy)
        form->top = dy;
}

/* ---- WindowState (A13 V3) ------------------------------------------------------------------------------------ */

/* the window's own, where its system minimizes and maximizes windows (Windows's, X11's; spike/aes_win.c, linux/aes_x11.c):
 * its state now (AX_WS*, -1 not known), and to another (0: not done, the AES's way then) */
#if defined(_WIN32) || defined(AESXCL_X11)
int aesw_window_state(int h);
int aesw_set_window_state(int h, int state);
#else
static int aesw_window_state(int h) { (void)h; return -1; }
static int aesw_set_window_state(int h, int state) { (void)h, (void)state; return 0; }
#endif

static int is_full(AxControl *form)
{
    short h = form->f->whandle, c[4], f[4];
    wind_get(h, WF_CURRXYWH, &c[0], &c[1], &c[2], &c[3]);
    wind_get(h, WF_FULLXYWH, &f[0], &f[1], &f[2], &f[3]);
    return !memcmp(c, f, sizeof(c));
}

int ax_window_state(const AxControl *form)
{
    if (!form || !form->f)
        return AX_WSNORMAL;
    if (!form->f->whandle)
        return form->f->state;
    int s = ax_mdi_state(form);
    if (s >= 0)
        return s;
    s = aesw_window_state(form->f->whandle);
    if (s == AX_WSMINIMIZED || s == AX_WSMAXIMIZED)
        return s;
    return is_full((AxControl *)form) ? AX_WSMAXIMIZED : AX_WSNORMAL;
}

void ax_set_window_state(AxControl *form, int state)
{
    if (!form || !form->f || state < AX_WSNORMAL || state > AX_WSMAXIMIZED)
        return;
    short h = form->f->whandle;
    if (!h) {
        form->f->state = state;             /* (as it opens: ax_show) */
        return;
    }
    if (ax_window_state(form) == state || ax_mdi_set_state(form, state))
        return;
    if (aesw_set_window_state(h, state)) {
        short x, y, w, hh;                  /* where the system has it at once (Windows): so has the form, its
                                             * OnResize told now and not again by the message that comes of it */
        wind_get(h, WF_CURRXYWH, &x, &y, &w, &hh);
        if (state != AX_WSMINIMIZED && (w != form->width || hh != form->height)) {
            short m[8] = { WM_SIZED, 0, 0, h, x, y, w, hh };
            message(m);
            if (form->f)
                form->f->sized = 1, form->f->sized_w = w, form->f->sized_h = hh;
        }
        return;
    }
    if (state == AX_WSMINIMIZED)
        return;                             /* (an AES without icons: it stays as it is) */
    if (is_full(form) != (state == AX_WSMAXIMIZED)) {
        short m[8] = { WM_FULLED, 0, 0, h, 0, 0, 0, 0 };
        message(m);
    }
}

void ax_show(AxControl *c)
{
    if (c->kind != AX_FORM) {
        c->visible = 1;
        ax_changed(c);
        return;
    }
    struct ax_form *f = c->f;
    if (f->whandle) {
        wind_set(f->whandle, WF_TOP, 0, 0, 0, 0);
        return;
    }
    c->visible = 1;
    short h = 0;
    if (f->style == AX_FSMDICHILD) {        /* (A13 V7) in its MDI form */
        h = ax_mdi_create(c);
        if (h < 0)
            return;                         /* (it opens with it) */
        if (!h)
            ax_set_form_style(c, AX_FSNORMAL);  /* (none: a window of its own) */
        else
            ax_mdi_place(c, h);
    }
    ax_mdi_prepare(c);
    int kid = h > 0;
    if (!kid && f->menu && ax_menu_bar_form() != c) {   /* its menu bar first, so the window is sized with it (the bar the
                                                 * system's, of every window: wind_calc counts it once it is there) */
        int cx, cy, cw, ch;
        ax_client_area(c, &cx, &cy, &cw, &ch);
        ax_menu_bar_show(c);
        ax_set_client_size(c, cw, ch);
    }
    if (ax_form_open_hook)                  /* (a component's: the window's own sliders asked for now) */
        ax_form_open_hook(c);
    ax_scroll_open(c);
    ax_foot_fit(c);
    place(c);
    short kind = ax_form_wkind(c), dx, dy, dw, dh;
    wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
    if (!kid)
        h = wind_create(kind, dx, dy, dw, dh);
    if (h <= 0)
        return;
    wind_set_str(h, WF_NAME, c->caption);
    ax_realign(c);
    f->foot = 0;
    ax_foot_sync(c, h);
    ax_tree_build(c);
    if (!wind_open(h, (short)c->left, (short)c->top, (short)c->width, (short)c->height)) {
        wind_delete(h);
        return;
    }
    f->whandle = h;
    for (int k = 0; k < 2; k++)             /* its own sliders where its bars are */
        if (f->wbar[k]) {
            f->wsl[k][0] = f->wsl[k][1] = -1;
            ax_wbar_sync(f->wbar[k]);
        }
    ax_form_place_root(c);
    ax_tree_sync(c);
    if (!f->active)
        ax_focus_to(c, first_focus(c), 1);
    else
        ax_look_focus(f->active);
    ax_form_paint(c, NULL);
    if (f->menu && !kid)                    /* its main menu the menu bar (the system's own) */
        ax_menu_bar_show(c);
    if (f->state != AX_WSNORMAL) {          /* (A13 V3: the WindowState it was given before) */
        int state = f->state;
        f->state = AX_WSNORMAL;
        ax_set_window_state(c, state);
    }
    ax_mdi_shown(c);
    ax_trace_form(c);
    if (!ax_tell_sizes(c))
        return;
    ax_fire(c, EV_SHOW);
    activation();                           /* (A13: VB6's Load, Activate, then Paint) */
    ax_form_onpaint(c);
    if (f->mdi)
        ax_mdi_opened(c);
}

void ax_hide(AxControl *c)
{
    if (c->kind != AX_FORM) {
        ax_set_visible(c, 0);
        return;
    }
    struct ax_form *f = c->f;
    c->visible = 0;
    if (!f->whandle)
        return;
    ax_fire(c, EV_HIDE);
    ax_hint_forget(c);
    if ((g_hot && g_hot->form == c) || (g_under && g_under->form == c))
        ax_look_hot(NULL);
    if (g_focus && g_focus->form == c)
        ax_look_focus(NULL);
    native_sync(c, 0);
    ax_mdi_hidden(c);
    wind_close(f->whandle);
    wind_delete(f->whandle);
    f->whandle = 0;
    ax_trace("form %s closed", ax_trace_name(c));
    if (ax_menu_bar_form() == c) {          /* the bar back to the main form's menu, or none */
        AxControl *mf = ax_main_form();
        if (mf && mf != c && mf->f->whandle && mf->f->menu)
            ax_menu_bar_show(mf);
        else
            menu_bar(NULL, MENU_HIDE), ax_menu_bar_show(NULL);
    }
    /* the focus's look to the form now on top */
    short top, d1, d2, d3;
    wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
    AxControl *t = form_of_handle(top);
    if (t)
        ax_look_focus(t->f->active);
}

void ax_form_free(AxControl *form)
{
    if (form->f->whandle)
        ax_hide(form);
}

void ax_close(AxControl *form)
{
    if (!form || form->kind != AX_FORM)
        return;
    struct ax_form *f = form->f;
    if (f->modal) {                         /* a modal form: closed is mrCancel; ax_show_modal asks and ends */
        if (!form->modal_result)
            form->modal_result = AX_MRCANCEL;
        return;
    }
    int can = 1;
    if (form->ev[EV_CLOSEQUERY].fn)
        ((AxCloseQueryEvent)form->ev[EV_CLOSEQUERY].fn)(form, &can, form->ev[EV_CLOSEQUERY].data);
    if (!can)
        return;
    for (int i = ax_mdi_count(form) - 1; i >= 0; i--) {     /* (A13 V7) an MDI form: every child may go */
        AxControl *k = ax_mdi_child(form, i);
        if (k && k->ev[EV_CLOSEQUERY].fn)
            ((AxCloseQueryEvent)k->ev[EV_CLOSEQUERY].fn)(k, &can, k->ev[EV_CLOSEQUERY].data);
        if (!can)
            return;
    }
    int action = form == ax_main_form() ? AX_CAFREE : ax_mdi_frame(form) ? AX_CAMINIMIZE : AX_CAHIDE;
    if (form->ev[EV_CLOSE].fn)
        ((AxCloseEvent)form->ev[EV_CLOSE].fn)(form, &action, form->ev[EV_CLOSE].data);
    if (action == AX_CANONE)
        return;
    if (action == AX_CAMINIMIZE && ax_mdi_set_state(form, AX_WSMINIMIZED))
        return;
    if (form == ax_main_form()) {           /* the main form closed: the application ends */
        ax_hide(form);
        g_terminate = 1;
        return;
    }
    ax_hide(form);
    if (action == AX_CAFREE && g_nfree < 16)
        g_free[g_nfree++] = form;
}

int ax_show_modal(AxControl *form)
{
    if (!form || form->kind != AX_FORM || g_nmodal >= 16)
        return AX_MRNONE;
    struct ax_form *f = form->f;
    form->modal_result = AX_MRNONE;
    f->exit_obj = -1;
    set_modal(form, 1);
    g_modal[g_nmodal++] = form;
    if (!f->placed && (f->position == AX_PODEFAULT || f->position == AX_PODEFAULTPOSONLY))
        f->position = AX_POMAINFORMCENTER;
    ax_show(form);
    while (!g_terminate && f->whandle) {
        ax_process_messages();
        if (!form->modal_result)
            continue;
        int can = 1;
        if (form->ev[EV_CLOSEQUERY].fn)
            ((AxCloseQueryEvent)form->ev[EV_CLOSEQUERY].fn)(form, &can, form->ev[EV_CLOSEQUERY].data);
        if (!can) {
            form->modal_result = AX_MRNONE;
            continue;
        }
        int action = AX_CAHIDE;
        if (form->ev[EV_CLOSE].fn)
            ((AxCloseEvent)form->ev[EV_CLOSE].fn)(form, &action, form->ev[EV_CLOSE].data);
        if (action == AX_CANONE) {
            form->modal_result = AX_MRNONE;
            continue;
        }
        break;
    }
    g_nmodal--;
    ax_hide(form);
    set_modal(form, 0);                     /* (its window gone: its client size kept for a show that is not modal) */
    return form->modal_result;
}

/* a control over (last of its parent's) or under the others.  One with an Align stays: the aligned ones take their
 * places by turn; a page's, a tool bar's, a status bar's own are not in layers */
static void restack(AxControl *c, int front)
{
    AxControl *p = c->parent;
    if (!p || AX_NONVISUAL(c->kind) || c->align != AX_ALNONE || c->kind == AX_TABSHEET || p->kind == AX_TOOLBAR)
        return;
    int i = 0, last = p->nkids - 1;
    while (i < last && p->kids[i] != c)
        i++;
    if (i == (front ? last : 0))
        return;
    if (front)
        memmove(&p->kids[i], &p->kids[i + 1], (size_t)(last - i) * sizeof(*p->kids));
    else
        memmove(&p->kids[1], &p->kids[0], (size_t)i * sizeof(*p->kids));
    p->kids[front ? last : 0] = c;
    c->form->f->dirty = 1;
    ax_changed(c);
}

void ax_bring_to_front(AxControl *c)
{
    if (c && c->kind != AX_FORM)
        restack(c, 1);
    else if (c && c->f && c->f->whandle)
        wind_set(c->f->whandle, WF_TOP, 0, 0, 0, 0);
}

void ax_send_to_back(AxControl *c)
{
    if (c && c->kind != AX_FORM)
        restack(c, 0);
#ifdef WF_BOTTOM
    else if (c && c->f && c->f->whandle)
        wind_set(c->f->whandle, WF_BOTTOM, 0, 0, 0, 0);
#endif
}

void ax_run(void)
{
    AxControl *main = ax_main_form();
    if (!main)
        return;
    ax_show(main);
    while (!g_terminate)                    /* (as the VCL's Application.Run: until the main form is closed or
                                             * Terminate -- a main form hidden for a while keeps the program) */
        ax_process_messages();
}

void ax_terminate(void)
{
    g_terminate = 1;
}

void ax_done(void)
{
    if (getenv("AXSTATS"))
        fprintf(stderr, "AXSTATS: %ld whole forms painted, %ld parts\n", ax_nfull, ax_npart);
    ax_tray_done();
    while (ax_nforms)
        ax_free(ax_forms[ax_nforms - 1]);
    if (g_ready) {
        ax_trace("ended");
        appl_exit();
    }
    g_ready = 0;
}
