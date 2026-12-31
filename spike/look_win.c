/* AESXCL (A2): the AES in Windows's current look.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * The user (2026-12-02): every platform's own current theme.  On Windows that is two things:
 *  - the theme the AES draws with (GemX's struct theme: its colours, its fonts) made from Windows's: the system
 *    colours (GetSysColor), the accent (DWM's colourisation), the UI font (the message font, Segoe UI 9pt) and
 *    Consolas for the monospace one; aes_native_theme() is called by look() (lib/aes/look.c, patched);
 *  - the standard objects drawn by Windows's visual styles (UxTheme): a push button, a check box, a radio
 *    button, a group's frame (MagiC's styled G_BUTTONs) and an edit field's border.  objc.c's draw_one asks
 *    aes_native_draw() first (patched); 0 leaves the object to the AES's own drawing in the theme above.
 * The drawing goes into the shell's framebuffer (aesw_dc(), a DIB section) through the AES's clip, and the
 * pixels are marked for the windows' copier (vdi_mark).
 *
 * Which object has the keyboard's focus, and which is under the mouse (hot), the AES does not know: AESXCL
 * says so (aesw_look_focus, aesw_look_hot) and the object is drawn so. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <uxtheme.h>
#include <vsstyle.h>
#include <vssym32.h>
#include <dwmapi.h>
#include <stdio.h>
#include <string.h>
#include "theme.h"
#include "aesx/aes_obfont.h"

/* GEM's numbers (aes.h is not included beside windows.h) */
#define G_BUTTON        26
#define OF_DEFAULT      0x0002
#define OF_RBUTTON      0x0010
#define OS_SELECTED     0x0001
#define OS_CROSSED      0x0002
#define OS_DISABLED     0x0008
#define OS_WHITEBAK     0x0040

extern void *aesw_dc(void);
extern void aes_objc_clip(short *x, short *y, short *w, short *h);
extern void ax_clip_get(short *x, short *y, short *w, short *h);
extern void vdi_mark(int x1, int y1, int x2, int y2);
extern int look_in(void);                   /* LOOK_OBJECTS (0): a program's objects, not the menus */

static HTHEME th_button, th_edit;
static HFONT ui_font;
static int ui_height;                       /* the UI font's line, pixels */
static int tried;
static void *focus_tree, *hot_tree;
static short focus_obj = -1, hot_obj = -1;

/* ---- the theme from Windows's settings ----------------------------------------------------------------------- */

static struct theme_rgba rgba(COLORREF c)
{
    struct theme_rgba r = { GetRValue(c), GetGValue(c), GetBValue(c), 255 };
    return r;
}

static struct theme_rgba sys(int index)
{
    return rgba(GetSysColor(index));
}

static COLORREF accent_colour(void)
{
    DWORD c = 0;
    BOOL opaque = FALSE;
    if (SUCCEEDED(DwmGetColorizationColor(&c, &opaque)))
        return RGB((c >> 16) & 255, (c >> 8) & 255, c & 255);      /* 0xAARRGGBB */
    return GetSysColor(COLOR_HIGHLIGHT);
}

static void ui_font_spec(struct theme_font_spec *f, LOGFONTW *out)
{
    NONCLIENTMETRICSW ncm;
    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    LOGFONTW lf = ncm.lfMessageFont;
    if (!lf.lfFaceName[0])
        wcscpy(lf.lfFaceName, L"Segoe UI"), lf.lfHeight = -12;
    if (out)
        *out = lf;
    if (!f)
        return;
    WideCharToMultiByte(CP_UTF8, 0, lf.lfFaceName, -1, f->family, sizeof(f->family), NULL, NULL);
    int px = lf.lfHeight < 0 ? -lf.lfHeight : lf.lfHeight ? lf.lfHeight : 12;
    f->points = (px * 72 + 48) / 96;        /* the VDI's rule: points at 96 dpi; 12 px = 9 pt */
    f->weight = lf.lfWeight >= FW_BOLD ? 200 : 80;
    f->italic = lf.lfItalic != 0;
}

