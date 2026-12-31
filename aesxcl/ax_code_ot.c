/* AESXCL: TCodeEdit drawn by AESXCL itself (A7c: GemX, where the AES has no windows of the system's to put
 * Scintilla's in) -- the control's side of it.  Scintilla's editor (ax_code_sci.cxx) paints with cairo into a
 * picture of the control's inside; the control's drawing puts that picture on the screen, and beside it two scroll
 * bars of AESXCL's own (struct ax_sb, as the list box's) -- or, where it fills its window's right edge or its bottom
 * edge, the window's own slider there (ax_form_scrollbar, asked for as the form's window opens: as a GEM program's
 * window scrolls its text; ax_code_set_window_bars 0: never).  The control's mouse, wheel and keys are Scintilla's but
 * for the program's keys (as ax_code_win.c leaves them to it: F-keys, Escape, Ctrl and a key Scintilla does not
 * edit with).  Its time (the caret's blink, its idle styling, the scroll while selecting past an edge) is the
 * loop's: ax_tick_hook, as the timers'.  Its news reach ax_code.c by that same hook, after the work that made them.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef _WIN32
#include <stdlib.h>
#include "ax_int.h"
#include "look.h"
#include "ax_code_int.h"
#include "ax_code_ot.h"
#include <Scintilla.h>

struct axc_native {
    AxControl *c;
    AxSci *sci;
    struct ax_sb vb, hb;
    int hon;                        /* the horizontal bar shown (not when the lines wrap) */
    int w, h;                       /* the control's inside */
    int tw, th;                     /* Scintilla's part of it */
    int drag;                       /* the mouse held on: 1 the vertical bar, 2 the horizontal, 3 the text */
    int shown;
    int focused;                    /* Scintilla told it has the focus */
    int claimed[2];                 /* the form's window's slider [AX_SBHORIZONTAL] [AX_SBVERTICAL] asked for by it */
    int use[2];                     /* and used now (it fills that edge): its own bar not there */
    int no_wbars;                   /* ax_code_set_window_bars 0 */
};

static struct axc_native **g_all;
static int g_n, g_cap;
static int g_news;                  /* news kept for the program (axc_post) */
static int g_drawing;               /* a control drawn again now (axc_ot_redraw): not again from within */

static long tick(int fire);

/* the form's window's slider k it uses now, NULL none (its own bar) */
static AxControl *wbar(const struct axc_native *n, int k)
{
    const AxControl *form = n->c->form;
    return n->use[k] && form && form->kind == AX_FORM && form->f ? form->f->wbar[k] : NULL;
}

/* the window's slider's numbers: Scintilla's scrolling (none to scroll: the slider all the track) */
static void wbar_set(AxControl *bar, int max, int page, int pos, int small)
{
    if (!bar)
        return;
    struct ax_sb *s = bar->ud;
    if (max < page || page < 1)
        max = 0, page = 1, pos = 0;
    ax_sb_set(s, 0, max, page, pos);
    s->small = small > 0 ? small : 1;
    s->large = page > s->small ? page - s->small : s->small;
    ax_wbar_sync(bar);
}

/* the bars and Scintilla's part, for the inside's size and what Scintilla says of its scrolling */
static void layout(struct axc_native *n)
{
    struct axsci_bars b;
    axsci_bars(n->sci, &b);
    short sw = ax_sb_size();
    AxControl *wv = wbar(n, AX_SBVERTICAL), *wh = wbar(n, AX_SBHORIZONTAL);
    n->hon = !wh && b.hshown && n->h > 2 * sw;
    int tw = n->w - (wv ? 0 : sw), th = n->h - (n->hon ? sw : 0);
    if (tw < 1)
        tw = 1;
    if (th < 1)
        th = 1;
    n->vb.vert = 1;
    n->vb.x = (short)tw, n->vb.y = 0, n->vb.w = sw, n->vb.h = (short)th;
    n->hb.vert = 0;
    n->hb.x = 0, n->hb.y = (short)th, n->hb.w = (short)tw, n->hb.h = sw;
    n->vb.disabled = n->hb.disabled = !ax_effectively_enabled(n->c);
    n->vb.hover = n->hb.hover = ax_is_hot(n->c);
    if (n->drag != 1) {
        ax_sb_set(&n->vb, 0, b.vmax, b.vpage, b.vpos);
        n->vb.small = 1, n->vb.large = b.vpage > 1 ? b.vpage - 1 : 1;
    }
    if (n->drag != 2) {
        ax_sb_set(&n->hb, 0, b.hmax, b.hpage, b.hpos);
        n->hb.small = b.hstep > 0 ? b.hstep : 1;
        n->hb.large = b.hpage > n->hb.small ? b.hpage - n->hb.small : n->hb.small;
    }
    wbar_set(wv, b.vmax, b.vpage, b.vpos, 1);
    if (wh)
        wbar_set(wh, b.hshown ? b.hmax : 0, b.hshown ? b.hpage : 1, b.hpos, b.hstep);
    if (tw != n->tw || th != n->th) {
        n->tw = tw, n->th = th;
        axsci_size(n->sci, tw, th);
    }
}

