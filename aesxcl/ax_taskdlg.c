/* AESXCL (A13): the task dialog (TTaskDialog) -- Windows' own (TaskDialogIndirect, comctl32's sixth version); where there
 * is none, a form of AESXCL's that has the same things in the same places: an icon, a title, a text, a progress bar,
 * radio buttons, command links, an expanded text, a verification, a footer.
 * AESXCL_DRAWN=1: AESXCL's on Windows too, as its controls (a test's).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"

static const struct { int bit, number; const char *word; } g_common[] = {
    { AX_TCOK, AX_MROK, "AX_OK" }, { AX_TCYES, AX_MRYES, "AX_YES" }, { AX_TCNO, AX_MRNO, "AX_NO" },
    { AX_TCRETRY, AX_MRRETRY, "AX_RETRY" }, { AX_TCCANCEL, AX_MRCANCEL, "AX_CANCEL" },
    { AX_TCCLOSE, AX_MRCLOSE, "AX_CLOSE" },
};
#define NCOMMON ((int)(sizeof(g_common) / sizeof(g_common[0])))

#ifdef AESXCL_GDI                           /* ax_taskdlg_win.c */
int axt_dialog(AxTaskDialog *d);            /* 0: there is none */
enum { AXT_TEXT, AXT_ICONS, AXT_PROGRESS, AXT_ENABLE, AXT_ENABLE_RADIO, AXT_PRESS, AXT_NAVIGATE };
void axt_do(AxTaskDialog *d, int what, int n, int on, const char *s);
#define SYSTEMS(d, what, n, on, s) if ((d) && (d)->handle) { axt_do(d, what, n, on, s); return; }
#else
#define SYSTEMS(d, what, n, on, s)
#endif

static int report(AxTaskDialog *d, int what, intptr_t n, const char *link)
{
    return d->event ? d->event(d, what, n, link) : 0;
}

static int has(const char *s) { return s && *s; }

static int cancellable(const AxTaskDialog *d)
{
    if (d->flags & AX_TFCANCEL || d->common & AX_TCCANCEL || (!d->common && !d->nbuttons))
        return 1;
    for (int i = 0; i < d->nbuttons; i++)
        if (d->buttons[i].number == AX_MRCANCEL)
            return 1;
    return 0;
}

/* ==== AESXCL's own ============================================================================================ */

enum { WIDTH = 420, EDGE = 12, GAP = 8, ICON = 32, TICK = 50 };

struct own {
    AxControl *form, *icon, *title, *text, *expanded, *bar, *expand, *verification, *line, *footer_icon, *footer, *timer;
    AxControl **buttons, **hints, **radios;
    AxControl *common[NCOMMON], *first;     /* first: the one with the focus */
    int is_open, answered, again;
    int ticks, sent, sweep;                 /* the timer's and the marquee's, in TICKs */
};

static AxControl *put(AxKind k, AxControl *p, const char *name, const char *caption)
{
    AxControl *c = ax_create(k, p, name);
    if (c && caption)
        ax_set_caption(c, caption);
    return c;
}

/* ---- the icons ---- */

static double least(double a, double b) { return a < b ? a : b; }
static double most(double a, double b) { return a > b ? a : b; }

/* how far x, y is from the line between two points */
static double from_line(double x, double y, double ax, double ay, double bx, double by)
{
    double ux = bx - ax, uy = by - ay, t = ((x - ax) * ux + (y - ay) * uy) / (ux * ux + uy * uy);
    t = most(0, least(1, t));
    double px = x - ax - t * ux, py = y - ay - t * uy, q = px * px + py * py, r = q > 1 ? q : 1;
    for (int i = 0; i < 12; i++)            /* (a square root without the maths library) */
        r = (r + q / r) / 2;
    return r;
}

static double from_point(double x, double y, double ax, double ay)
{
    return from_line(x, y, ax, ay, ax + 1e-6, ay);
}

/* a colour over what is there, as much of it as is inside an edge D away (less than 0: within) */
static uint32_t over(uint32_t under, uint32_t rgb, double d)
{
    double a = most(0, least(1, 0.5 - d)), b = (under >> 24) / 255.0 * (1 - a), all = a + b;
    if (all <= 0)
        return 0;
    uint32_t out = (uint32_t)(all * 255 + 0.5) << 24;
    for (int k = 0; k < 24; k += 8)
        out |= (uint32_t)(((rgb >> k & 255) * a + (under >> k & 255) * b) / all + 0.5) << k;
    return out;
}

