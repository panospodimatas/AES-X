/* AESXCL: TCodeEdit (axcode.h) -- Scintilla as a component.  This file is the same on every system: it drives
 * Scintilla by its messages; the window it lives in is the system's (ax_code_win.c: Windows; ax_code_ot.c: GemX,
 * where AESXCL draws it in the control and gives it the control's mouse and keys).
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <strings.h>
#include "ax_int.h"
#include "axcode.h"
#include "ax_code_int.h"
#include <Scintilla.h>
#include <SciLexer.h>
#include <Lexilla.h>

const int ax_code_unit = 1;

#define SC_RGB(r, g, b) ((intptr_t)((r) | (g) << 8 | (b) << 16))

struct codedata {
    void *nh;                       /* the native window (ax_code_win.c) */
    int lang;
    int pending;                    /* AXC_N_*: news not yet given to the program */
    short menu_x, menu_y;           /* AXC_N_CONTEXT's */
    int focused;                    /* the native window has the keys */
    char *text;                     /* ax_text's answer */
    AxCodeNotify notify;            /* Scintilla's notifications, as they came (ax_code_on_notify) */
    void *notify_data;
    struct { int code; intptr_t a, b; } q[32];
    int nq;
    char colors[260];               /* its scheme (B14a): a name or a path, "" the theme's */
    int bold, italic;               /* its font's (ax_set_font), every style's */
    int own_bars;                   /* the window's sliders not wanted (ax_code_set_window_bars) */
};

/* every TCodeEdit, for the news (AX_WM_NATIVE) */
static AxControl **g_all;
static int g_n, g_cap;

static struct codedata *cd(const AxControl *c)
{
    return c && c->kind == AX_CODEEDIT ? c->ud : NULL;
}

intptr_t ax_code_send(AxControl *c, unsigned msg, uintptr_t wp, intptr_t lp)
{
    struct codedata *d = cd(c);
    return d && d->nh ? axc_send(d->nh, msg, wp, lp) : 0;
}

#define S(m, w, l) ax_code_send(c, (m), (uintptr_t)(w), (intptr_t)(l))

/* ---- the look: the system's colours and its fixed-pitch font, the language's colours over them ---------- */

static const char C_KEYWORDS[] =
    "auto break case const continue default do else enum extern for goto if inline register restrict return "
    "sizeof static struct switch typedef union volatile while _Alignas _Alignof _Atomic _Generic _Noreturn "
    "_Static_assert _Thread_local alignas alignof bool constexpr false nullptr static_assert thread_local true "
    "typeof typeof_unqual";
static const char CPP_KEYWORDS[] =
    " and and_eq asm bitand bitor catch class compl concept consteval constinit const_cast co_await co_return "
    "co_yield decltype delete dynamic_cast explicit export friend mutable namespace new noexcept not not_eq "
    "operator or or_eq private protected public reinterpret_cast requires static_cast template this throw try "
    "typeid typename using virtual xor xor_eq override final __property __published __closure __fastcall";
static const char C_TYPES[] =
    "char double float int long short signed unsigned void size_t ssize_t ptrdiff_t intptr_t uintptr_t "
    "int8_t int16_t int32_t int64_t uint8_t uint16_t uint32_t uint64_t wchar_t char16_t char32_t char8_t FILE "
    "AxControl AxKind OBJECT TEDINFO GRECT EVNT";
static const char PASCAL_KEYWORDS[] =
    "absolute abstract and array as asm begin case class const constructor destructor dispinterface div do "
    "downto else end except exports file finalization finally for function goto if implementation in inherited "
    "initialization inline interface is label library mod nil not object of on operator or out packed private "
    "procedure program property protected public published raise record repeat resourcestring set shl shr "
    "string then threadvar to try type unit until uses var while with xor override virtual overload reintroduce "
    "default read write stored nodefault specialize generic";
static const char BASIC_KEYWORDS[] =
    "and as boolean byref byte byval call case const currency declare dim do double each else elseif end enum "
    "erase error exit explicit false for function get global gosub goto if implements in integer is let lib like "
    "long loop me mod new next not nothing object on option optional or paramarray preserve private property "
    "public redim resume return select set single static step stop string sub then to true type until variant "
    "wend while with xor";
static const char DFM_KEYWORDS[] = "object inherited inline end item true false";

static int g_bold, g_italic;         /* (the font's, while colours() styles) */

static void style(AxControl *c, int st, intptr_t fore, int bold, int italic)
{
    S(SCI_STYLESETFORE, st, fore);
    S(SCI_STYLESETBOLD, st, bold || g_bold);
    S(SCI_STYLESETITALIC, st, italic || g_italic);
}

static intptr_t bgr(uint32_t rgb)   /* 0xRRGGBB as Scintilla's 0x00BBGGRR */
{
    return (intptr_t)(((rgb & 0xFF) << 16) | (rgb & 0xFF00) | ((rgb >> 16) & 0xFF));
}

static int lum(intptr_t c)          /* Scintilla's colour's brightness, 0..255 */
{
    return (int)(((c & 255) * 299 + ((c >> 8) & 255) * 587 + ((c >> 16) & 255) * 114) / 1000);
}