void aes_native_theme(struct theme *t)
{
    struct theme_rgba face = sys(COLOR_BTNFACE), text = sys(COLOR_BTNTEXT), shadow = sys(COLOR_BTNSHADOW);
    struct theme_rgba accent = rgba(accent_colour());
    t->color[TC_PAPER] = face;
    t->color[TC_INK] = text;
    t->color[TC_WINDOW] = sys(COLOR_WINDOW);
    t->color[TC_BUTTON] = face;
    t->color[TC_BUTTON_TEXT] = text;
    t->color[TC_BUTTON_FRAME] = shadow;
    t->color[TC_BUTTON_SELECTED] = sys(COLOR_3DLIGHT);
    t->color[TC_BUTTON_SELECTED_TEXT] = text;
    t->color[TC_BUTTON_DEFAULT] = face;
    t->color[TC_BUTTON_DEFAULT_TEXT] = text;
    t->color[TC_BUTTON_DEFAULT_FRAME] = accent;
    t->color[TC_SELECTED] = sys(COLOR_HIGHLIGHT);
    t->color[TC_SELECTED_TEXT] = sys(COLOR_HIGHLIGHTTEXT);
    t->color[TC_SELECTION] = sys(COLOR_HIGHLIGHT);
    t->color[TC_SELECTION_TEXT] = sys(COLOR_HIGHLIGHTTEXT);
    t->color[TC_MENU] = sys(COLOR_MENU);
    t->color[TC_MENU_TEXT] = sys(COLOR_MENUTEXT);
    t->color[TC_MENU_DISABLED] = sys(COLOR_GRAYTEXT);
    t->color[TC_MENU_SEPARATOR] = shadow;
    t->color[TC_MENU_FRAME] = shadow;
    t->color[TC_SCROLL_TROUGH] = sys(COLOR_SCROLLBAR);
    t->color[TC_SCROLL_BUTTON] = face;
    t->color[TC_SCROLL_THUMB] = shadow;
    t->color[TC_SCROLL_LINE] = shadow;
    t->color[TC_DIALOG_FRAME] = sys(COLOR_WINDOWFRAME);
    t->color[TC_LIGHT] = sys(COLOR_BTNHIGHLIGHT);
    t->color[TC_DARK] = shadow;
    t->color[TC_ACCENT] = accent;
    t->color[TC_CLICK] = accent;
    t->color[TC_DESKTOP] = sys(COLOR_DESKTOP);
    t->color[TC_SCREEN] = sys(COLOR_DESKTOP);
    t->color[TC_WINDOW_FRAME] = sys(COLOR_ACTIVEBORDER);
    t->accent = accent;
    snprintf(t->accent_name, sizeof(t->accent_name), "#%02x%02x%02x", accent.r, accent.g, accent.b);
    for (int k = 0; k < TC_COUNT; k++)
        t->paint[k].op = THEME_PAINT_VALUE, t->paint[k].a = t->color[k];
    t->metric[TM_BOX_STYLE] = 0;            /* not TOS 4's boxes: Windows's */
    t->metric[TM_BEVEL] = 1;                /* a 3D object's edges: Windows's light and shadow */
    ui_font_spec(&t->font[TF_UI], NULL);
    snprintf(t->font[TF_MONO].family, sizeof(t->font[TF_MONO].family), "Consolas");
    t->font[TF_MONO].points = 10;
    t->scheme = THEME_SCHEME_LIGHT;         /* Win32's controls are light; dark mode waits (A6) */
    snprintf(t->name, sizeof(t->name), "windows");
    snprintf(t->label, sizeof(t->label), "Windows");
}

static int styles(void);
/* the system's font for a control (HFONT) */
void *aesw_ui_font(void)
{
    styles();
    return ui_font;
}

/* ---- the visual styles --------------------------------------------------------------------------------------- */

