/* AESXCL for the web (A10 W5): the browser's look -- the AES's theme from the page's own colours, as look_win.c takes
 * Windows's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The page (web\shell.html, axwLook) measures CSS's system colours under the browser's colour scheme --
 * prefers-color-scheme, light or dark: Canvas, CanvasText, ButtonFace, ButtonText, ButtonBorder, Field, FieldText,
 * Highlight, HighlightText, GrayText, the accent (AccentColor where the browser has it, else the accent its form
 * controls draw with) -- and the form controls' font (a button's) family and size; aes_native_theme() makes GemX's theme
 * of them.  look() calls it (lib/aes/look.c, patched by web\build.py), on the program's side and the server's, which
 * are one in a page.  A page's form is the page's: its paper is Canvas, its fields Field, its buttons ButtonFace in
 * ButtonBorder, the chosen and the default the accent; the desktop behind the windows a shade of Canvas.
 *
 * The VDI draws with the page's fonts alone (/System/Fonts: Noto Sans, Fira Code, Unifont): the controls' family is
 * taken where the page has it, else Noto Sans; its size is the browser's (Chromium's and Firefox's 13.33 px: 10 pt,
 * GemX's own), the AES's objects drawn in it (objc.c, patched as spike\build.ps1 patches it for Windows).
 *
 * ?look=gemx: GemX's own theme (the page measures nothing; the theme as before W5).  ?scheme=light|dark: that scheme
 * whatever the browser prefers.  The scheme changed while the page runs: web\gem_web.c reloads the look and redraws.
 */
#include <emscripten.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "theme.h"

EM_JS_DEPS(axw_look_deps, "$stringToUTF8");
EM_JS(int, axw_look_read, (char *out, int n), {
    var s = Module.axwLook ? Module.axwLook() : '';
    if (!s)
        return 0;
    stringToUTF8(s, out, n);
    return 1;
});

struct page_look {
    int dark, have_accent;
    struct theme_rgba canvas, text, face, face_text, border, field, field_text, hi, hi_text, gray, accent, accent_text;
    char family[64];
    double px;
};

/* "rgb(r, g, b)" or "rgba(r, g, b, a)" or "#rrggbb": 1 read */
static int colour(const char *v, struct theme_rgba *c)
{
    unsigned r, g, b;
    float a = 1;
    if (sscanf(v, "rgba(%u, %u, %u, %f)", &r, &g, &b, &a) >= 3 || sscanf(v, "rgb(%u, %u, %u)", &r, &g, &b) == 3) {
        c->r = (unsigned char)r, c->g = (unsigned char)g, c->b = (unsigned char)b;
        c->a = (unsigned char)(a <= 0 ? 0 : a >= 1 ? 255 : a * 255 + 0.5f);
        return 1;
    }
    unsigned x;
    if (sscanf(v, "#%6x", &x) == 1) {
        c->r = (unsigned char)(x >> 16), c->g = (unsigned char)(x >> 8), c->b = (unsigned char)x, c->a = 255;
        return 1;
    }
    return 0;
}

/* the page's "key=value;key=value" (a value may hold commas and spaces, never ';') */
static int parse(char *s, struct page_look *p)
{
    int got = 0;
    for (char *kv = strtok(s, ";"); kv; kv = strtok(NULL, ";")) {
        char *v = strchr(kv, '=');
        if (!v)
            continue;
        *v++ = 0;
        static const struct { const char *key; size_t at; } cs[] = {
            { "canvas", offsetof(struct page_look, canvas) },       { "text", offsetof(struct page_look, text) },
            { "face", offsetof(struct page_look, face) },           { "face-text", offsetof(struct page_look, face_text) },
            { "border", offsetof(struct page_look, border) },       { "field", offsetof(struct page_look, field) },
            { "field-text", offsetof(struct page_look, field_text) }, { "hi", offsetof(struct page_look, hi) },
            { "hi-text", offsetof(struct page_look, hi_text) },     { "gray", offsetof(struct page_look, gray) },
            { "accent", offsetof(struct page_look, accent) },       { "accent-text", offsetof(struct page_look, accent_text) },
        };
        for (size_t k = 0; k < sizeof(cs) / sizeof(cs[0]); k++)
            if (!strcmp(kv, cs[k].key) && colour(v, (struct theme_rgba *)((char *)p + cs[k].at)))
                got++;
        if (!strcmp(kv, "scheme"))
            p->dark = !strcmp(v, "dark");
        else if (!strcmp(kv, "family"))
            snprintf(p->family, sizeof(p->family), "%s", v);
        else if (!strcmp(kv, "px"))
            p->px = atof(v);
        if (!strcmp(kv, "accent"))
            p->have_accent = 1;
    }
    return got >= 10;                       /* all but the accent's two: else the browser's look is not known */
}