static void draw_icon(uint32_t *px, int size, int which)
{
    double z = size / 32.0;
    for (int j = 0; j < size; j++)
        for (int i = 0; i < size; i++) {
            double x = (i + 0.5) / z, y = (j + 0.5) / z;
            uint32_t p = 0;
            switch (which) {
            case AX_TDWARNING:
                {
                    /* inside all three sides, its corners round */
                    double s = 0.447, c = 0.894;
                    double d = most(y - 26.5, most((4.5 - y) * s + (16 - x) * c - 0.6, (4.5 - y) * s + (x - 16) * c - 0.6));
                    p = over(p, 0xF2B200, (d - 1.5) * z);
                    p = over(p, 0x202020, (from_line(x, y, 16, 12, 16, 18.5) - 1.5) * z);
                    p = over(p, 0x202020, (from_point(x, y, 16, 23) - 1.7) * z);
                }
                break;
            case AX_TDERROR:
                p = over(p, 0xC42B1C, (from_point(x, y, 16, 16) - 14) * z);
                p = over(p, 0xFFFFFF, (from_line(x, y, 11, 11, 21, 21) - 1.5) * z);
                p = over(p, 0xFFFFFF, (from_line(x, y, 21, 11, 11, 21) - 1.5) * z);
                break;
            case AX_TDINFORMATION:
                p = over(p, 0x0067C0, (from_point(x, y, 16, 16) - 14) * z);
                p = over(p, 0xFFFFFF, (from_line(x, y, 16, 15, 16, 22) - 1.5) * z);
                p = over(p, 0xFFFFFF, (from_point(x, y, 16, 10) - 1.8) * z);
                break;
            case AX_TDSHIELD:
                {
                    /* straight above, two arcs below */
                    double d = most(most(4 - x, x - 28), 4 - y);
                    if (y > 14)
                        d = most(from_point(x, y, 28, 14), from_point(x, y, 4, 14)) - 22;
                    d = y > 14 ? most(d, most(4 - x, x - 28)) : d;
                    p = over(p, (x < 16) == (y < 15) ? 0x1F5FBF : 0xF2B200, d * z);
                }
                break;
            }
            px[j * size + i] = p;
        }
}

static void show_icon(AxControl *image, int which, const uint32_t *own, int w, int h, int size)
{
    if (!image)
        return;
    if (own && w > 0 && h > 0) {
        ax_set_picture_rgba(image, own, w, h);
        return;
    }
    uint32_t *px = calloc((size_t)(size * size), sizeof(*px));
    if (!px)
        return;
    draw_icon(px, size, which);
    ax_set_picture_rgba(image, px, size, size);
    free(px);
}

/* ---- where all is ---- */

/* a text as wide as W, where it starts; its bottom */
static int place_text(AxControl *c, int l, int t, int w)
{
    if (!c)
        return t;
    if (c->kind == AX_LABEL)
        ax_set_word_wrap(c, 1);             /* (first: its width is its text's without) */
    ax_set_bounds(c, l, t, w, c->kind == AX_LABEL ? ax_height(c) : ax_link_height(c, w));
    return t + ax_height(c);
}

static int shown(AxControl *c, int on)
{
    if (c)
        ax_set_visible(c, on);
    return c && on;
}