static int styles(void)
{
    if (!tried) {
        tried = 1;
        if (IsThemeActive()) {
            th_button = OpenThemeData(NULL, L"BUTTON");
            th_edit = OpenThemeData(NULL, L"EDIT");
        }
        LOGFONTW lf;
        ui_font_spec(NULL, &lf);
        ui_font = CreateFontIndirectW(&lf);
        HDC dc = CreateCompatibleDC(NULL);
        HFONT o = SelectObject(dc, ui_font);
        TEXTMETRICW tm;
        GetTextMetricsW(dc, &tm);
        ui_height = tm.tmHeight;
        SelectObject(dc, o);
        DeleteDC(dc);
    }
    return th_button != NULL;
}

int aesw_look_native(void)
{
    return styles();
}

void aesw_look_focus(void *tree, short obj)
{
    focus_tree = tree, focus_obj = obj;
}

void aesw_look_hot(void *tree, short obj)
{
    hot_tree = tree, hot_obj = obj;
}

/* the AES's clip on the framebuffer's DC; the part of (x, y, w, h) in it, 0 if none */
static HDC begin(short x, short y, short w, short h, RECT *mark)
{
    short cx, cy, cw, ch;
    aes_objc_clip(&cx, &cy, &cw, &ch);
    short ax, ay, aw, ah;                   /* (and AESXCL's, inside a control it draws itself: a grid's cells) */
    ax_clip_get(&ax, &ay, &aw, &ah);
    short right = (short)(cx + cw < ax + aw ? cx + cw : ax + aw), low = (short)(cy + ch < ay + ah ? cy + ch : ay + ah);
    cx = cx > ax ? cx : ax, cy = cy > ay ? cy : ay;
    cw = (short)(right > cx ? right - cx : 0), ch = (short)(low > cy ? low - cy : 0);
    int x0 = x > cx ? x : cx, y0 = y > cy ? y : cy;
    int x1 = x + w < cx + cw ? x + w : cx + cw, y1 = y + h < cy + ch ? y + h : cy + ch;
    if (x1 <= x0 || y1 <= y0)
        return NULL;
    HDC dc = aesw_dc();
    SaveDC(dc);
    SelectClipRgn(dc, NULL);                /* the VDI's own clip (cairo_gdi.c) is not ours */
    IntersectClipRect(dc, cx, cy, cx + cw, cy + ch);
    SelectObject(dc, ui_font);
    SetBkMode(dc, TRANSPARENT);
    SetRect(mark, x0, y0, x1, y1);
    return dc;
}

static void end(HDC dc, const RECT *mark)
{
    RestoreDC(dc, -1);
    GdiFlush();
    vdi_mark(mark->left, mark->top, mark->right - 1, mark->bottom - 1);
}

/* a caption as Windows writes it: UTF-16, its '&'s doubled, '&' before the shortcut (a byte index, -1 none) */
static void caption(const char *s, int ul, wchar_t *out, int n)
{
    int k = 0;
    for (int i = 0; s[i] && k < n - 3;) {
        if (i == ul)
            out[k++] = L'&';
        unsigned c = (unsigned char)s[i];
        int len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        wchar_t w[2];
        int m = MultiByteToWideChar(CP_UTF8, 0, s + i, len, w, 2);
        for (int j = 0; j < m && k < n - 2; j++) {
            out[k++] = w[j];
            if (w[j] == L'&')
                out[k++] = L'&';
        }
        i += len;
    }
    out[k] = 0;
}

static void focus_rect(HDC dc, RECT r)
{
    SetTextColor(dc, GetSysColor(COLOR_BTNTEXT));
    SetBkColor(dc, GetSysColor(COLOR_BTNFACE));
    DrawFocusRect(dc, &r);
}

/* an object's own font and ink (A6b: AESXCL's controls' Font), selected on dc; the last font made kept */
static long g_own_back = -1;                /* the last object's ground (0xRRGGBB), -1 none (A6b) */