static intptr_t mix(intptr_t a, intptr_t b, int pa)    /* a over b, pa of 100 */
{
    intptr_t r = 0;
    for (int s = 0; s < 24; s += 8)
        r |= ((((a >> s) & 255) * pa + ((b >> s) & 255) * (100 - pa)) / 100) << s;
    return r;
}

/* the scheme's colour for key, else dflt */
static intptr_t sch(const char *scheme, const char *key, intptr_t dflt)
{
    uint32_t v;
    return scheme && ax_colors_get(scheme, key, &v) ? bgr(v) : dflt;
}

/* the scheme in force: its own, else the theme's; NULL none (or one not found) */
static const char *scheme_of(const AxControl *c)
{
    const struct codedata *d = c->ud;
    const char *s = d->colors[0] ? d->colors : ax_colors_theme();
    return s && *s && ax_colors_exists(s) ? s : NULL;
}

/* its font, its colours and its language's styles (B14a: a scheme's, else the system's look; a dark ground the
 * dark syntax set) */
static void colours(AxControl *c)
{
    struct codedata *d = c->ud;
    struct axc_look lk;
    axc_look(&lk);
    const char *scheme = scheme_of(c);
    const char *fam;
    short pts = 0, sty = 0;
    if (c->own_font && ax_font_spec(c, &fam, &pts, &sty) && fam && *fam)
        lk.font = fam;
    if (c->own_font && c->font_size > 0)
        lk.size100 = c->font_size * 100;
    d->bold = c->own_font && (c->font_style & AX_FSBOLD);
    d->italic = c->own_font && (c->font_style & AX_FSITALIC);
    g_bold = d->bold, g_italic = d->italic;
    intptr_t fore = sch(scheme, "editor.ink", lk.fore), back = sch(scheme, "editor.ground", lk.back);
    int own_ground = scheme && ax_colors_get(scheme, "editor.ground", NULL);
    intptr_t sel_back = sch(scheme, "editor.selection", lk.sel_back);
    intptr_t sel_fore = scheme && ax_colors_get(scheme, "editor.selection", NULL) ?
                        (lum(sel_back) < 140 ? 0xFFFFFF : 0) : lk.sel_fore;
    intptr_t margin_back = sch(scheme, "editor.margin", own_ground ? back : lk.margin_back);
    intptr_t margin_fore = sch(scheme, "editor.margin-ink", own_ground ? mix(fore, back, 50) : lk.margin_fore);
    intptr_t line_back = sch(scheme, "editor.caretline", own_ground ? mix(sel_back, back, 12) : lk.line_back);
    intptr_t caret = sch(scheme, "editor.caret", fore);
    int dark = scheme && ax_colors_dark(scheme) ? 1 : lum(back) < 128;
    S(SCI_STYLESETFONT, STYLE_DEFAULT, lk.font);
    S(SCI_STYLESETSIZEFRACTIONAL, STYLE_DEFAULT, lk.size100);
    S(SCI_STYLESETBOLD, STYLE_DEFAULT, d->bold);
    S(SCI_STYLESETITALIC, STYLE_DEFAULT, d->italic);
    S(SCI_STYLESETFORE, STYLE_DEFAULT, fore);
    S(SCI_STYLESETBACK, STYLE_DEFAULT, back);
    S(SCI_STYLECLEARALL, 0, 0);
    S(SCI_STYLESETFORE, STYLE_LINENUMBER, margin_fore);
    S(SCI_STYLESETBACK, STYLE_LINENUMBER, margin_back);
    S(SCI_SETFOLDMARGINCOLOUR, 1, margin_back);
    S(SCI_SETFOLDMARGINHICOLOUR, 1, margin_back);
    S(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_BACK, sel_back | (intptr_t)0xFF000000);
    S(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_TEXT, sel_fore | (intptr_t)0xFF000000);
    S(SCI_SETELEMENTCOLOUR, SC_ELEMENT_SELECTION_INACTIVE_BACK,
      (scheme ? mix(sel_back, back, 50) : lk.margin_back) | (intptr_t)0xFF000000);
    S(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET, caret | (intptr_t)0xFF000000);
    S(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK, line_back | (intptr_t)0xFF000000);
    S(SCI_SETCARETLINEVISIBLEALWAYS, 1, 0);
    if (lk.high_contrast && !scheme)        /* the system's colours alone */
        return;
    /* the syntax's: the light set or the dark, then the scheme's own */
    intptr_t comment = dark ? SC_RGB(111, 154, 90) : SC_RGB(0, 128, 0),
             word = dark ? SC_RGB(106, 165, 224) : SC_RGB(0, 0, 220),
             str = dark ? SC_RGB(212, 149, 115) : SC_RGB(163, 21, 21),
             num = dark ? SC_RGB(184, 208, 160) : SC_RGB(9, 134, 88),
             pre = dark ? SC_RGB(197, 143, 208) : SC_RGB(128, 0, 128),
             type = dark ? SC_RGB(92, 194, 176) : SC_RGB(38, 127, 153);
    comment = sch(scheme, "syntax.comment", comment);
    word = sch(scheme, "syntax.keyword", word);
    str = sch(scheme, "syntax.string", str);
    num = sch(scheme, "syntax.number", num);
    pre = sch(scheme, "syntax.preprocessor", pre);
    type = sch(scheme, "syntax.type", type);
    intptr_t op = sch(scheme, "syntax.operator", fore), err = sch(scheme, "syntax.error", str);
    switch (d->lang) {
    case AX_LANG_C:
    case AX_LANG_CPP:
        style(c, SCE_C_COMMENT, comment, 0, 0);
        style(c, SCE_C_COMMENTLINE, comment, 0, 0);
        style(c, SCE_C_COMMENTDOC, comment, 0, 0);
        style(c, SCE_C_COMMENTLINEDOC, comment, 0, 0);
        style(c, SCE_C_COMMENTDOCKEYWORD, comment, 1, 0);
        style(c, SCE_C_NUMBER, num, 0, 0);
        style(c, SCE_C_WORD, word, 1, 0);
        style(c, SCE_C_WORD2, type, 0, 0);
        style(c, SCE_C_STRING, str, 0, 0);
        style(c, SCE_C_CHARACTER, str, 0, 0);
        style(c, SCE_C_STRINGEOL, err, 0, 1);
        style(c, SCE_C_PREPROCESSOR, pre, 0, 0);
        style(c, SCE_C_PREPROCESSORCOMMENT, comment, 0, 0);
        style(c, SCE_C_OPERATOR, op, 0, 0);
        /* inactive code (#if 0): greyed, as the system greys */
        for (int s = SCE_C_DEFAULT; s <= SCE_C_ESCAPESEQUENCE; s++)
            S(SCI_STYLESETFORE, s + 64, margin_fore);
        break;
    case AX_LANG_PASCAL:
    case AX_LANG_DFM:
        style(c, SCE_PAS_COMMENT, comment, 0, 0);
        style(c, SCE_PAS_COMMENT2, comment, 0, 0);
        style(c, SCE_PAS_COMMENTLINE, comment, 0, 0);
        style(c, SCE_PAS_PREPROCESSOR, pre, 0, 0);
        style(c, SCE_PAS_PREPROCESSOR2, pre, 0, 0);
        style(c, SCE_PAS_NUMBER, num, 0, 0);
        style(c, SCE_PAS_HEXNUMBER, num, 0, 0);
        style(c, SCE_PAS_WORD, word, 1, 0);
        style(c, SCE_PAS_STRING, str, 0, 0);
        style(c, SCE_PAS_STRINGEOL, err, 0, 1);
        style(c, SCE_PAS_CHARACTER, str, 0, 0);
        style(c, SCE_PAS_ASM, pre, 0, 0);
        style(c, SCE_PAS_OPERATOR, op, 0, 0);
        break;
    case AX_LANG_BASIC:
        style(c, SCE_B_COMMENT, comment, 0, 0);
        style(c, SCE_B_NUMBER, num, 0, 0);
        style(c, SCE_B_KEYWORD, word, 1, 0);
        style(c, SCE_B_STRING, str, 0, 0);
        style(c, SCE_B_STRINGEOL, err, 0, 1);
        style(c, SCE_B_PREPROCESSOR, pre, 0, 0);
        style(c, SCE_B_DATE, num, 0, 0);
        style(c, SCE_B_OPERATOR, op, 0, 0);
        break;
    }
}