static void place(AxTaskDialog *d)
{
    struct own *o = d->own;
    int commands = d->flags & (AX_TFCOMMANDS | AX_TFCOMMANDS0), foot = d->flags & AX_TFFOOTER;
    int l = EDGE, y = EDGE, right = WIDTH - EDGE;
    if (o->icon) {
        ax_set_bounds(o->icon, l, y, ICON, ICON);
        l += ICON + EDGE;
    }
    if (o->title)
        y = place_text(o->title, l, y, right - l) + GAP;
    if (o->text)
        y = place_text(o->text, l, y, right - l) + GAP;
    if (!foot && shown(o->expanded, o->is_open))
        y = place_text(o->expanded, l, y, right - l) + GAP;
    if (o->icon && y < EDGE + ICON + GAP)
        y = EDGE + ICON + GAP;
    if (o->bar) {
        ax_set_bounds(o->bar, l, y, right - l, 16);
        y += 16 + GAP;
    }
    for (int i = 0; i < d->nradios; i++) {
        ax_set_bounds(o->radios[i], l, y, right - l, ax_height(o->radios[i]));
        y += ax_height(o->radios[i]) + 4;
    }
    if (d->nradios)
        y += GAP - 4;
    for (int i = 0; commands && i < d->nbuttons; i++) {
        ax_set_bounds(o->buttons[i], l, y, right - l, 30);
        y += 32;
        if (o->hints[i])
            y = place_text(o->hints[i], l + GAP, y, right - l - GAP) + 2;
        y += 4;
    }
    y += 4;
    /* the row of buttons, from the right; what is at its left under it when there is no room */
    int x = right, row = 0;
    for (int i = NCOMMON - 1; i >= 0; i--)
        if (o->common[i]) {
            x -= 80;
            ax_set_bounds(o->common[i], x, y, 80, 28);
            x -= GAP, row = 28;
        }
    for (int i = commands ? -1 : d->nbuttons - 1; i >= 0; i--) {
        int w = ax_width(o->buttons[i]);
        if (x - w < EDGE && x < right)
            x = right, y += 28 + GAP;
        x -= w;
        ax_set_bounds(o->buttons[i], x, y, w, 28);
        x -= GAP, row = 28;
    }
    int at = y, side = 0;
    AxControl *left[2] = { o->expand, o->verification };
    for (int i = 0; i < 2; i++)
        if (left[i]) {
            if (!side && row && EDGE + ax_width(left[i]) > x)
                at = y + row + GAP;
            side = 1;
            ax_set_bounds(left[i], EDGE, at, ax_width(left[i]), ax_height(left[i]));
            at += ax_height(left[i]) + 4;
        }
    y = at > y + row ? at : y + row;
    y += EDGE;
    int more = foot && o->expanded && o->is_open;
    if (o->footer || (foot && o->expanded)) {
        if (shown(o->line, o->footer || more)) {
            ax_set_bounds(o->line, 0, y, WIDTH, 2);
            y += 2 + GAP;
        }
        l = EDGE;
        if (o->footer_icon) {
            ax_set_bounds(o->footer_icon, l, y, 16, 16);
            l += 16 + GAP;
        }
        if (o->footer)
            y = place_text(o->footer, l, y, right - l) + GAP;
        if (foot && shown(o->expanded, more))
            y = place_text(o->expanded, EDGE, y, right - EDGE) + GAP;
    }
    ax_set_client_size(o->form, WIDTH, y);
}

/* ---- what is done with it ---- */

static void answer(AxTaskDialog *d, int number)
{
    struct own *o = d->own;
    if (o->answered || report(d, AX_TEBUTTON, number, NULL))
        return;
    d->number = number;
    o->answered = 1;
    ax_set_modal_result(o->form, number);
}

static void on_button(AxControl *c, void *data) { answer(data, (int)ax_tag(c)); }

static void on_radio(AxControl *c, void *data)
{
    AxTaskDialog *d = data;
    if (!ax_checked(c) || d->radio == (int)ax_tag(c))
        return;
    d->radio = (int)ax_tag(c);
    report(d, AX_TERADIO, d->radio, NULL);
}

static void on_verification(AxControl *c, void *data)
{
    AxTaskDialog *d = data;
    if (d->verified == ax_checked(c))
        return;
    d->verified = ax_checked(c);
    report(d, AX_TEVERIFICATION, d->verified, NULL);
}

static void on_link(AxControl *c, const char *ref, int is_id, void *data)
{
    (void)c, (void)is_id;
    report(data, AX_TELINK, 0, ref);
}

static void name_expand(AxTaskDialog *d)
{
    struct own *o = d->own;
    char s[300];
    snprintf(s, sizeof(s), "%s %s", o->is_open ? "-" : "+", has(d->expand) ? d->expand : ax_tr(o->is_open ? "AX_HIDE_DETAILS" : "AX_SEE_DETAILS"));
    ax_set_caption(o->expand, s);
}

static void on_expand(AxControl *c, void *data)
{
    AxTaskDialog *d = data;
    struct own *o = d->own;
    (void)c;
    o->is_open = !o->is_open;
    name_expand(d);
    place(d);
    report(d, AX_TEEXPANDED, o->is_open, NULL);
}

static void on_tick(AxControl *c, void *data)
{
    AxTaskDialog *d = data;
    struct own *o = d->own;
    (void)c;
    o->ticks++;
    if (o->bar && d->flags & AX_TFMARQUEE) {
        o->sweep = (o->sweep + 4) % 104;
        ax_set_position(o->bar, o->sweep);
    }
    if (d->flags & AX_TFTIMER && o->ticks - o->sent >= 200 / TICK) {
        o->sent = o->ticks;
        if (report(d, AX_TETIMER, (intptr_t)o->ticks * TICK, NULL))
            o->ticks = o->sent = 0;
    }
}

