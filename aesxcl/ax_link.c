/* AESXCL (A13): a text with links in it, Delphi's TLinkLabel -- "Read <a href="notes.html">the notes</a> first.": the
 * links underlined in the accent, the hand over them; a click, or Return on the one Tab came to, tells the program.
 * A panel made one by ax_link_label; its Caption the text.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ax_int.h"
#include "aes_int.h"
#include "look.h"

struct link { char *ref; int id; };         /* id: <a id="...">, else href */
struct piece { char *text; int link, x, y, w; };        /* link -1: plain text */
struct linkdata {
    struct link *links;
    int nlinks;
    struct piece *pieces;
    int npieces, line, w, h;                /* a line's height; the whole's size */
    char *of;                               /* what they were made of: the text, the width, the font */
    int fit, at, down;                      /* fit: it takes its text's size; at: the link with the focus */
    AxLinkEvent fn;
    void *data;
};

static const struct ax_class ax_link_class;

static struct linkdata *ld(const AxControl *c)
{
    return c && c->cls == &ax_link_class ? c->ud : NULL;
}

static void drop(struct linkdata *d)
{
    for (int i = 0; i < d->nlinks; i++)
        free(d->links[i].ref);
    for (int i = 0; i < d->npieces; i++)
        free(d->pieces[i].text);
    free(d->links), free(d->pieces), free(d->of);
    d->links = NULL, d->pieces = NULL, d->of = NULL;
    d->nlinks = d->npieces = 0;
}

static void lk_init(AxControl *c)
{
    struct linkdata *d = calloc(1, sizeof(*d));
    d->down = -1;
    c->ud = d;
}

static void lk_fini(AxControl *c)
{
    drop(c->ud);
    free(c->ud);
    c->ud = NULL;
}

static int starts(const char *s, const char *word)
{
    for (; *word; s++, word++)
        if (tolower((unsigned char)*s) != *word)
            return 0;
    return 1;
}

/* a tag's href or id, malloc'd; "" none */
static char *ref_of(const char *tag, const char *end, int *id)
{
    *id = 0;
    for (const char *p = tag; p < end; p++) {
        if (!isspace((unsigned char)p[-1]) || (!starts(p, "href") && !starts(p, "id")))
            continue;
        *id = starts(p, "id");
        for (p += *id ? 2 : 4; p < end && isspace((unsigned char)*p); p++)
            ;
        if (p >= end || *p != '=')
            continue;
        for (p++; p < end && isspace((unsigned char)*p); p++)
            ;
        char q = p < end && (*p == '"' || *p == '\'') ? *p++ : 0;
        const char *e = p;
        while (e < end && (q ? *e != q : !isspace((unsigned char)*e)))
            e++;
        char *s = malloc((size_t)(e - p) + 1);
        memcpy(s, p, (size_t)(e - p)), s[e - p] = 0;
        return s;
    }
    return ax_strdup("");
}

/* a run of text from x, y on, a new line where it does not fit in width (0: any) */
static void put(struct linkdata *d, const AxControl *c, const char *s, size_t n, int link, int width, int *x, int *y)
{
    while (n) {
        size_t k = 0, fits = 0;
        char *t = malloc(n + 1);
        int w = 0;
        memcpy(t, s, n), t[n] = 0;
        size_t line = strcspn(t, "\r\n");
        t[line] = 0;
        w = ax_text_width_of(c, t);
        k = line;
        if (width > 0 && *x + w > width) {  /* its words that fit; a first word in a line always does */
            for (size_t i = 1; i <= line; i++)
                if (i == line || t[i] == ' ') {
                    char was = t[i];
                    t[i] = 0;
                    int ww = ax_text_width_of(c, t);
                    t[i] = was;
                    if (*x + ww > width && (fits || *x > 0))
                        break;
                    fits = i;
                    if (*x + ww > width)
                        break;
                }
            t[fits] = 0;
            k = fits;
            w = ax_text_width_of(c, t);
        }
        if (k) {
            d->pieces = realloc(d->pieces, (size_t)(d->npieces + 1) * sizeof(*d->pieces));
            d->pieces[d->npieces++] = (struct piece){ ax_strdup(t), link, *x, *y, w };
            *x += w;
            if (*x > d->w)
                d->w = *x;
        }
        free(t);
        s += k, n -= k;
        if (!n)
            break;
        if (*s == '\r')
            s++, n--;
        if (n && *s == '\n')
            s++, n--;
        else if (*s == ' ' && k < line)     /* (the space a line ends with) */
            s++, n--;
        *x = 0, *y += d->line;
    }
}