static void margins(AxControl *c)
{
    S(SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    intptr_t w = S(SCI_TEXTWIDTH, STYLE_LINENUMBER, "_99999");
    S(SCI_SETMARGINWIDTHN, 0, w);
    S(SCI_SETMARGINTYPEN, 1, SC_MARGIN_SYMBOL);
    S(SCI_SETMARGINWIDTHN, 1, 16);
    S(SCI_SETMARGINMASKN, 1, (1 << AX_MARK_ERROR) | (1 << AX_MARK_WARNING) | (1 << AX_MARK_HERE));
    S(SCI_MARKERDEFINE, AX_MARK_ERROR, SC_MARK_CIRCLE);
    const char *scheme = scheme_of(c);
    S(SCI_MARKERSETFORE, AX_MARK_ERROR, sch(scheme, "syntax.error", SC_RGB(160, 0, 0)));
    S(SCI_MARKERSETBACK, AX_MARK_ERROR, sch(scheme, "syntax.error", SC_RGB(230, 40, 40)));
    S(SCI_MARKERDEFINE, AX_MARK_WARNING, SC_MARK_CIRCLE);
    S(SCI_MARKERSETFORE, AX_MARK_WARNING, SC_RGB(150, 110, 0));
    S(SCI_MARKERSETBACK, AX_MARK_WARNING, SC_RGB(250, 200, 40));
    S(SCI_MARKERDEFINE, AX_MARK_HERE, SC_MARK_SHORTARROW);
    S(SCI_MARKERSETFORE, AX_MARK_HERE, SC_RGB(0, 0, 0));
    S(SCI_MARKERSETBACK, AX_MARK_HERE, SC_RGB(255, 220, 0));
}

static void lexer(AxControl *c)
{
    struct codedata *d = c->ud;
    const char *name = NULL;
    switch (d->lang) {
    case AX_LANG_C:
    case AX_LANG_CPP:
        name = "cpp";
        break;
    case AX_LANG_PASCAL:
    case AX_LANG_DFM:
        name = "pascal";
        break;
    case AX_LANG_BASIC:
        name = "vb";
        break;
    }
    S(SCI_SETILEXER, 0, name ? (intptr_t)CreateLexer(name) : 0);
    switch (d->lang) {
    case AX_LANG_C:
        S(SCI_SETKEYWORDS, 0, C_KEYWORDS);
        S(SCI_SETKEYWORDS, 1, C_TYPES);
        break;
    case AX_LANG_CPP: {
        size_t n = strlen(C_KEYWORDS) + strlen(CPP_KEYWORDS) + 1;
        char *k = malloc(n);
        snprintf(k, n, "%s%s", C_KEYWORDS, CPP_KEYWORDS);
        S(SCI_SETKEYWORDS, 0, k);
        free(k);
        S(SCI_SETKEYWORDS, 1, C_TYPES);
        break;
    }
    case AX_LANG_PASCAL:
        S(SCI_SETKEYWORDS, 0, PASCAL_KEYWORDS);
        break;
    case AX_LANG_DFM:
        S(SCI_SETKEYWORDS, 0, DFM_KEYWORDS);
        break;
    case AX_LANG_BASIC:
        S(SCI_SETKEYWORDS, 0, BASIC_KEYWORDS);
        break;
    }
    if (name) {
        S(SCI_SETPROPERTY, "lexer.cpp.track.preprocessor", "1");
        S(SCI_SETPROPERTY, "styling.within.preprocessor", "0");
        S(SCI_SETPROPERTY, "fold", "1");
    }
    colours(c);
    S(SCI_COLOURISE, 0, -1);
}

/* Scintilla's settings once its window is there */
static void setup(AxControl *c)
{
    S(SCI_SETCODEPAGE, SC_CP_UTF8, 0);
    S(SCI_SETTABWIDTH, 4, 0);
    S(SCI_SETINDENT, 4, 0);
    S(SCI_SETUSETABS, 0, 0);
    S(SCI_SETTABINDENTS, 1, 0);
    S(SCI_SETBACKSPACEUNINDENTS, 1, 0);
    S(SCI_SETSCROLLWIDTHTRACKING, 1, 0);
    S(SCI_SETSCROLLWIDTH, 1, 0);
    S(SCI_SETMODEVENTMASK, SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT, 0);
    S(SCI_SETMOUSEDWELLTIME, 500, 0);
    lexer(c);
    margins(c);
}

/* ---- the component ------------------------------------------------------------------------------------- */

static void code_init(AxControl *c)
{
    struct codedata *d = calloc(1, sizeof(*d));
    c->ud = d;
    c->tab_stop = 1;
    c->width = 320, c->height = 200;
    d->nh = axc_create(c, c->width, c->height);
    if (d->nh)
        setup(c);
    if (g_n == g_cap) {
        g_cap = g_cap ? g_cap * 2 : 8;
        g_all = realloc(g_all, (size_t)g_cap * sizeof(*g_all));
    }
    g_all[g_n++] = c;
}

static void code_fini(AxControl *c)
{
    struct codedata *d = c->ud;
    for (int i = 0; i < g_n; i++)
        if (g_all[i] == c) {
            g_all[i] = g_all[--g_n];
            break;
        }
    if (!d)
        return;
    if (d->nh)
        axc_destroy(d->nh);
    free(d->text);
    free(d);
    c->ud = NULL;
}

/* the AES draws the field's frame; the native window covers its inside (or the system's side draws it there) */
static void code_draw(AxControl *c, short x, short y, short w, short h)
{
    int st = (ax_has_keys(c) ? AXS_FOCUSED : 0) | (ax_effectively_enabled(c) ? 0 : AXS_DISABLED);
    ax_part(AXP_FIELD, st, x, y, w, h);
    struct codedata *d = c->ud;
    if (d && d->nh && w > 2 && h > 2)
        axc_draw(d->nh, (short)(x + 1), (short)(y + 1), (short)(w - 2), (short)(h - 2));
}

static void code_mouse(AxControl *c, int ev, int x, int y, int clicks, int ks)
{
    struct codedata *d = c->ud;
    if (d && d->nh)
        axc_mouse(d->nh, ev, x - 1, y - 1, clicks, ks);
}

static void code_wheel(AxControl *c, int lines, int ks)
{
    struct codedata *d = c->ud;
    if (d && d->nh)
        axc_wheel(d->nh, lines, ks);
}

static void code_sync(AxControl *c, int shown, short x, short y)
{
    struct codedata *d = c->ud;
    if (!d || !d->nh)
        return;
    S(SCI_USEPOPUP, c->popup ? SC_POPUP_NEVER : SC_POPUP_ALL, 0);   /* (Scintilla's own menu, Windows; else the program's) */
    axc_place(d->nh, shown < 0 ? 0 : axw_real(c->form->f->whandle), shown > 0, (short)(x + 1), (short)(y + 1),
              (short)(c->width - 2), (short)(c->height - 2));
#ifdef _WIN32
    if (shown > 0) {                        /* (A13 V7: in an MDI child, the part no other child is over) */
        short part[32][4];
        GRECT r[32];
        int n = ax_mdi_shows(c, x + 1, y + 1, c->width - 2, c->height - 2, r, 32);
        for (int i = 0; i < n; i++)
            part[i][0] = r[i].g_x, part[i][1] = r[i].g_y, part[i][2] = r[i].g_w, part[i][3] = r[i].g_h;
        axc_clip(d->nh, (const short (*)[4])part, n);
    }
#endif
    /* the form's focus given before the window showed (a page just opened): the keys go to it now, when its form
     * is the top window */
    short top = 0, d1, d2, d3;
    if (shown > 0 && ax_has_keys(c) && !d->focused) {
        wind_get(0, WF_TOP, &top, &d1, &d2, &d3);
        if (top == c->form->f->whandle)
            axc_focus(d->nh, 1);
    }
}

static void code_focus(AxControl *c, int on)
{
    struct codedata *d = c->ud;
    if (d && d->nh)
        axc_focus(d->nh, on);
}

/* a key that came to the AES while the editor is the form's focus (the keys went to the AES window): the editor
 * takes the keys again; this one it has not seen */
static int code_key(AxControl *c, uint16_t key, int ks, uint32_t ch)
{
    struct codedata *d = c->ud;
    int r = d && d->nh ? axc_key(d->nh, key, ks, ch) : -1;
    if (r >= 0)                             /* the editor AESXCL draws: it said */
        return r;
    if (d && d->nh)
        axc_focus(d->nh, 1);
    return !(ks & (AX_SSCTRL | AX_SSALT)) && (key >> 8) != 0x01 && (key >> 8) != 0x0F;
}

/* the line ends new lines get: the text's first, else the system's */
static int eol_of(const char *t)
{
    const char *nl = strchr(t, '\n');
    return nl ? (nl > t && nl[-1] == '\r' ? SC_EOL_CRLF : SC_EOL_LF) : axc_eol();
}

static void code_set_text(AxControl *c, const char *s)
{
    S(SCI_SETEOLMODE, eol_of(s ? s : ""), 0);
    intptr_t ro = S(SCI_GETREADONLY, 0, 0);
    S(SCI_SETREADONLY, 0, 0);               /* (read only for the user, not for the program) */
    S(SCI_SETTEXT, 0, s);
    S(SCI_EMPTYUNDOBUFFER, 0, 0);
    S(SCI_SETSAVEPOINT, 0, 0);
    S(SCI_GOTOPOS, 0, 0);
    S(SCI_SETREADONLY, ro, 0);
}

/* ---- the edit fields' functions on it (ax_extra_edit) ---- */

static void sel_get(AxControl *c, int *start, int *len)
{
    intptr_t a = S(SCI_GETSELECTIONSTART, 0, 0), b = S(SCI_GETSELECTIONEND, 0, 0);
    *start = (int)S(SCI_COUNTCHARACTERS, 0, a);
    *len = (int)S(SCI_COUNTCHARACTERS, a, b);
}

/* the place COUNT characters after FROM (its end when there are not as many) */
static intptr_t after(AxControl *c, intptr_t from, int count)
{
    intptr_t p = count > 0 ? S(SCI_POSITIONRELATIVE, from, count) : from;
    return p || !count ? p : S(SCI_GETLENGTH, 0, 0);
}

static void sel_set(AxControl *c, int start, int len)
{
    intptr_t a = after(c, 0, start);
    S(SCI_SETSEL, a, after(c, a, len));
}

static char *sel_str(AxControl *c)
{
    intptr_t n = S(SCI_GETSELTEXT, 0, 0);
    char *s = calloc((size_t)n + 2, 1);
    if (s)
        S(SCI_GETSELTEXT, 0, s);
    return s;
}

static void sel_insert(AxControl *c, const char *s)
{
    intptr_t ro = S(SCI_GETREADONLY, 0, 0);
    S(SCI_SETREADONLY, 0, 0);
    S(SCI_REPLACESEL, 0, s);
    S(SCI_SETREADONLY, ro, 0);
}

static void caret_at(AxControl *c, int set, int *x, int *y)
{
    if (set) {
        intptr_t n = S(SCI_GETLINECOUNT, 0, 0), l = *y < 0 ? 0 : *y < n ? *y : n - 1;
        intptr_t a = S(SCI_POSITIONFROMLINE, l, 0), e = S(SCI_GETLINEENDPOSITION, l, 0);
        intptr_t p = after(c, a, *x < 0 ? 0 : *x);
        S(SCI_GOTOPOS, p < e ? p : e, 0);
        return;
    }
    intptr_t p = S(SCI_GETCURRENTPOS, 0, 0), l = S(SCI_LINEFROMPOSITION, p, 0);
    *y = (int)l;
    *x = (int)S(SCI_COUNTCHARACTERS, S(SCI_POSITIONFROMLINE, l, 0), p);
}

static int edit_do(AxControl *c, int what, int arg)
{
    static const unsigned msg[] = { SCI_COPY, SCI_CUT, SCI_PASTE, SCI_SELECTALL, SCI_UNDO, SCI_CANUNDO, SCI_EMPTYUNDOBUFFER,
                                    SCI_SETREADONLY };
    int could = what != AXE_UNDO || S(SCI_CANUNDO, 0, 0);
    intptr_t r = S(msg[what], arg, 0);
    return what == AXE_UNDO ? could : (int)r;
}

static int code_prop(AxControl *c, const char *name, const char *value, char *out, size_t room);
static const struct ax_edit_ops code_ops = { sel_get, sel_set, sel_str, sel_insert, caret_at, edit_do, code_prop };

static const char *code_get_text(AxControl *c)
{
    struct codedata *d = c->ud;
    intptr_t n = S(SCI_GETLENGTH, 0, 0);
    free(d->text);
    d->text = malloc((size_t)n + 1);
    d->text[0] = 0;
    S(SCI_GETTEXT, n + 1, d->text);
    return d->text;
}

/* its font or colours changed (B14a): styled again, the text coloured again, drawn again */
static int is_true(const char *s)
{
    return !strcasecmp(s, "true") || !strcmp(s, "1") || !strcmp(s, "-1");
}

/* Language by the unit CodeEdit's names or its number, ColorScheme, TabWidth, UseTabs, WindowBars */
static int code_prop(AxControl *c, const char *name, const char *value, char *out, size_t room)
{
    static const char *const langs[] = { "lgText", "lgC", "lgCPP", "lgPascal", "lgBasic", "lgForm" };   /* (AX_LANG_'s order) */
    const int n = (int)(sizeof(langs) / sizeof(langs[0]));
    if (!strcasecmp(name, "Language")) {
        if (!value) {
            int l = ax_code_language(c);
            snprintf(out, room, "%s", langs[l >= 0 && l < n ? l : 0]);
            return 1;
        }
        int l = atoi(value);
        for (int i = 0; i < n; i++)
            if (!strcasecmp(value, langs[i]))
                l = i;
        ax_code_set_language(c, l >= 0 && l < n ? l : 0);
    } else if (!strcasecmp(name, "ColorScheme")) {
        if (value)
            ax_code_set_colors(c, value);
        else
            snprintf(out, room, "%s", ax_code_colors(c));
    } else if (!strcasecmp(name, "WindowBars")) {
        if (value)
            ax_code_set_window_bars(c, is_true(value));
        else
            snprintf(out, room, "%s", ax_code_window_bars(c) ? "True" : "False");
    } else if (!strcasecmp(name, "UseTabs")) {
        if (value)
            S(SCI_SETUSETABS, is_true(value), 0);
        else
            snprintf(out, room, "%s", S(SCI_GETUSETABS, 0, 0) ? "True" : "False");
    } else if (!strcasecmp(name, "TabWidth")) {
        int w = value ? atoi(value) : 0;
        if (value)
            S(SCI_SETTABWIDTH, w > 0 ? w : 1, 0), S(SCI_SETINDENT, w > 0 ? w : 1, 0);
        else
            snprintf(out, room, "%d", (int)S(SCI_GETTABWIDTH, 0, 0));
    } else
        return 0;
    return 1;
}

static void restyle(AxControl *c)
{
    struct codedata *d = cd(c);
    if (!d || !d->nh)
        return;
    colours(c);
    margins(c);
    S(SCI_COLOURISE, 0, -1);
    ax_invalidate(c);
}

static void code_font(AxControl *c)
{
    restyle(c);
}

static void theme_changed(void)
{
    for (int i = 0; i < g_n; i++)
        restyle(g_all[i]);
}

static const struct ax_class code_class = {
    code_init, code_fini, code_draw, code_mouse, code_key, code_wheel, code_focus, 1,
    code_set_text, code_get_text, code_sync, code_font
};

/* the native window's news, from the system's side (ax_code_win.c): kept, and the program told by a message */
void axc_news(AxControl *c, int what)
{
    struct codedata *d = cd(c);
    if (!d)
        return;
    if (what & AXC_N_FOCUSOUT)
        d->focused = 0;
    int was = d->pending;
    if (!c->form->f->whandle)
        return;                             /* the program's own setting up, before its form shows: no news */
    d->pending |= what;
    if (!was)
        axc_post(c->form->f->whandle);
}

/* a notification of Scintilla's: kept, given to the program after (not inside Scintilla's own call) */
void axc_notify(AxControl *c, int code, intptr_t a, intptr_t b)
{
    struct codedata *d = cd(c);
    if (!d || !d->notify || !c->form->f->whandle)
        return;
    if (d->nq < 32) {
        d->q[d->nq].code = code, d->q[d->nq].a = a, d->q[d->nq].b = b;
        d->nq++;
    }
    axc_news(c, AXC_N_NOTIFY);
}

void axc_context(AxControl *c, int x, int y)
{
    struct codedata *d = cd(c);
    if (!d)
        return;
    d->menu_x = (short)x, d->menu_y = (short)y;
    axc_news(c, AXC_N_CONTEXT);
}

void ax_code_on_notify(AxControl *c, AxCodeNotify fn, void *data)
{
    struct codedata *d = cd(c);
    if (d)
        d->notify = fn, d->notify_data = data;
}

static void native_msg(short *m)
{
    (void)m;
    for (int i = 0; i < g_n; i++) {
        AxControl *c = g_all[i];
        struct codedata *d = c->ud;
        int p = d->pending;
        if (!p)
            continue;
        d->pending = 0;
        if ((p & AXC_N_FOCUSIN) && !d->focused) {
            d->focused = 1;
            if (c->form->f->active != c && ax_can_focus(c))
                ax_focus_to(c->form, c, 0);  /* clicked into: the form's focus */
        }
        if (p & AXC_N_CHANGED)
            ax_fire(c, EV_CHANGE);
        if (p & (AXC_N_STATUS | AXC_N_CHANGED))
            ax_fire(c, EV_STATUS);
        if ((p & AXC_N_NOTIFY) && d->notify) {
            int n = d->nq;
            d->nq = 0;
            for (int k = 0; k < n && i < g_n && g_all[i] == c; k++)   /* (the handler may free it) */
                d->notify(c, d->q[k].code, d->q[k].a, d->q[k].b, d->notify_data);
        }
        if ((p & AXC_N_CONTEXT) && i < g_n && g_all[i] == c)
            ax_context_menu(c, d->menu_x, d->menu_y);
    }
}

void axc_deliver(void)
{
    native_msg(NULL);
}

__attribute__((constructor)) static void code_register(void)
{
    ax_extra_class[AX_CODEEDIT - AX_EXTRA_FIRST] = &code_class;
    ax_extra_edit = &code_ops;
    ax_native_msg = native_msg;
    ax_theme_hook = theme_changed;
}

/* ---- the API ------------------------------------------------------------------------------------------- */

void ax_on_status_change(AxControl *c, AxNotifyEvent fn, void *data)
{
    ax_set_ev(c, EV_STATUS, (void (*)(void))fn, data);
}

void ax_code_set_language(AxControl *c, int lang)
{
    struct codedata *d = cd(c);
    if (!d)
        return;
    d->lang = lang;
    if (d->nh)
        lexer(c);
}

int ax_code_set_colors(AxControl *c, const char *scheme)
{
    struct codedata *d = cd(c);
    if (!d)
        return 0;
    snprintf(d->colors, sizeof(d->colors), "%s", scheme ? scheme : "");
    restyle(c);
    return !scheme || !*scheme || ax_colors_exists(scheme);
}

const char *ax_code_colors(const AxControl *c)
{
    struct codedata *d = cd(c);
    return d ? d->colors : "";
}

void ax_code_set_window_bars(AxControl *c, int on)
{
    struct codedata *d = cd(c);
    if (!d)
        return;
    d->own_bars = !on;
    if (d->nh)
        axc_window_bars(d->nh, on);
}

int ax_code_window_bars(const AxControl *c)
{
    struct codedata *d = cd(c);
    return d && !d->own_bars;
}

int ax_code_language(const AxControl *c)
{
    struct codedata *d = cd(c);
    return d ? d->lang : AX_LANG_TEXT;
}

static int ext_is(const char *e, const char *list)
{
    size_t n = strlen(e);
    for (const char *p = list; *p;) {
        const char *q = strchr(p, ' ');
        size_t k = q ? (size_t)(q - p) : strlen(p);
        if (k == n) {
            size_t i = 0;
            while (i < n && tolower((unsigned char)e[i]) == p[i])
                i++;
            if (i == n)
                return 1;
        }
        if (!q)
            break;
        p = q + 1;
    }
    return 0;
}

int ax_code_language_of(const char *path)
{
    const char *dot = path ? strrchr(path, '.') : NULL;
    const char *sl = path ? strpbrk(path, "/\\") : NULL;
    if (!dot || (sl && strrchr(path, '/') > dot) || (sl && strrchr(path, '\\') > dot))
        return AX_LANG_TEXT;
    dot++;
    if (ext_is(dot, "c h"))
        return AX_LANG_C;
    if (ext_is(dot, "cpp cxx cc hpp hxx hh"))
        return AX_LANG_CPP;
    if (ext_is(dot, "pas pp dpr lpr inc"))
        return AX_LANG_PASCAL;
    if (ext_is(dot, "bas frm cls"))
        return AX_LANG_BASIC;
    if (ext_is(dot, "dfm"))
        return AX_LANG_DFM;
    return AX_LANG_TEXT;
}

int ax_code_load_file(AxControl *c, const char *path)
{
    if (!cd(c))
        return -1;
    FILE *f = fopen(path, "rb");
    if (!f)
        return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *t = malloc((size_t)(n < 0 ? 0 : n) + 1);
    size_t got = fread(t, 1, (size_t)(n < 0 ? 0 : n), f);
    fclose(f);
    t[got] = 0;
    ax_code_set_language(c, ax_code_language_of(path));
    S(SCI_SETEOLMODE, eol_of(t), 0);
    S(SCI_SETREADONLY, 0, 0);
    S(SCI_CLEARALL, 0, 0);
    S(SCI_APPENDTEXT, got, t);
    S(SCI_SETREADONLY, c->read_only, 0);
    S(SCI_EMPTYUNDOBUFFER, 0, 0);
    S(SCI_SETSAVEPOINT, 0, 0);
    S(SCI_GOTOPOS, 0, 0);
    free(t);
    return 0;
}

int ax_code_save_file(AxControl *c, const char *path)
{
    if (!cd(c))
        return -1;
    const char *t = code_get_text(c);
    FILE *f = fopen(path, "wb");
    if (!f)
        return -1;
    size_t n = strlen(t);
    int ok = fwrite(t, 1, n, f) == n;
    ok &= fclose(f) == 0;
    if (!ok)
        return -1;
    S(SCI_SETSAVEPOINT, 0, 0);
    return 0;
}

int ax_code_modified(const AxControl *c) { return (int)ax_code_send((AxControl *)c, SCI_GETMODIFY, 0, 0); }
void ax_code_set_unmodified(AxControl *c) { S(SCI_SETSAVEPOINT, 0, 0); }
void ax_code_set_read_only(AxControl *c, int on) { ax_set_read_only(c, on); }
int ax_code_can_undo(const AxControl *c) { return (int)ax_code_send((AxControl *)c, SCI_CANUNDO, 0, 0); }
int ax_code_can_redo(const AxControl *c) { return (int)ax_code_send((AxControl *)c, SCI_CANREDO, 0, 0); }
void ax_code_undo(AxControl *c) { S(SCI_UNDO, 0, 0); }
void ax_code_redo(AxControl *c) { S(SCI_REDO, 0, 0); }
void ax_code_empty_undo(AxControl *c) { S(SCI_EMPTYUNDOBUFFER, 0, 0); }
void ax_code_cut(AxControl *c) { S(SCI_CUT, 0, 0); }
void ax_code_copy(AxControl *c) { S(SCI_COPY, 0, 0); }
void ax_code_paste(AxControl *c) { S(SCI_PASTE, 0, 0); }
void ax_code_select_all(AxControl *c) { S(SCI_SELECTALL, 0, 0); }

int ax_code_line(const AxControl *c)
{
    AxControl *k = (AxControl *)c;
    return (int)ax_code_send(k, SCI_LINEFROMPOSITION, (uintptr_t)ax_code_send(k, SCI_GETCURRENTPOS, 0, 0), 0) + 1;
}

int ax_code_column(const AxControl *c)
{
    AxControl *k = (AxControl *)c;
    return (int)ax_code_send(k, SCI_GETCOLUMN, (uintptr_t)ax_code_send(k, SCI_GETCURRENTPOS, 0, 0), 0) + 1;
}

int ax_code_line_count(const AxControl *c) { return (int)ax_code_send((AxControl *)c, SCI_GETLINECOUNT, 0, 0); }

void ax_code_goto(AxControl *c, int line, int column)
{
    if (line < 1)
        line = 1;
    intptr_t pos = S(SCI_FINDCOLUMN, line - 1, column > 0 ? column - 1 : 0);
    S(SCI_ENSUREVISIBLEENFORCEPOLICY, line - 1, 0);
    S(SCI_SETYCARETPOLICY, CARET_SLOP | CARET_STRICT | CARET_EVEN, 5);
    S(SCI_GOTOPOS, pos, 0);
    S(SCI_SETYCARETPOLICY, CARET_EVEN, 0);
}

int ax_code_find(AxControl *c, const char *what, int flags)
{
    if (!what || !*what)
        return 0;
    int sf = (flags & AX_FIND_CASE ? SCFIND_MATCHCASE : 0) | (flags & AX_FIND_WORD ? SCFIND_WHOLEWORD : 0);
    intptr_t len = S(SCI_GETLENGTH, 0, 0);
    int back = (flags & AX_FIND_BACK) != 0;
    intptr_t from = back ? S(SCI_GETSELECTIONSTART, 0, 0) : S(SCI_GETSELECTIONEND, 0, 0);
    S(SCI_SETSEARCHFLAGS, sf, 0);
    for (int round = 0; round < 2; round++) {
        S(SCI_SETTARGETSTART, from, 0);
        S(SCI_SETTARGETEND, back ? 0 : len, 0);
        intptr_t at = S(SCI_SEARCHINTARGET, strlen(what), what);
        if (at >= 0) {
            intptr_t end = S(SCI_GETTARGETEND, 0, 0);
            S(SCI_ENSUREVISIBLEENFORCEPOLICY, S(SCI_LINEFROMPOSITION, at, 0), 0);
            S(SCI_SETSEL, at, end);
            S(SCI_SCROLLCARET, 0, 0);
            return 1;
        }
        if (!(flags & AX_FIND_WRAP))
            break;
        from = back ? len : 0;
    }
    return 0;
}

int ax_code_replace_all(AxControl *c, const char *what, const char *with, int flags)
{
    if (!what || !*what)
        return 0;
    int sf = (flags & AX_FIND_CASE ? SCFIND_MATCHCASE : 0) | (flags & AX_FIND_WORD ? SCFIND_WHOLEWORD : 0);
    size_t wn = strlen(what), rn = with ? strlen(with) : 0;
    int n = 0;
    S(SCI_SETSEARCHFLAGS, sf, 0);
    S(SCI_BEGINUNDOACTION, 0, 0);
    intptr_t from = 0;
    for (;;) {
        S(SCI_SETTARGETSTART, from, 0);
        S(SCI_SETTARGETEND, S(SCI_GETLENGTH, 0, 0), 0);
        if (S(SCI_SEARCHINTARGET, wn, what) < 0)
            break;
        S(SCI_REPLACETARGET, rn, with ? with : "");
        from = S(SCI_GETTARGETEND, 0, 0);
        n++;
    }
    S(SCI_ENDUNDOACTION, 0, 0);
    return n;
}

void ax_code_mark(AxControl *c, int line, int kind)
{
    if (line <= 0)
        S(SCI_MARKERDELETEALL, kind, 0);
    else
        S(SCI_MARKERADD, line - 1, kind);
}