static void own_font(HDC dc, void *tree, short obj, int *has_ink, COLORREF *ink)
{
    static HFONT f;
    static char fam[64];
    static int pts = -1, sty = -1;
    struct aes_obfont o = AES_OBFONT_NONE;
    *has_ink = 0;
    g_own_back = -1;
    if (!aes_obfont_hook || !aes_obfont_hook(tree, obj, &o))
        return;
    g_own_back = o.back_rgb;
    if (o.ink_rgb >= 0)
        *has_ink = 1, *ink = RGB((o.ink_rgb >> 16) & 255, (o.ink_rgb >> 8) & 255, o.ink_rgb & 255);
    if (!o.family)
        return;
    if (!f || o.points != pts || o.style != sty || strcmp(o.family, fam)) {
        if (f)
            DeleteObject(f);
        wchar_t face[64];
        MultiByteToWideChar(CP_UTF8, 0, o.family, -1, face, 64);
        f = CreateFontW(-((o.points > 0 ? o.points : 9) * 96 + 36) / 72, 0, 0, 0, (o.style & 1) ? FW_BOLD : FW_NORMAL,
                        (o.style & 2) != 0, (o.style & 4) != 0, (o.style & 8) != 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
        snprintf(fam, sizeof(fam), "%s", o.family);
        pts = o.points, sty = o.style;
    }
    SelectObject(dc, f);
}

/* the theme's text, in the object's own ink when it has one */
static void theme_text(HDC dc, int part, int st, const wchar_t *wt, DWORD flags, RECT *r, int has_ink, COLORREF ink)
{
    if (has_ink) {
        DTTOPTS o;
        memset(&o, 0, sizeof(o));
        o.dwSize = sizeof(o), o.dwFlags = DTT_TEXTCOLOR, o.crText = ink;
        DrawThemeTextEx(th_button, dc, part, st, wt, -1, flags, r, &o);
    } else
        DrawThemeText(th_button, dc, part, st, wt, -1, flags, 0, r);
}

/* objc.c's draw_one: 1 drawn here */
int aes_native_draw(void *tree, short obj, unsigned type, unsigned flags, unsigned state, const char *text,
                    short x, short y, short w, short h)
{
    if (type != G_BUTTON || !text || look_in() != 0 || !styles())
        return 0;
    unsigned us = (state >> 8) & 0xFF;
    int styled = (state & OS_WHITEBAK) != 0;
    int dis = (state & OS_DISABLED) != 0, sel = (state & OS_SELECTED) != 0;
    int hot = tree == hot_tree && obj == hot_obj, foc = tree == focus_tree && obj == focus_obj;
    RECT mark, r = { x, y, x + w, y + h };
    wchar_t wt[512];
    int has_ink = 0;
    COLORREF ink = 0;
    if (styled && us == 0xFE) {                     /* a group's frame, its title over the top line */
        HDC dc = begin(x, y, w, h, &mark);
        if (!dc)
            return 1;
        own_font(dc, tree, obj, &has_ink, &ink);
        caption(text, -1, wt, 512);
        SIZE sz = { 0, 0 };
        GetTextExtentPoint32W(dc, wt, (int)wcslen(wt), &sz);
        RECT fr = { x, y + ui_height / 2, x + w, y + h };
        int st = dis ? GBS_DISABLED : GBS_NORMAL;
        DrawThemeBackground(th_button, dc, BP_GROUPBOX, st, &fr, NULL);
        RECT tr = { x + 6, y, x + 6 + sz.cx + 4, y + ui_height };
        HBRUSH b = g_own_back >= 0 ? CreateSolidBrush(RGB((g_own_back >> 16) & 255, (g_own_back >> 8) & 255, g_own_back & 255))
                                   : GetSysColorBrush(COLOR_BTNFACE);    /* (the ground it stands on, A6b) */
        FillRect(dc, &tr, b);
        if (g_own_back >= 0)
            DeleteObject(b);
        tr.left += 2;
        theme_text(dc, BP_GROUPBOX, st, wt, DT_LEFT | DT_TOP | DT_SINGLELINE, &tr, has_ink && !dis, ink);
        end(dc, &mark);
        return 1;
    }
    if (styled && (us & 0x80)) {                    /* a check box or a radio button, its label after it */
        HDC dc = begin(x, y, w, h, &mark);
        if (!dc)
            return 1;
        own_font(dc, tree, obj, &has_ink, &ink);
        int radio = (flags & OF_RBUTTON) != 0, mixed = sel && (state & OS_CROSSED);
        int part = radio ? BP_RADIOBUTTON : BP_CHECKBOX, st;
        int v = hot ? 1 : 0;                        /* 0 normal, 1 hot, (2 pressed), 3 disabled */
        if (dis)
            v = 3;
        if (radio)
            st = (sel ? RBS_CHECKEDNORMAL : RBS_UNCHECKEDNORMAL) + v;
        else
            st = (mixed ? CBS_MIXEDNORMAL : sel ? CBS_CHECKEDNORMAL : CBS_UNCHECKEDNORMAL) + v;
        SIZE box = { 13, 13 };
        GetThemePartSize(th_button, dc, part, st, NULL, TS_DRAW, &box);
        RECT br = { x, y + (h - box.cy) / 2, x + box.cx, y + (h - box.cy) / 2 + box.cy };
        DrawThemeBackground(th_button, dc, part, st, &br, NULL);
        caption(text, us == 0xFF ? -1 : (int)(us & 0x7F), wt, 512);
        RECT tr = { br.right + 4, y, x + w, y + h };
        theme_text(dc, part, st, wt, DT_LEFT | DT_VCENTER | DT_SINGLELINE, &tr, has_ink && !dis, ink);
        if (foc) {
            RECT ext;
            GetThemeTextExtent(th_button, dc, part, st, wt, -1, DT_LEFT | DT_SINGLELINE, &tr, &ext);
            int th = ext.bottom - ext.top;
            RECT fr = { tr.left - 1, y + (h - th) / 2 - 1, tr.left + (ext.right - ext.left) + 1, y + (h - th) / 2 + th + 1 };
            focus_rect(dc, fr);
        }
        end(dc, &mark);
        return 1;
    }
    if (styled && us >= 0x80)
        return 0;
    /* a push button: GEM's G_BUTTON, MagiC's shortcut underlined */
    HDC dc = begin(x, y, w, h, &mark);
    if (!dc)
        return 1;
    own_font(dc, tree, obj, &has_ink, &ink);
    int st = dis ? PBS_DISABLED : sel ? PBS_PRESSED : hot ? PBS_HOT : (flags & OF_DEFAULT) || foc ? PBS_DEFAULTED
           : PBS_NORMAL;
    DrawThemeBackground(th_button, dc, BP_PUSHBUTTON, st, &r, NULL);
    caption(text, styled && us < 0x80 ? (int)us : -1, wt, 512);
    RECT cr;
    GetThemeBackgroundContentRect(th_button, dc, BP_PUSHBUTTON, st, &r, &cr);
    theme_text(dc, BP_PUSHBUTTON, st, wt, DT_CENTER | DT_VCENTER | DT_SINGLELINE, &cr, has_ink && !dis, ink);
    if (foc) {
        RECT fr = { r.left + 3, r.top + 3, r.right - 3, r.bottom - 3 };
        focus_rect(dc, fr);
    }
    end(dc, &mark);
    return 1;
}

/* ---- AESXCL's parts (axlook.h) by the visual styles --------------------------------------------------------- */

#include "axlook.h"

static HTHEME part_theme(int part)
{
    static HTHEME th[16];
    static const wchar_t *cls[16] = { L"LISTBOX", L"SCROLLBAR", L"COMBOBOX", L"TAB", L"PROGRESS", L"TRACKBAR",
                                      L"SPIN", L"HEADER", L"Explorer::TreeView", L"STATUS", L"TOOLBAR",
                                      L"Explorer::ListView", L"BUTTON" };
    static int opened[16];
    int k;
    switch (part) {
    case AXP_FIELD: k = 0; break;
    case AXP_SCROLL_ARROW: case AXP_SCROLL_THUMB: case AXP_SCROLL_TRACK: case AXP_SCROLL_CORNER: k = 1; break;
    case AXP_COMBO: case AXP_COMBO_FRAME: case AXP_COMBO_BUTTON: k = 2; break;
    case AXP_TAB: case AXP_TAB_PANE: k = 3; break;
    case AXP_PROGRESS: case AXP_PROGRESS_FILL: k = 4; break;
    case AXP_TRACK: case AXP_TRACK_THUMB: k = 5; break;
    case AXP_SPIN: k = 6; break;
    case AXP_HEADER: k = 7; break;
    case AXP_TREE_GLYPH: k = 8; break;
    case AXP_STATUS: case AXP_STATUS_PANE: case AXP_STATUS_GRIPPER: k = 9; break;
    case AXP_TOOL_BUTTON: k = 10; break;
    case AXP_LIST_ITEM: k = 11; break;
    case AXP_CHECKBOX: case AXP_PUSHBUTTON: k = 12; break;
    default: return NULL;
    }
    if (!styles())
        return NULL;
    if (!opened[k]) {
        opened[k] = 1;
        th[k] = OpenThemeData(NULL, cls[k]);
    }
    return th[k];
}

/* the part and state numbers of the visual styles for an AESXCL part and state */
static int part_of(int part, int s, int *ps)
{
    int dis = (s & AXS_DISABLED) != 0, hot = (s & AXS_HOT) != 0, prs = (s & AXS_PRESSED) != 0;
    int sel = (s & AXS_SELECTED) != 0, foc = (s & AXS_FOCUSED) != 0, vert = (s & AXS_VERT) != 0;
    int v4 = dis ? 4 : prs ? 3 : hot ? 2 : 1;           /* normal, hot, pressed, disabled: the usual order */
    switch (part) {
    case AXP_FIELD:
        *ps = dis ? 4 : foc ? 2 : hot ? 3 : 1;           /* LBPSN_ */
        return 3;                                       /* LBCP_BORDER_NOSCROLL */
    case AXP_SCROLL_ARROW: {
        int dir = (s & AXS_DOWN) ? 1 : (s & AXS_LEFT) ? 2 : (s & AXS_RIGHT) ? 3 : 0;
        if ((s & AXS_HOVER) && !dis && !hot && !prs)
            *ps = ABS_UPHOVER + dir;                    /* the bar under the mouse: Windows 11 shows its arrows */
        else
            *ps = dir * 4 + v4;                         /* ABS_UPNORMAL... */
        return SBP_ARROWBTN;
    }
    case AXP_SCROLL_THUMB:
        *ps = (s & AXS_HOVER) && v4 == 1 ? SCRBS_HOT : v4;   /* (thick while the mouse is over the bar) */
        return vert ? SBP_THUMBBTNVERT : SBP_THUMBBTNHORZ;
    case AXP_SCROLL_TRACK:
        *ps = v4;
        return vert ? SBP_LOWERTRACKVERT : SBP_LOWERTRACKHORZ;
    case AXP_SCROLL_CORNER:
        *ps = 1;
        return SBP_SIZEBOX;
    case AXP_COMBO:
        *ps = v4;
        return CP_READONLY;
    case AXP_COMBO_FRAME:
        *ps = dis ? 4 : foc ? 3 : hot ? 2 : 1;          /* CBB_ */
        return CP_BORDER;
    case AXP_COMBO_BUTTON:
        *ps = v4;
        return CP_DROPDOWNBUTTONRIGHT;
    case AXP_TAB:
        *ps = dis ? TIS_DISABLED : sel ? TIS_SELECTED : hot ? TIS_HOT : foc ? TIS_FOCUSED : TIS_NORMAL;
        return TABP_TABITEM;
    case AXP_TAB_PANE:
        *ps = 1;
        return TABP_PANE;
    case AXP_PROGRESS:
        *ps = 1;
        return vert ? PP_BARVERT : PP_BAR;
    case AXP_PROGRESS_FILL:
        *ps = 1;
        return vert ? PP_FILLVERT : PP_FILL;
    case AXP_TRACK:
        *ps = 1;
        return vert ? TKP_TRACKVERT : TKP_TRACK;
    case AXP_TRACK_THUMB:
        *ps = dis ? TUS_DISABLED : prs ? TUS_PRESSED : hot ? TUS_HOT : foc ? TUS_FOCUSED : TUS_NORMAL;
        return vert ? TKP_THUMBRIGHT : TKP_THUMBBOTTOM;
    case AXP_SPIN:
        *ps = v4;
        return (s & AXS_DOWN) ? SPNP_DOWN : (s & AXS_LEFT) ? SPNP_DOWNHORZ : (s & AXS_RIGHT) ? SPNP_UPHORZ : SPNP_UP;
    case AXP_HEADER:
        *ps = prs ? HIS_PRESSED : hot ? HIS_HOT : HIS_NORMAL;
        return HP_HEADERITEM;
    case AXP_TREE_GLYPH:
        *ps = (s & AXS_OPEN) ? GLPS_OPENED : GLPS_CLOSED;
        return hot ? TVP_HOTGLYPH : TVP_GLYPH;
    case AXP_STATUS:
        *ps = 0;
        return 0;
    case AXP_STATUS_PANE:
        *ps = 0;
        return SP_PANE;
    case AXP_STATUS_GRIPPER:
        *ps = 0;
        return SP_GRIPPER;
    case AXP_TOOL_BUTTON:
        *ps = dis ? TS_DISABLED : sel ? (hot ? TS_HOTCHECKED : TS_CHECKED) : prs ? TS_PRESSED : hot ? TS_HOT : TS_NORMAL;
        return TP_BUTTON;
    case AXP_LIST_ITEM:
        *ps = dis ? LISS_DISABLED : sel ? (hot ? LISS_HOTSELECTED : foc ? LISS_SELECTED : LISS_SELECTEDNOTFOCUS)
            : hot ? LISS_HOT : LISS_NORMAL;
        return LVP_LISTITEM;
    case AXP_CHECKBOX:
        *ps = (sel ? CBS_CHECKEDNORMAL : CBS_UNCHECKEDNORMAL) + (dis ? 3 : prs ? 2 : hot ? 1 : 0);
        return BP_CHECKBOX;
    case AXP_PUSHBUTTON:
        *ps = dis ? PBS_DISABLED : prs ? PBS_PRESSED : hot ? PBS_HOT : sel ? PBS_DEFAULTED : PBS_NORMAL;
        return BP_PUSHBUTTON;
    }
    return -1;
}

int ax_look_part(int part, int state, short x, short y, short w, short h)
{
    if (look_in() != 0)
        return 0;
    HTHEME th = part_theme(part);
    int ps = 0, p = th ? part_of(part, state, &ps) : -1;
    if (!th || p < 0 || (p > 0 && !IsThemePartDefined(th, p, 0)))
        return 0;
    RECT mark, r = { x, y, x + w, y + h };
    HDC dc = begin(x, y, w, h, &mark);
    if (!dc)
        return 1;
    if (p > 0 && IsThemeBackgroundPartiallyTransparent(th, p, ps))
        FillRect(dc, &r, GetSysColorBrush(COLOR_BTNFACE));     /* the form's face under its corners */
    if (part == AXP_FIELD) {                /* a list's frame, its inside the window's colour */
        FillRect(dc, &r, GetSysColorBrush(state & AXS_DISABLED ? COLOR_BTNFACE : COLOR_WINDOW));
        HRGN inside = CreateRectRgn(r.left + 2, r.top + 2, r.right - 2, r.bottom - 2);
        ExtSelectClipRgn(dc, inside, RGN_DIFF);
        DeleteObject(inside);
    }
    DrawThemeBackground(th, dc, p, ps, &r, NULL);
    end(dc, &mark);
    return 1;
}

/* a picture (0xAARRGGBB, w by h) at (x, y), its transparency kept, through the AES's clip: an image list's;
 * disabled: drawn grey and faint, as Windows's disabled pictures */
int ax_look_image(const uint32_t *argb, int w, int h, short x, short y, int disabled)
{
    if (!argb || w <= 0 || h <= 0)
        return 0;
    RECT mark;
    HDC dc = begin(x, y, (short)w, (short)h, &mark);
    if (!dc)
        return 1;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bmp) {
        uint32_t *d = bits;
        for (int i = 0; i < w * h; i++) {   /* premultiplied, as AlphaBlend wants */
            uint32_t p = argb[i], a = p >> 24, r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
            if (disabled) {
                uint32_t l = (r * 30 + g * 59 + b * 11) / 100;
                r = g = b = l, a = a / 2;
            }
            d[i] = a << 24 | (r * a / 255) << 16 | (g * a / 255) << 8 | (b * a / 255);
        }
        HDC mdc = CreateCompatibleDC(dc);
        HGDIOBJ o = SelectObject(mdc, bmp);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        AlphaBlend(dc, x, y, w, h, mdc, 0, 0, w, h, bf);
        SelectObject(mdc, o);
        DeleteDC(mdc);
        DeleteObject(bmp);
    }
    end(dc, &mark);
    return 1;
}