/* ---- the window's own sliders ---------------------------------------------------------------------- */

/* the window's edges the control fills (bit 1 << AX_SBVERTICAL: its right one, from the top to the bottom but for
 * the form's tool and status bars; 1 << AX_SBHORIZONTAL: its bottom one, across); 0 where it is not shown */
static int fills(const AxControl *c)
{
    const AxControl *form = c->form;
    if (!form || form->kind != AX_FORM || !ax_effectively_visible(c))
        return 0;
    int x = c->left, y = c->top;            /* (a child's place is its parent's, not its parent's client's) */
    for (const AxControl *p = c->parent; p && p != form; p = p->parent)
        x += p->left, y += p->top;
    int cx, cy, cw, ch;
    ax_client_area(form, &cx, &cy, &cw, &ch);
    int top = 0, bottom = ch, low = ch;
    const AxControl *foot = ax_form_foot(form, NULL, NULL, NULL);
    if (foot)                               /* the window's slider is above it */
        bottom = low = ch - foot->height;
    for (int i = 0; i < form->nkids; i++) {
        const AxControl *k = form->kids[i];
        if (!k->visible || k == foot || (k->kind != AX_TOOLBAR && k->kind != AX_STATUSBAR))
            continue;
        if (k->align == AX_ALTOP && k->top + k->height > top)
            top = k->top + k->height;
        else if (k->align == AX_ALBOTTOM && k->top < bottom)
            bottom = k->top;
    }
    int r = 0;
    if (x + c->width >= cw && y <= top && y + c->height >= bottom)
        r |= 1 << AX_SBVERTICAL;
    if (y + c->height >= low && x <= 0 && x + c->width >= cw)
        r |= 1 << AX_SBHORIZONTAL;
    return r;
}

static void slid(AxControl *bar, void *data);

/* the window's sliders it asked for used again, or its own bars again, as it fills the edges now; 1 changed */
static int edges(struct axc_native *n)
{
    int f = n->no_wbars ? 0 : fills(n->c), changed = 0;
    for (int k = 0; k < 2; k++) {
        int use = n->claimed[k] && (f & (1 << k));
        if (use == n->use[k])
            continue;
        changed = 1;
        AxControl *bar = n->use[k] ? wbar(n, k) : NULL;
        n->use[k] = use;
        if (!use)
            wbar_set(bar, 0, 1, 0, 1);      /* (its own bar again: the window's slider all the track) */
    }
    return changed;
}

/* a form's window opening: the window's own slider for a TCodeEdit that fills that edge (it alone in the form) */
static void form_opening(AxControl *form)
{
    if (!form || form->kind != AX_FORM)
        return;
    ax_realign(form);                       /* (where its controls are now) */
    for (int k = 0; k < 2; k++) {
        struct axc_native *one = NULL;
        int many = 0;
        for (int i = 0; i < g_n; i++) {
            struct axc_native *n = g_all[i];
            if (n->c->form != form || n->no_wbars || !(fills(n->c) & (1 << k)))
                continue;
            many += one != NULL;
            one = n;
        }
        if (!one || many || (form->f->wbar[k] && !one->claimed[k]))   /* (the program's own slider: not taken) */
            continue;
        if (!one->claimed[k]) {
            AxControl *bar = ax_form_scrollbar(form, k);
            if (!bar)
                continue;
            ax_on_scroll(bar, slid, one);
            one->claimed[k] = 1;
            ax_trace("control %s takes the window's %s slider", ax_trace_name(one->c),
                     k == AX_SBVERTICAL ? "vertical" : "horizontal");
        }
        one->use[k] = 1;
        layout(one);
    }
}