/* f thousandths of the way from a to b */
static struct theme_rgba mix(struct theme_rgba a, struct theme_rgba b, int f)
{
    struct theme_rgba c = {
        (unsigned char)((a.r * (1000 - f) + b.r * f + 500) / 1000),
        (unsigned char)((a.g * (1000 - f) + b.g * f + 500) / 1000),
        (unsigned char)((a.b * (1000 - f) + b.b * f + 500) / 1000), 255 };
    return c;
}

static int light(struct theme_rgba c)
{
    return c.r * 299 + c.g * 587 + c.b * 114 > 128 * 1000;
}

/* a colour seen on the ground g: a translucent one laid over it (the page gives none but a browser may) */
static struct theme_rgba on(struct theme_rgba c, struct theme_rgba g)
{
    return c.a == 255 ? c : mix(g, (struct theme_rgba){ c.r, c.g, c.b, 255 }, c.a * 1000 / 255);
}

void aes_native_theme(struct theme *t)
{
    static char buf[1024];
    struct page_look p;
    memset(&p, 0, sizeof(p));
    if (!axw_look_read(buf, sizeof(buf)) || !parse(buf, &p))
        return;                             /* ?look=gemx, or a page that measured nothing: GemX's theme */
    struct theme_rgba canvas = on(p.canvas, (struct theme_rgba){ 255, 255, 255, 255 }), text = on(p.text, canvas);
    struct theme_rgba face = on(p.face, canvas), field = on(p.field, canvas), border = on(p.border, canvas);
    struct theme_rgba accent = p.have_accent ? on(p.accent, canvas) : on(p.hi, canvas);
    struct theme_rgba accent_text = p.have_accent && p.accent_text.a ? on(p.accent_text, accent) :
                                    light(accent) ? (struct theme_rgba){ 0, 0, 0, 255 } : (struct theme_rgba){ 255, 255, 255, 255 };
    struct theme_rgba hi = on(p.hi, canvas), hi_text = on(p.hi_text, hi), gray = on(p.gray, canvas);
    int dark = p.dark;
    if (dark)                               /* (Chromium's dark ButtonBorder is white: its frames are softer than that) */
        border = mix(canvas, border, 450);
    /* the page's shades: a little of the text in the ground (dark: the ground lifted toward the text) */
    struct theme_rgba shade = mix(canvas, text, dark ? 80 : 45), line = mix(canvas, text, dark ? 300 : 220);
    struct theme_rgba raised = dark ? mix(canvas, text, 110) : canvas;      /* a menu, a bar over the page */

    t->color[TC_SCREEN] = shade;
    t->color[TC_DESKTOP] = shade;
    t->color[TC_DESKTOP_TEXT] = text;
    t->color[TC_SELECTION] = accent;        /* a menu's lit item, an open title */
    t->color[TC_SELECTION_TEXT] = accent_text;
    t->color[TC_BAR] = raised;
    t->color[TC_BAR_TEXT] = text;
    t->color[TC_BAR_RULE] = line;
    t->color[TC_MENU] = raised;
    t->color[TC_MENU_TEXT] = text;
    t->color[TC_MENU_DISABLED] = gray;
    t->color[TC_MENU_SEPARATOR] = line;
    t->color[TC_MENU_FRAME] = border;
    t->color[TC_SHADOW] = (struct theme_rgba){ 0, 0, 0, (unsigned char)(dark ? 160 : 60) };
    t->color[TC_TITLE_ACTIVE] = dark ? mix(canvas, text, 160) : mix(canvas, text, 70);
    t->color[TC_TITLE_INACTIVE] = raised;
    t->color[TC_TITLE_TEXT] = text;
    t->color[TC_TITLE_LINES] = line;
    t->color[TC_WINDOW] = field;
    t->color[TC_WINDOW_FRAME] = border;
    t->color[TC_DOCK] = raised;
    t->color[TC_DOCK_FRAME] = border;
    t->color[TC_DOCK_TILE] = face;
    t->color[TC_DOCK_TILE_FOCUS] = mix(face, accent, 250);
    t->color[TC_DOCK_MARK] = accent;
    t->color[TC_ACCENT] = accent;
    t->color[TC_CLICK] = accent;
    t->color[TC_PAPER] = canvas;            /* a page's form: the page */
    t->color[TC_INK] = text;
    t->color[TC_BUTTON] = face;
    t->color[TC_BUTTON_TEXT] = on(p.face_text, face);
    t->color[TC_BUTTON_FRAME] = border;
    t->color[TC_BUTTON_SELECTED] = mix(face, text, dark ? 180 : 90);       /* pressed */
    t->color[TC_BUTTON_SELECTED_TEXT] = on(p.face_text, face);
    t->color[TC_BUTTON_DEFAULT] = face;
    t->color[TC_BUTTON_DEFAULT_TEXT] = on(p.face_text, face);
    t->color[TC_BUTTON_DEFAULT_FRAME] = accent;
    t->color[TC_SELECTED] = accent;         /* a chosen radio's, a ticked box's: the form controls' accent */
    t->color[TC_SELECTED_TEXT] = accent_text;
    t->color[TC_SCROLL_TROUGH] = mix(canvas, text, dark ? 60 : 30);
    t->color[TC_SCROLL_BUTTON] = t->color[TC_SCROLL_TROUGH];
    t->color[TC_SCROLL_THUMB] = mix(canvas, text, dark ? 400 : 280);
    t->color[TC_SCROLL_LINE] = mix(canvas, text, dark ? 550 : 450);
    t->color[TC_DIALOG_FRAME] = border;
    t->color[TC_LIGHT] = dark ? mix(face, text, 200) : mix(face, (struct theme_rgba){ 255, 255, 255, 255 }, 700);
    t->color[TC_DARK] = border;
    t->color[TC_FM_SELECTION] = hi;
    t->color[TC_FM_SIDE] = shade;
    t->color[TC_FM_BAR] = raised;
    t->color[TC_FM_PLATE] = mix(canvas, accent, 150);
    t->color[TC_FM_LINE] = line;
    t->color[TC_FM_HEAD] = shade;
    t->color[TC_FM_DIM] = gray;
    (void)hi_text, (void)field;
    for (int k = 0; k < TC_COUNT; k++)
        t->paint[k].op = THEME_PAINT_VALUE, t->paint[k].a = t->color[k];
    t->accent = accent;
    snprintf(t->accent_name, sizeof(t->accent_name), "#%02x%02x%02x", accent.r, accent.g, accent.b);
    t->metric[TM_BOX_STYLE] = 0;
    t->metric[TM_WINDOW_STYLE] = 0;
    t->metric[TM_BEVEL] = 0;                /* the browser's controls are flat */
    t->metric[TM_BUTTON_RADIUS] = 3;
    t->metric[TM_TROUGH_PATTERN] = 0;
    t->metric[TM_DESKTOP_PATTERN] = 0;
    t->metric[TM_TITLE_LINES] = 0;

    /* the controls' font: its family where the page has it, its size the browser's (points at 96 dpi) */
    static const char *const page_fonts[] = { "Noto Sans", "Fira Code", "Unifont" };
    const char *fam = "Noto Sans";
    for (size_t k = 0; k < sizeof(page_fonts) / sizeof(page_fonts[0]); k++)
        if (!strcmp(p.family, page_fonts[k]))
            fam = page_fonts[k];
    snprintf(t->font[TF_UI].family, sizeof(t->font[TF_UI].family), "%s", fam);
    if (p.px >= 8 && p.px <= 48)
        t->font[TF_UI].points = (int)(p.px * 72 / 96 + 0.5);
    t->font[TF_UI].weight = 80;
    t->font[TF_UI].italic = 0;

    t->scheme = dark ? THEME_SCHEME_DARK : THEME_SCHEME_LIGHT;
    snprintf(t->name, sizeof(t->name), "web-%s", dark ? "dark" : "light");
    snprintf(t->label, sizeof(t->label), "The browser's (%s)", dark ? "dark" : "light");
    t->path[0] = 0;
}