/* its lines for a width; again only when the text, the width or the font is another */
static struct linkdata *layout(AxControl *c, int width)
{
    struct linkdata *d = c->ud;
    const char *fam, *s = c->caption ? c->caption : "";
    short pts, sty;
    ax_font_spec(c, &fam, &pts, &sty);
    size_t room = strlen(s) + strlen(fam ? fam : "") + 64;
    char *of = malloc(room);
    snprintf(of, room, "%d %d %d %s|%s", width, pts, sty, fam ? fam : "", s);
    if (d->of && !strcmp(d->of, of)) {
        free(of);
        return d;
    }
    drop(d);
    d->of = of;
    d->line = ax_line_height_of(c), d->w = 0;
    int x = 0, y = 0, link = -1;
    while (*s) {
        const char *lt = s;
        const char *end = NULL;
        int close = 0;
        while ((lt = strchr(lt, '<')) != NULL) {
            close = starts(lt, "</a>");
            if (close || (starts(lt, "<a") && (lt[2] == '>' || isspace((unsigned char)lt[2])))) {
                end = strchr(lt, '>');
                break;
            }
            lt++;
        }
        if (!end) {
            put(d, c, s, strlen(s), link, width, &x, &y);
            break;
        }
        put(d, c, s, (size_t)(lt - s), link, width, &x, &y);
        if (close) {
            link = -1;
        } else {
            int id;
            char *ref = ref_of(lt + 2, end, &id);
            d->links = realloc(d->links, (size_t)(d->nlinks + 1) * sizeof(*d->links));
            d->links[d->nlinks] = (struct link){ ref, id };
            link = d->nlinks++;
        }
        s = end + 1;
    }
    d->h = y + d->line;
    if (d->at >= d->nlinks)
        d->at = 0;
    return d;
}

/* the width its lines have: any, when it takes its size of them */
static int d_width(const AxControl *c)
{
    return ((const struct linkdata *)c->ud)->fit ? 0 : c->width;
}

static int link_at(AxControl *c, int x, int y)
{
    int part;
    if (c->nat)                             /* (Windows's own has its lines where it has them) */
        return ax_nat_hit(c, x, y, &part);
    struct linkdata *d = layout(c, d_width(c));
    for (int i = 0; i < d->npieces; i++) {
        const struct piece *p = &d->pieces[i];
        if (p->link >= 0 && x >= p->x && x < p->x + p->w && y >= p->y && y < p->y + d->line)
            return p->link;
    }
    return -1;
}

int ax_link_over(AxControl *c, int x, int y)
{
    return ld(c) && ax_effectively_enabled(c) && link_at(c, x, y) >= 0;
}

static void lk_draw(AxControl *c, short x, short y, short w, short h)
{
    if (ax_nat_shows(c))
        return;
    struct linkdata *d = layout(c, d_width(c));
    short vh = ax_vh(), ink, accent = ax_pen(TC_ACCENT);
    int on = ax_effectively_enabled(c), focus = ax_focused(c);
    if (c->own_back)
        ax_fill(x, y, w, h, ax_rgb_pen(c->back_color));
    ink = !on ? ax_pen(TC_MENU_DISABLED) : ax_font_color(c) != AX_CLNONE ? ax_rgb_pen(ax_font_color(c)) : ax_pen(TC_INK);
    if (!on)
        accent = ink;
    for (int i = 0; i < d->npieces; i++) {
        const struct piece *p = &d->pieces[i];
        short px = (short)(x + p->x), py = (short)(y + p->y);
        ax_font_on(c);
        vst_color(vh, p->link >= 0 ? accent : ink);
        vswr_mode(vh, MD_TRANS);
        v_gtext(vh, px, py, p->text);
        vswr_mode(vh, MD_REPLACE);
        vst_effects(vh, 0);
        vst_font(vh, 1);
        if (p->link >= 0)
            ax_fill(px, (short)(py + d->line - 1 - d->line / 8), (short)p->w, 1, accent);
        if (focus && p->link == d->at)
            ax_focus_rect(px, py, (short)p->w, (short)d->line);
    }
}