/* the window's slider moved (its arrows, its track, the slider dragged): Scintilla scrolled there */
static void slid(AxControl *bar, void *data)
{
    struct axc_native *n = data;
    for (int k = 0; k < 2; k++)
        if (wbar(n, k) == bar) {
            axsci_scroll_to(n->sci, k == AX_SBVERTICAL, ((struct ax_sb *)bar->ud)->pos);
            layout(n);
            ax_invalidate(n->c);
            return;
        }
}

void axc_window_bars(void *nh, int on)
{
    struct axc_native *n = nh;
    n->no_wbars = !on;
    if (edges(n)) {
        layout(n);
        ax_invalidate(n->c);
    }
}

/* the editor's work left something to draw: the control drawn again (where it is shown) */
void axc_ot_redraw(AxControl *c)
{
    for (int i = 0; i < g_n; i++)
        if (g_all[i]->c == c) {
            struct axc_native *n = g_all[i];
            if (!n->shown || !c->form->f->whandle || g_drawing)
                return;    /* (from within a drawing: that drawing shows it) */
            g_drawing = 1;
            layout(n);
            ax_invalidate(c);
            g_drawing = 0;
            return;
        }
}

/* only a part of the picture changed (the caret's blink, a line typed): that part drawn again, not the whole
 * control -- on an Atari each picture put on the screen is its pixels made the screen's planes (ax_look_image), and
 * the whole editor's took about 2 s of a TT's: its caret's blink every 500 ms, the program took all the CPU */
void axc_ot_redraw_part(AxControl *c, int x, int y, int w, int h)
{
    for (int i = 0; i < g_n; i++)
        if (g_all[i]->c == c) {
            struct axc_native *n = g_all[i];
            if (!n->shown || !c->form->f->whandle || g_drawing)
                return;
            int x1 = x + w, y1 = y + h;
            x = x < 0 ? 0 : x, y = y < 0 ? 0 : y;
            x1 = x1 > n->tw ? n->tw : x1, y1 = y1 > n->th ? n->th : y1;
            if (x1 <= x || y1 <= y)
                return;
            g_drawing = 1;
            ax_invalidate_rect(c, (short)(1 + x), (short)(1 + y), (short)(x1 - x), (short)(y1 - y));  /* (the frame's 1) */
            g_drawing = 0;
            return;
        }
}

void *axc_create(AxControl *c, int width, int height)
{
    struct axc_native *n = calloc(1, sizeof(*n));
    if (!n)
        return NULL;
    n->c = c;
    n->sci = axsci_new(c);
    if (!n->sci) {
        free(n);
        return NULL;
    }
    n->w = width - 2, n->h = height - 2;
    n->vb.small = n->hb.small = 1;
    layout(n);
    if (g_n == g_cap) {
        g_cap = g_cap ? g_cap * 2 : 8;
        g_all = realloc(g_all, (size_t)g_cap * sizeof(*g_all));
    }
    g_all[g_n++] = n;
    ax_tick_hook = tick;
    ax_form_open_hook = form_opening;
    return n;
}

void axc_destroy(void *nh)
{
    struct axc_native *n = nh;
    for (int i = 0; i < g_n; i++)
        if (g_all[i] == n) {
            g_all[i] = g_all[--g_n];
            break;
        }
    for (int k = 0; k < 2; k++) {           /* the window's slider it asked for left to the form, all the track */
        const AxControl *form = n->c->form;
        AxControl *bar = n->claimed[k] && form && form->kind == AX_FORM && form->f ? form->f->wbar[k] : NULL;
        if (bar) {
            ax_on_scroll(bar, NULL, NULL);
            if (n->use[k])
                wbar_set(bar, 0, 1, 0, 1);
        }
    }
    axsci_free(n->sci);
    free(n);
}