int ax_look_size(int part, int state, short *w, short *h)
{
    if (part == AXP_SCROLL_ARROW || part == AXP_SCROLL_THUMB || part == AXP_SCROLL_TRACK) {
        *w = (short)GetSystemMetrics(SM_CXVSCROLL);
        *h = (short)GetSystemMetrics(SM_CYHSCROLL);
        return 1;
    }
    if (part == AXP_COMBO_BUTTON) {
        *w = (short)GetSystemMetrics(SM_CXVSCROLL);
        *h = (short)GetSystemMetrics(SM_CYVSCROLL);
        return 1;
    }
    HTHEME th = part_theme(part);
    int ps = 0, p = th ? part_of(part, state, &ps) : -1;
    if (!th || p <= 0)
        return 0;
    HDC dc = GetDC(NULL);
    SIZE sz = { 0, 0 };
    HRESULT r = GetThemePartSize(th, dc, p, ps, NULL, TS_TRUE, &sz);
    ReleaseDC(NULL, dc);
    if (FAILED(r) || sz.cx <= 0)
        return 0;
    *w = (short)sz.cx, *h = (short)sz.cy;
    return 1;
}

/* an edit field's border and ground (the editor object's, editdraw.c): 1 drawn here; the inside left for the
 * text is *in (x, y, w, h) */