/* its closer (also once a button has answered: modal_result) */
static void on_close_query(AxControl *c, int *can, void *data)
{
    AxTaskDialog *d = data;
    struct own *o = d->own;
    (void)c;
    if (o->answered)
        return;
    if (cancellable(d))
        answer(d, AX_MRCANCEL);
    *can = o->answered;
}

static void on_show(AxControl *c, void *data)
{
    struct own *o = ((AxTaskDialog *)data)->own;
    (void)c;
    if (o->first)
        ax_set_focus(o->first);
}

static int on_short_cut(AxControl *c, uint16_t key, unsigned ks, void *data)
{
    (void)c, (void)ks;
    if ((key & 0xFF) != 27 || !cancellable(data))
        return 0;
    answer(data, AX_MRCANCEL);
    return 1;
}

/* ---- making it ---- */

static int with_links(const AxTaskDialog *d, const char *s) { return d->flags & AX_TFLINKS && s && strstr(s, "<a"); }

/* the title's font */
static void big(AxControl *c)
{
    int size = ax_font_size(c);
    ax_set_font(c, NULL, (size > 0 ? size : 9) + 3, AX_FSBOLD);
}

static AxControl *new_text(AxTaskDialog *d, const char *name, const char *s)
{
    struct own *o = d->own;
    if (!has(s))
        return NULL;
    AxControl *c;
    if (with_links(d, s)) {
        c = put(AX_PANEL, o->form, name, NULL);
        ax_link_label(c);
        ax_set_caption(c, s);
        ax_on_link(c, on_link, d);
    } else
        c = put(AX_LABEL, o->form, name, s);
    return c;
}

static AxControl *new_button(AxTaskDialog *d, const char *name, const char *caption, int number, int on)
{
    struct own *o = d->own;
    AxControl *b = put(AX_BUTTON, o->form, name, caption);
    ax_set_tag(b, number);
    ax_set_enabled(b, on);
    ax_on_click(b, on_button, d);
    return b;
}