void axc_place(void *nh, short whandle, int shown, short x, short y, short w, short h)
{
    (void)whandle, (void)x, (void)y;
    struct axc_native *n = nh;
    n->shown = shown && w > 0 && h > 0;
    int moved = (n->claimed[0] || n->claimed[1]) && edges(n);   /* (the window's sliders, or its own bars, again) */
    if (moved || (w > 0 && h > 0 && (w != n->w || h != n->h))) {
        if (w > 0 && h > 0)
            n->w = w, n->h = h;
        layout(n);
    }
}

void axc_focus(void *nh, int on)
{
    struct axc_native *n = nh;
    if (!on == !n->focused)
        return;
    n->focused = on != 0;
    axsci_focus(n->sci, on);
    axc_news(n->c, on ? AXC_N_FOCUSIN : AXC_N_FOCUSOUT);
}

intptr_t axc_send(void *nh, unsigned msg, uintptr_t wp, intptr_t lp)
{
    return axsci_send(((struct axc_native *)nh)->sci, msg, wp, lp);
}

static intptr_t bgr(uint32_t color)         /* the theme's 0xRRGGBB as Scintilla's 0x00BBGGRR */
{
    uint32_t c = ax_rgb(color);
    return (intptr_t)(((c & 0xFF) << 16) | (c & 0xFF00) | ((c >> 16) & 0xFF));
}

static intptr_t mix(intptr_t a, intptr_t b, int pa)    /* a over b, pa of 100 */
{
    intptr_t r = 0;
    for (int s = 0; s < 24; s += 8)
        r |= ((((a >> s) & 255) * pa + ((b >> s) & 255) * (100 - pa)) / 100) << s;
    return r;
}

void axc_look(struct axc_look *lk)
{
    lk->high_contrast = 0;
    lk->font = "Fira Code";                 /* (GemX's fixed-pitch face, its Notepad's) */
    lk->size100 = 1000;
#ifndef AESXCL_TOS                          /* (B14a) the theme's fixed-pitch font (the Atari: its 8x16) */
    const struct theme *t = look();
    if (t && t->font[TF_MONO].family[0])
        lk->font = t->font[TF_MONO].family;
    if (t && t->font[TF_MONO].points > 0)
        lk->size100 = t->font[TF_MONO].points * 100;
#endif
    lk->fore = bgr(AX_CLWINDOWTEXT);
    lk->back = bgr(AX_CLWINDOW);
    lk->sel_back = bgr(AX_CLHIGHLIGHT);
    intptr_t s = lk->sel_back;
    int lum = (int)(((s & 255) * 299 + ((s >> 8) & 255) * 587 + ((s >> 16) & 255) * 114) / 1000);
    lk->sel_fore = lum < 140 ? 0xFFFFFF : 0;
    lk->margin_fore = bgr(AX_CLGRAYTEXT);
    lk->margin_back = bgr(AX_CLBTNFACE);
    lk->line_back = mix(lk->sel_back, lk->back, 8);
}

int axc_eol(void)
{
    return SC_EOL_LF;
}

void axc_post(short whandle)
{
    (void)whandle;
    g_news = 1;                             /* given by the loop's next round (tick) */
}

/* ---- the control's drawing, mouse, wheel and keys ---------------------------------------------------- */

void axc_draw(void *nh, short x, short y, short w, short h)
{
    struct axc_native *n = nh;
    int was = g_drawing;
    g_drawing = 1;
    if (w != n->w || h != n->h) {
        n->w = w, n->h = h;
        layout(n);
    }
    int pw = 0, ph = 0;
    const uint32_t *px = axsci_picture(n->sci, &pw, &ph);
    if (px && pw > 0 && ph > 0) {
        ax_clip_push(x, y, (short)(pw < n->tw ? pw : n->tw), (short)(ph < n->th ? ph : n->th));
        ax_look_image(px, pw, ph, x, y, 0);
        ax_clip_pop();
    }
    int vown = !wbar(n, AX_SBVERTICAL);
    if (vown)
        ax_sb_draw(&n->vb, x, y);
    if (n->hon) {
        ax_sb_draw(&n->hb, x, y);
        if (vown)
            ax_part(AXP_SCROLL_CORNER, 0, (short)(x + n->tw), (short)(y + n->th), n->vb.w, n->hb.h);
    }
    g_drawing = was;
}