int aes_native_edit(short x, short y, short w, short h, int focused, int disabled, int readonly, short *in)
{
    if (look_in() != 0 || !styles() || !th_edit)
        return 0;
    RECT mark, r = { x, y, x + w, y + h };
    HDC dc = begin(x, y, w, h, &mark);
    if (dc) {
        int st = disabled ? EPSN_DISABLED : focused ? EPSN_FOCUSED : EPSN_NORMAL;
        /* the ground first (the edit control's client: the window's colour, or the face read-only), then the
         * visual style's border over it, as Windows's edit control has them */
        FillRect(dc, &r, GetSysColorBrush(COLOR_BTNFACE));
        RECT gr = { r.left + 1, r.top + 1, r.right - 1, r.bottom - 1 };
        FillRect(dc, &gr, GetSysColorBrush(disabled || readonly ? COLOR_BTNFACE : COLOR_WINDOW));
        HRGN inside = CreateRectRgn(r.left + 2, r.top + 2, r.right - 2, r.bottom - 2), all = CreateRectRgn(0, 0, 0, 0);
        GetClipRgn(dc, all);
        ExtSelectClipRgn(dc, inside, RGN_DIFF);  /* the border alone: the style's interior is not the field's */
        DrawThemeBackground(th_edit, dc, EP_EDITBORDER_NOSCROLL, st, &r, NULL);
        DeleteObject(inside);
        DeleteObject(all);
        end(dc, &mark);
    }
    in[0] = (short)(x + 2), in[1] = (short)(y + 2), in[2] = (short)(w - 4), in[3] = (short)(h - 4);
    return 1;
}