static int make(AxTaskDialog *d)
{
    struct own *o = d->own;
    AxControl *f = o->form, *first = NULL;
    char name[32];
    int commands = d->flags & (AX_TFCOMMANDS | AX_TFCOMMANDS0), chosen = 0;
    AxControl *m = ax_main_form();
    ax_set_caption(f, has(d->caption) ? d->caption : m ? ax_caption(m) : "");
    if (d->nbuttons) {
        o->buttons = calloc((size_t)d->nbuttons, sizeof(*o->buttons));
        o->hints = calloc((size_t)d->nbuttons, sizeof(*o->hints));
    }
    if (d->nradios)
        o->radios = calloc((size_t)d->nradios, sizeof(*o->radios));
    if ((d->nbuttons && (!o->buttons || !o->hints)) || (d->nradios && !o->radios))
        return 0;
    if (d->icon || d->picture) {
        o->icon = put(AX_IMAGE, f, "Icon", NULL);
        show_icon(o->icon, d->icon, d->picture, d->picture_w, d->picture_h, ICON);
    }
    if ((o->title = new_text(d, "Title", d->title)) != NULL)
        big(o->title);
    o->text = new_text(d, "Text", d->text);
    o->expanded = new_text(d, "Expanded", d->expanded);
    if (d->flags & (AX_TFPROGRESS | AX_TFMARQUEE))
        o->bar = put(AX_PROGRESSBAR, f, "Bar", NULL);
    for (int i = 0; i < d->nradios; i++) {
        snprintf(name, sizeof(name), "Radio%d", i + 1);
        AxControl *r = o->radios[i] = put(AX_RADIOBUTTON, f, name, d->radios[i].caption);
        ax_set_tag(r, d->radios[i].number);
        ax_set_enabled(r, d->radios[i].enabled);
        ax_on_click(r, on_radio, d);
        if (d->radios[i].is_default)
            chosen = d->radios[i].number;
    }
    if (d->nradios && !chosen && !(d->flags & AX_TFNORADIO))
        chosen = d->radios[0].number;
    d->radio = chosen;
    for (int i = 0; i < d->nradios; i++)
        ax_set_checked(o->radios[i], chosen && d->radios[i].number == chosen);
    for (int i = 0; i < d->nbuttons; i++) {
        const AxTaskButton *t = &d->buttons[i];
        char s[300];
        snprintf(name, sizeof(name), "Button%d", i + 1);
        snprintf(s, sizeof(s), "%s%s", d->flags & AX_TFCOMMANDS ? "> " : "", t->caption ? t->caption : "");
        AxControl *b = o->buttons[i] = new_button(d, name, s, t->number, t->enabled);
        if (!commands) {
            /* as wide as its words: a label's width */
            AxControl *l = put(AX_LABEL, f, "Width", s);
            int w = ax_width(l) + 24;
            ax_free(l);
            ax_set_width(b, w < 80 ? 80 : w > WIDTH - 2 * EDGE ? WIDTH - 2 * EDGE : w);
        } else if (has(t->hint)) {
            snprintf(name, sizeof(name), "Hint%d", i + 1);
            o->hints[i] = put(AX_LABEL, f, name, t->hint);
        }
        if (t->number == AX_MRCANCEL)
            ax_set_cancel(b, 1);
        if (t->is_default || t->number == d->chosen)
            first = b;
    }
    for (int i = 0; i < NCOMMON; i++)
        if (d->common & g_common[i].bit || (!d->common && !d->nbuttons && !i)) {
            AxControl *b = o->common[i] = new_button(d, g_common[i].word + 3, ax_tr(g_common[i].word), g_common[i].number, 1);
            if (g_common[i].number == AX_MRCANCEL)
                ax_set_cancel(b, 1);
            if (d->chosen == g_common[i].number)
                first = b;
        }
    for (int i = 0; !first && i < d->nbuttons; i++)
        first = o->buttons[i];
    for (int i = 0; !first && i < NCOMMON; i++)
        first = o->common[i];
    if (first)
        ax_set_default(first, 1);
    o->is_open = (d->flags & AX_TFEXPANDED) != 0;
    if (o->expanded) {
        o->expand = put(AX_BUTTON, f, "Expand", "");
        ax_set_width(o->expand, 120);
        ax_set_height(o->expand, 24);
        ax_on_click(o->expand, on_expand, d);
        name_expand(d);
    }
    d->verified = has(d->verification) && d->flags & AX_TFVERIFIED;
    if (has(d->verification)) {
        o->verification = put(AX_CHECKBOX, f, "Verification", d->verification);
        ax_set_checked(o->verification, d->verified);
        ax_on_click(o->verification, on_verification, d);
    }
    o->footer = new_text(d, "Footer", d->footer);
    if (o->footer || (o->expanded && d->flags & AX_TFFOOTER)) {
        o->line = put(AX_BEVEL, f, "Line", NULL);
        ax_set_shape(o->line, AX_SHTOPLINE);
    }
    if (o->footer && (d->footer_icon || d->footer_picture)) {
        o->footer_icon = put(AX_IMAGE, f, "FooterIcon", NULL);
        show_icon(o->footer_icon, d->footer_icon, d->footer_picture, d->footer_w, d->footer_h, 16);
    }
    if (d->flags & (AX_TFTIMER | AX_TFMARQUEE)) {
        o->timer = put(AX_TIMER, f, "Timer", NULL);
        ax_set_interval(o->timer, TICK);
        ax_on_timer(o->timer, on_tick, d);
        ax_set_enabled(o->timer, 1);
    }
    ax_task_set_progress(d);
    place(d);
    o->first = first;
    ax_on_show(f, on_show, d);
    return 1;
}

static void unmake(struct own *o)
{
    ax_free(o->form);
    free(o->buttons), free(o->hints), free(o->radios);
}

static int own_dialog(AxTaskDialog *d)
{
    struct own *o = calloc(1, sizeof(*o));
    int r = 0;
    if (!o)
        return 0;
    d->own = o;
    do {                                    /* (each page of a dialog that is navigated) */
        int again = o->again;
        memset(o, 0, sizeof(*o));
        o->form = ax_create(AX_FORM, NULL, "TaskDialog");
        ax_set_border_style(o->form, AX_BSDIALOG);
        ax_set_form_position(o->form, d->flags & AX_TFINWINDOW ? AX_POMAINFORMCENTER : AX_POSCREENCENTER);
        ax_on_close_query(o->form, on_close_query, d);
        ax_on_short_cut(o->form, on_short_cut, d);
        r = make(d);
        if (r) {
            if (!again) {
                report(d, AX_TECONSTRUCTED, 0, NULL);
                report(d, AX_TECREATED, 0, NULL);
            } else
                report(d, AX_TENAVIGATED, 0, NULL);
            ax_show_modal(o->form);
        }
        again = o->again;
        unmake(o);
        o->again = again;
    } while (r && o->again);
    report(d, AX_TEDESTROYED, 0, NULL);
    free(o);
    d->own = NULL;
    return r;
}