void axc_mouse(void *nh, int ev, int x, int y, int clicks, int ks)
{
    struct axc_native *n = nh;
    if (ev == AXM_DOWN) {
        if (ax_mouse_button != AX_MBLEFT) {
            n->drag = 0;
            return;
        }
        n->drag = !wbar(n, AX_SBVERTICAL) && ax_sb_hit(&n->vb, x, y) ? 1 : n->hon && ax_sb_hit(&n->hb, x, y) ? 2 :
                  x < n->tw && y < n->th ? 3 : 0;
    }
    switch (n->drag) {
    case 1:
    case 2: {
        struct ax_sb *b = n->drag == 1 ? &n->vb : &n->hb;
        if (ax_sb_mouse(b, ev, x, y))
            axsci_scroll_to(n->sci, n->drag == 1, b->pos);
        if (ev == AXM_UP)
            n->drag = 0;
        ax_invalidate(n->c);                /* (the bar pressed, let go) */
        break;
    }
    case 3:
        axsci_mouse(n->sci, ev == AXM_DOWN ? 0 : ev == AXM_HOLD ? 1 : 2, clicks, (unsigned)ks, x, y);
        if (ev == AXM_UP)
            n->drag = 0;
        break;
    }
}

void axc_wheel(void *nh, int lines, int ks)
{
    (void)ks;
    axsci_wheel(((struct axc_native *)nh)->sci, lines);
}

/* the keys: Scintilla's (as ax_code_win.c's child_keys leaves them to it), else the program's (0) */
int axc_key(void *nh, uint16_t key, int ks, uint32_t ch)
{
    struct axc_native *n = nh;
    int scan = key >> 8, ascii = key & 0xFF;
    if (scan == 0x01 && !axsci_send(n->sci, SCI_AUTOCACTIVE, 0, 0) && !axsci_send(n->sci, SCI_CALLTIPACTIVE, 0, 0))
        return 0;                           /* Escape: the program's (unless it closes Scintilla's own list) */
    if ((scan >= 0x3B && scan <= 0x44) || scan == 0x57 || scan == 0x58 || (scan >= 0x54 && scan <= 0x5D))
        return 0;                           /* F-keys */
    if ((ks & AX_SSCTRL) && !(ks & AX_SSALT)) {
        /* Ctrl and a letter: the editing ones (A, C, V, X, Y, Z) Scintilla's, by what the key is (its character, or
         * its place on a PC's keyboard) */
        int letter = ascii >= 1 && ascii <= 26 ? 'A' + ascii - 1 : (ascii >= 'a' && ascii <= 'z') ? ascii - 32 :
                     (ascii >= 'A' && ascii <= 'Z') ? ascii : 0;
        if (!letter)
            switch (scan) {
            case 0x1E: letter = 'A'; break;
            case 0x2E: letter = 'C'; break;
            case 0x2F: letter = 'V'; break;
            case 0x2D: letter = 'X'; break;
            case 0x15: letter = 'Y'; break;
            case 0x2C: letter = 'Z'; break;
            }
        unsigned m = 0;
        switch (letter) {
        case 'A': m = SCI_SELECTALL; break;
        case 'C': m = SCI_COPY; break;
        case 'V': m = SCI_PASTE; break;
        case 'X': m = SCI_CUT; break;
        case 'Y': m = SCI_REDO; break;
        case 'Z': m = SCI_UNDO; break;
        }
        if (m) {
            axsci_send(n->sci, m, 0, 0);
            axsci_send(n->sci, SCI_SCROLLCARET, 0, 0);
            return 1;
        }
    }
    if (axsci_key(n->sci, key, (unsigned)ks))   /* arrows, Home, End, Delete, Backspace, Return, Tab ... */
        return 1;
    if (ks & (AX_SSCTRL | AX_SSALT))
        return 0;
    return axsci_char(n->sci, ch);
}

/* ---- the time: Scintilla's timers, and the news given ------------------------------------------------- */

static long tick(int fire)
{
    long soonest = -1;
    for (int i = 0; i < g_n; i++) {
        long t = axsci_tick(g_all[i]->sci, fire);
        if (t >= 0 && (soonest < 0 || t < soonest))
            soonest = t;
    }
    if (g_news) {
        if (!fire)
            return 0;
        g_news = 0;
        axc_deliver();
    }
    return soonest;
}

#endif