static void follow(AxControl *c, int link)
{
    struct linkdata *d = c->ud;
    if (link < 0 || link >= d->nlinks)
        return;
    d->at = link;
    ax_invalidate(c);
    if (d->fn)
        d->fn(c, d->links[link].ref, d->links[link].id, d->data);       /* (it may be freed there) */
}

static void lk_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    (void)clicks, (void)ks;
    struct linkdata *d = c->ud;
    if (ev == AXM_DOWN)
        d->down = link_at(c, x, y);
    if (ev != AXM_UP)
        return;
    int on = link_at(c, x, y), was = d->down;
    d->down = -1;
    if (on >= 0 && on == was)
        follow(c, on);
    else if (was < 0 && on < 0 && x >= 0 && y >= 0 && x < c->width && y < c->height)
        ax_fire(c, EV_CLICK);
}

static int lk_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct linkdata *d = layout(c, d_width(c));
    int to = d->at + (ks & AX_SSSHIFT ? -1 : 1);
    if (key >> 8 == 0x0F && !(ks & (AX_SSCTRL | AX_SSALT)) && to >= 0 && to < d->nlinks) {
        d->at = to;                         /* Tab: its next link, then the next control */
        ax_invalidate(c);
        return 1;
    }
    if ((ch == 13 || ch == ' ') && !(ks & (AX_SSCTRL | AX_SSALT)) && d->nlinks) {
        follow(c, d->at);
        return 1;
    }
    return 0;
}

static void lk_focus(AxControl *c, int on)
{
    struct linkdata *d = c->ud;
    if (on && d->down < 0)
        d->at = 0;
}

static void lk_font(AxControl *c)
{
    if (((struct linkdata *)c->ud)->fit)
        ax_link_fit(c, 1);
}

static const struct ax_class ax_link_class = { lk_init, lk_fini, lk_draw, lk_mouse, lk_key, NULL, lk_focus, 1, NULL, NULL, NULL,
                                               lk_font };

void ax_link_label(AxControl *c)
{
    if (!c || c->kind != AX_PANEL || c->cls == &ax_link_class)
        return;
    if (c->cls && c->cls->fini)
        c->cls->fini(c);
    c->cls = &ax_link_class;
    c->cls->init(c);
    c->bevel_outer = AX_BVNONE;
    ax_changed(c);
}

/* as high as its text is in W pixels across */
int ax_link_height(AxControl *c, int w) { return ld(c) ? layout(c, w)->h : 0; }

int ax_is_link(const AxControl *c) { return ld(c) != NULL; }

void ax_link_facts(AxControl *c, int *fit, int *at)
{
    const struct linkdata *d = ld(c);
    *fit = d && d->fit, *at = d && d->nlinks && ax_has_keys(c) ? d->at : -1;
}

void ax_link_fit(AxControl *c, int on)
{
    struct linkdata *d = ld(c);
    if (!d)
        return;
    d->fit = on != 0;
    if (on) {
        layout(c, 0);
        ax_set_bounds(c, c->left, c->top, d->w > 0 ? d->w : 1, d->h);
    }
    ax_invalidate(c);
}

void ax_on_link(AxControl *c, AxLinkEvent fn, void *data)
{
    struct linkdata *d = ld(c);
    if (d)
        d->fn = fn, d->data = data;
}