/* ==== both ====================================================================================================== */

int ax_task_dialog(AxTaskDialog *d)
{
    if (!d)
        return 0;
    d->number = d->radio = d->verified = 0;
    d->handle = d->own = NULL;
#ifdef AESXCL_GDI
    if (axt_dialog(d))
        return 1;
#endif
    return own_dialog(d);
}

void ax_task_set_text(AxTaskDialog *d, int which, const char *s)
{
    struct own *o = d ? d->own : NULL;
    SYSTEMS(d, AXT_TEXT, which, 0, s)
    if (!o || !o->form)
        return;
    if (which == AX_TXCAPTION) {
        ax_set_caption(o->form, s ? s : "");
        return;
    }
    AxControl *c = which == AX_TXTITLE ? o->title : which == AX_TXTEXT ? o->text : which == AX_TXFOOTER ? o->footer : o->expanded;
    if (!c)                                 /* (as Windows': a part that it was made without stays away) */
        return;
    if (with_links(d, s) && c->kind == AX_LABEL) {      /* its first link: another kind of control */
        AxControl **at = which == AX_TXTITLE ? &o->title : which == AX_TXTEXT ? &o->text : which == AX_TXFOOTER ? &o->footer : &o->expanded;
        ax_free(c);
        c = *at = new_text(d, which == AX_TXTITLE ? "Title" : which == AX_TXTEXT ? "Text" : which == AX_TXFOOTER ? "Footer" : "Expanded", s);
        if (c == o->title)
            big(c);
    } else
        ax_set_caption(c, s ? s : "");
    place(d);
}

void ax_task_set_icons(AxTaskDialog *d)
{
    struct own *o = d ? d->own : NULL;
    SYSTEMS(d, AXT_ICONS, 0, 0, NULL)
    if (!o)
        return;
    show_icon(o->icon, d->icon, d->picture, d->picture_w, d->picture_h, ICON);
    show_icon(o->footer_icon, d->footer_icon, d->footer_picture, d->footer_w, d->footer_h, 16);
}

void ax_task_set_progress(AxTaskDialog *d)
{
    struct own *o = d ? d->own : NULL;
    if (!d || !(d->flags & (AX_TFPROGRESS | AX_TFMARQUEE)))
        return;
    int top = d->greatest > d->least ? d->greatest : d->least + 100;
    SYSTEMS(d, AXT_PROGRESS, 0, 0, NULL)
    if (!o || !o->bar || d->flags & AX_TFMARQUEE)
        return;
    ax_set_min(o->bar, d->least);
    ax_set_max(o->bar, top);
    ax_set_position(o->bar, d->position);
}

void ax_task_enable(AxTaskDialog *d, int number, int on)
{
    struct own *o = d ? d->own : NULL;
    SYSTEMS(d, AXT_ENABLE, number, on, NULL)
    if (!o)
        return;
    for (int i = 0; i < d->nbuttons; i++)
        if (o->buttons[i] && d->buttons[i].number == number)
            ax_set_enabled(o->buttons[i], on);
    for (int i = 0; i < NCOMMON; i++)
        if (o->common[i] && g_common[i].number == number)
            ax_set_enabled(o->common[i], on);
}

void ax_task_enable_radio(AxTaskDialog *d, int number, int on)
{
    struct own *o = d ? d->own : NULL;
    SYSTEMS(d, AXT_ENABLE_RADIO, number, on, NULL)
    for (int i = 0; o && i < d->nradios; i++)
        if (o->radios[i] && d->radios[i].number == number)
            ax_set_enabled(o->radios[i], on);
}

void ax_task_press(AxTaskDialog *d, int number)
{
    SYSTEMS(d, AXT_PRESS, number, 0, NULL)
    if (d && d->own)
        answer(d, number);
}

void ax_task_navigate(AxTaskDialog *d)
{
    struct own *o = d ? d->own : NULL;
    SYSTEMS(d, AXT_NAVIGATE, 0, 0, NULL)
    if (!o || o->answered)
        return;
    o->again = o->answered = 1;
    ax_set_modal_result(o->form, AX_MROK);
}
