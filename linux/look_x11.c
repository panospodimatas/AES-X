/* AESXCL for Linux and the BSDs (A8 L4): the desktop's look -- the AES's theme from the desktop's settings, as
 * spike\look_win.c takes Windows's and web\look_web.c the browser's.
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * What the desktop says, the first that knows:
 *  - the scheme, light or dark: the settings portal (org.freedesktop.portal.Settings, org.freedesktop.appearance's
 *    color-scheme: 1 dark, 2 light), else XSettings's theme name (Net/ThemeName: "Adwaita-dark", "Breeze-Dark"), else
 *    KDE's kdeglobals (its colour scheme's name, else its window colour);
 *  - the accent: the portal's accent-color, else kdeglobals's (AccentColor, else the selection's colour), else the
 *    look's own;
 *  - the font's size: XSettings's Gtk/FontName ("Cantarell 11"), else kdeglobals's font= ("Noto Sans,10,...").
 *    The family is the VDI's own (the program's fonts/: Noto Sans), the desktop's not loaded yet.
 * Drawn as AESXCL's own Adwaita (GNOME's libadwaita colours, and every other desktop's: Xfce, MATE, Cinnamon) or
 * Breeze (KDE's: XDG_CURRENT_DESKTOP; kdeglobals's own colours where it has them) -- no GTK, no Qt.
 *
 * The portal is asked over D-Bus with libdbus, loaded when it is there (dlopen: no build dependency; no D-Bus, no
 * portal: the next source).  XSettings is read from its manager's window (_XSETTINGS_S0's owner), on a connection of
 * its own.  linux\aes_x11.c watches that window: a change there (the desktop's theme chosen again, as GNOME and Xfce
 * and KDE's kde-gtk-config set it) reads the look again and tells the program (AP_THEME).
 *
 * AXL_LOOK=gemx: GemX's own theme.  AXL_SCHEME=light|dark: that scheme.  AXTRACE=1: "AESX11: look ..." says what was
 * read. */
#include <ctype.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include "theme.h"

struct desk {
    int scheme;                             /* -1 not known, 0 light, 1 dark */
    int have_accent;
    struct theme_rgba accent;
    char theme[96];                         /* XSettings's Net/ThemeName */
    char font[96];                          /* Gtk/FontName, kdeglobals's font= */
    double points;
    int kde, kde_colours;                   /* KDE's desktop; kdeglobals's colours read */
    struct theme_rgba k_win, k_win_text, k_view, k_view_text, k_button, k_button_text, k_sel, k_sel_text, k_gray,
        k_header;
    int k_have_header;
    char from[160];                         /* what said what, for AXTRACE */
};

/* ---- the settings portal, over D-Bus (libdbus-1, loaded) ------------------------------------------------------ */

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *a; void *b; unsigned c : 1; void *d; } DBusError;          /* (libdbus's own layout) */
typedef union { char room[128]; void *align_p; double align_d; } DBusMessageIter;  /* (its 70-odd bytes, and room) */

static struct {
    int tried, ok;
    void (*error_init)(DBusError *);
    void (*error_free)(DBusError *);
    DBusConnection *(*bus_get_private)(int, DBusError *);
    void (*set_exit_on_disconnect)(DBusConnection *, unsigned);
    void (*close)(DBusConnection *);
    void (*conn_unref)(DBusConnection *);
    DBusMessage *(*new_method_call)(const char *, const char *, const char *, const char *);
    unsigned (*append_args)(DBusMessage *, int, ...);
    DBusMessage *(*send_block)(DBusConnection *, DBusMessage *, int, DBusError *);
    void (*msg_unref)(DBusMessage *);
    unsigned (*iter_init)(DBusMessage *, DBusMessageIter *);
    int (*iter_type)(DBusMessageIter *);
    void (*iter_recurse)(DBusMessageIter *, DBusMessageIter *);
    void (*iter_basic)(DBusMessageIter *, void *);
    unsigned (*iter_next)(DBusMessageIter *);
} db;

static int dbus_load(void)
{
    if (db.tried)
        return db.ok;
    db.tried = 1;
    void *l = dlopen("libdbus-1.so.3", RTLD_NOW | RTLD_LOCAL);
    if (!l)
        return 0;
#define F(field, name) if (!(*(void **)&db.field = dlsym(l, name))) return 0
    F(error_init, "dbus_error_init");
    F(error_free, "dbus_error_free");
    F(bus_get_private, "dbus_bus_get_private");
    F(set_exit_on_disconnect, "dbus_connection_set_exit_on_disconnect");
    F(close, "dbus_connection_close");
    F(conn_unref, "dbus_connection_unref");
    F(new_method_call, "dbus_message_new_method_call");
    F(append_args, "dbus_message_append_args");
    F(send_block, "dbus_connection_send_with_reply_and_block");
    F(msg_unref, "dbus_message_unref");
    F(iter_init, "dbus_message_iter_init");
    F(iter_type, "dbus_message_iter_get_arg_type");
    F(iter_recurse, "dbus_message_iter_recurse");
    F(iter_basic, "dbus_message_iter_get_basic");
    F(iter_next, "dbus_message_iter_next");
#undef F
    db.ok = 1;
    return 1;
}

/* Settings.Read(namespace, key): its value, through the variants it comes in (Read's v of a v); its type's letter,
 * the iterator at it */
static int portal_read(DBusConnection *c, const char *key, DBusMessageIter *it, DBusMessage **reply)
{
    DBusMessage *m = db.new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                        "org.freedesktop.portal.Settings", "Read");
    if (!m)
        return 0;
    const char *ns = "org.freedesktop.appearance";
    db.append_args(m, 's', &ns, 's', &key, 0);
    DBusError e;
    db.error_init(&e);
    *reply = db.send_block(c, m, 700, &e);
    db.msg_unref(m);
    db.error_free(&e);
    if (!*reply || !db.iter_init(*reply, it))
        return 0;
    int t;
    while ((t = db.iter_type(it)) == 'v') {
        DBusMessageIter in;
        db.iter_recurse(it, &in);
        *it = in;
    }
    return t;
}

static void portal(struct desk *d)
{
    if (!getenv("DBUS_SESSION_BUS_ADDRESS") || !dbus_load())
        return;
    DBusError e;
    db.error_init(&e);
    DBusConnection *c = db.bus_get_private(0 /* DBUS_BUS_SESSION */, &e);
    db.error_free(&e);
    if (!c)
        return;
    db.set_exit_on_disconnect(c, 0);
    DBusMessageIter it;
    DBusMessage *r = NULL;
    if (portal_read(c, "color-scheme", &it, &r) == 'u') {
        uint32_t v = 0;
        db.iter_basic(&it, &v);
        if (v == 1 || v == 2) {
            d->scheme = v == 1;
            snprintf(d->from + strlen(d->from), sizeof(d->from) - strlen(d->from), " portal:%s", v == 1 ? "dark" : "light");
        }
    }
    if (r)
        db.msg_unref(r), r = NULL;
    if (portal_read(c, "accent-color", &it, &r) == 'r') {
        DBusMessageIter s;
        double v[3] = { -1, -1, -1 };
        db.iter_recurse(&it, &s);
        for (int k = 0; k < 3 && db.iter_type(&s) == 'd'; k++, db.iter_next(&s))
            db.iter_basic(&s, &v[k]);
        if (v[0] >= 0 && v[0] <= 1 && v[1] >= 0 && v[1] <= 1 && v[2] >= 0 && v[2] <= 1) {
            d->accent = (struct theme_rgba){ (unsigned char)(v[0] * 255 + .5), (unsigned char)(v[1] * 255 + .5),
                                             (unsigned char)(v[2] * 255 + .5), 255 };
            d->have_accent = 1;
            snprintf(d->from + strlen(d->from), sizeof(d->from) - strlen(d->from), " portal-accent");
        }
    }
    if (r)
        db.msg_unref(r);
    db.close(c);
    db.conn_unref(c);
}

/* ---- XSettings (the manager's _XSETTINGS_SETTINGS) ------------------------------------------------------------ */

/* the manager's window (0: none): aes_x11.c watches it */
unsigned long look_xsettings_window(Display *x)
{
    char name[32];
    snprintf(name, sizeof(name), "_XSETTINGS_S%d", DefaultScreen(x));
    return XGetSelectionOwner(x, XInternAtom(x, name, False));
}

static void xsettings(struct desk *d)
{
    Display *x = XOpenDisplay(NULL);
    if (!x)
        return;
    Window w = look_xsettings_window(x);
    Atom type;
    int format;
    unsigned long n = 0, left;
    unsigned char *p = NULL;
    if (w && XGetWindowProperty(x, w, XInternAtom(x, "_XSETTINGS_SETTINGS", False), 0, 65536, False, AnyPropertyType,
                                &type, &format, &n, &left, &p) == Success && p && n >= 12) {
        int big = p[0] == 1;                /* (MSBFirst) */
#define U16(q) (big ? (uint32_t)(q)[0] << 8 | (q)[1] : (uint32_t)(q)[1] << 8 | (q)[0])
#define U32(q) (big ? (uint32_t)(q)[0] << 24 | (uint32_t)(q)[1] << 16 | (uint32_t)(q)[2] << 8 | (q)[3] \
                    : (uint32_t)(q)[3] << 24 | (uint32_t)(q)[2] << 16 | (uint32_t)(q)[1] << 8 | (q)[0])
        const unsigned char *q = p + 12, *end = p + n;
        uint32_t count = U32(p + 8);
        for (uint32_t k = 0; k < count && q + 8 <= end; k++) {
            int kind = q[0];
            uint32_t len = U16(q + 2);
            const unsigned char *nm = q + 4;
            q += 4 + ((len + 3) & ~3u) + 4;     /* the name, padded; its serial */
            if (q > end)
                break;
            const char *val = NULL;
            uint32_t vlen = 0;
            if (kind == 0)
                q += 4;
            else if (kind == 1) {
                if (q + 4 > end)
                    break;
                vlen = U32(q);
                val = (const char *)q + 4;
                q += 4 + ((vlen + 3) & ~3u);
            } else if (kind == 2)
                q += 8;
            else
                break;
            if (q > end || !val)
                continue;
            if (len == 13 && !memcmp(nm, "Net/ThemeName", 13))
                snprintf(d->theme, sizeof(d->theme), "%.*s", (int)vlen, val);
            else if (len == 12 && !memcmp(nm, "Gtk/FontName", 12))
                snprintf(d->font, sizeof(d->font), "%.*s", (int)vlen, val);
        }
#undef U16
#undef U32
    }
    if (p)
        XFree(p);
    XCloseDisplay(x);
    if (d->theme[0]) {
        snprintf(d->from + strlen(d->from), sizeof(d->from) - strlen(d->from), " xsettings:%s", d->theme);
        if (d->scheme < 0) {
            char low[96];
            size_t i = 0;
            for (; d->theme[i] && i < sizeof(low) - 1; i++)
                low[i] = (char)tolower((unsigned char)d->theme[i]);
            low[i] = 0;
            d->scheme = strstr(low, "dark") != NULL;
        }
    }
    if (d->font[0]) {                       /* "Family Style 11": the size its last word */
        const char *sp = strrchr(d->font, ' ');
        double pt = sp ? atof(sp + 1) : 0;
        if (pt >= 5 && pt <= 40)
            d->points = pt;
    }
}

/* ---- KDE's kdeglobals ------------------------------------------------------------------------------------------ */

static int kde_rgb(const char *v, struct theme_rgba *c)
{
    unsigned r, g, b;
    if (sscanf(v, "%u,%u,%u", &r, &g, &b) != 3 || r > 255 || g > 255 || b > 255)
        return 0;
    *c = (struct theme_rgba){ (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 };
    return 1;
}

static void kdeglobals(struct desk *d)
{
    char path[512];
    const char *cfg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    if (cfg && *cfg)
        snprintf(path, sizeof(path), "%s/kdeglobals", cfg);
    else if (home && *home)
        snprintf(path, sizeof(path), "%s/.config/kdeglobals", home);
    else
        return;
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[512], group[96] = "", scheme[96] = "";
    int got = 0;
    struct theme_rgba accent;
    int have_accent = 0;
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '[') {
            snprintf(group, sizeof(group), "%.*s", (int)strcspn(line + 1, "]"), line + 1);
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = 0;
        const char *k = line, *v = eq + 1;
        if (!strcmp(group, "General")) {
            if (!strcmp(k, "ColorScheme"))
                snprintf(scheme, sizeof(scheme), "%s", v);
            else if (!strcmp(k, "AccentColor"))
                have_accent = kde_rgb(v, &accent);
            else if (!strcmp(k, "font") && !d->font[0]) {
                snprintf(d->font, sizeof(d->font), "%s", v);
                const char *c = strchr(v, ',');
                double pt = c ? atof(c + 1) : 0;
                if (pt >= 5 && pt <= 40)
                    d->points = pt;
            }
        } else if (!strcmp(group, "Colors:Window")) {
            if (!strcmp(k, "BackgroundNormal"))
                got += kde_rgb(v, &d->k_win);
            else if (!strcmp(k, "ForegroundNormal"))
                got += kde_rgb(v, &d->k_win_text);
            else if (!strcmp(k, "ForegroundInactive"))
                kde_rgb(v, &d->k_gray);
        } else if (!strcmp(group, "Colors:View")) {
            if (!strcmp(k, "BackgroundNormal"))
                got += kde_rgb(v, &d->k_view);
            else if (!strcmp(k, "ForegroundNormal"))
                got += kde_rgb(v, &d->k_view_text);
        } else if (!strcmp(group, "Colors:Button")) {
            if (!strcmp(k, "BackgroundNormal"))
                got += kde_rgb(v, &d->k_button);
            else if (!strcmp(k, "ForegroundNormal"))
                got += kde_rgb(v, &d->k_button_text);
        } else if (!strcmp(group, "Colors:Selection")) {
            if (!strcmp(k, "BackgroundNormal"))
                got += kde_rgb(v, &d->k_sel);
            else if (!strcmp(k, "ForegroundNormal"))
                got += kde_rgb(v, &d->k_sel_text);
        } else if (!strcmp(group, "Colors:Header")) {
            if (!strcmp(k, "BackgroundNormal"))
                d->k_have_header = kde_rgb(v, &d->k_header);
        }
    }
    fclose(f);
    snprintf(d->from + strlen(d->from), sizeof(d->from) - strlen(d->from), " kdeglobals%s%s",
             scheme[0] ? ":" : "", scheme);
    d->kde_colours = got == 8;
    if (!d->have_accent && (have_accent || d->kde_colours)) {
        d->accent = have_accent ? accent : d->k_sel;
        d->have_accent = 1;
    }
    if (d->scheme < 0 && scheme[0])
        d->scheme = strcasestr(scheme, "dark") != NULL;
    if (d->scheme < 0 && d->kde_colours)
        d->scheme = d->k_win.r * 299 + d->k_win.g * 587 + d->k_win.b * 114 < 128 * 1000;
}

/* ---- the theme ------------------------------------------------------------------------------------------------- */

static struct theme_rgba hex(uint32_t v)
{
    return (struct theme_rgba){ (unsigned char)(v >> 16), (unsigned char)(v >> 8), (unsigned char)v, 255 };
}

static struct theme_rgba mix(struct theme_rgba a, struct theme_rgba b, int f)     /* f thousandths a to b */
{
    return (struct theme_rgba){ (unsigned char)((a.r * (1000 - f) + b.r * f + 500) / 1000),
                                (unsigned char)((a.g * (1000 - f) + b.g * f + 500) / 1000),
                                (unsigned char)((a.b * (1000 - f) + b.b * f + 500) / 1000), 255 };
}

static int light(struct theme_rgba c)
{
    return c.r * 299 + c.g * 587 + c.b * 114 > 128 * 1000;
}

/* a look's colours: the window's ground and text, the views' (a field's, a list's), the buttons', a bar's (GNOME's
 * header bar, KDE's header), the menus', the frames', the greyed text's, the accent */
struct palette {
    struct theme_rgba win, text, view, view_text, button, button_text, bar, menu, border, gray, accent, accent_text;
};

static struct palette adwaita(int dark)
{
    if (dark)
        return (struct palette){ hex(0x242424), hex(0xFFFFFF), hex(0x1E1E1E), hex(0xFFFFFF), hex(0x3A3A3A),
                                 hex(0xFFFFFF), hex(0x303030), hex(0x383838), hex(0x484848), hex(0x8F8F8F),
                                 hex(0x3584E4), hex(0xFFFFFF) };
    return (struct palette){ hex(0xFAFAFA), hex(0x323232), hex(0xFFFFFF), hex(0x323232), hex(0xE6E6E6), hex(0x323232),
                             hex(0xEBEBEB), hex(0xFFFFFF), hex(0xD5D5D5), hex(0x929292), hex(0x3584E4), hex(0xFFFFFF) };
}

static struct palette breeze(int dark)
{
    if (dark)
        return (struct palette){ hex(0x202326), hex(0xFCFCFC), hex(0x141618), hex(0xFCFCFC), hex(0x292C30),
                                 hex(0xFCFCFC), hex(0x2E3338), hex(0x292C30), hex(0x4D5157), hex(0x7F8287),
                                 hex(0x3DAEE9), hex(0xFFFFFF) };
    return (struct palette){ hex(0xEFF0F1), hex(0x232629), hex(0xFFFFFF), hex(0x232629), hex(0xFCFCFC), hex(0x232629),
                             hex(0xDEE0E2), hex(0xFFFFFF), hex(0xBCBEBF), hex(0x707377), hex(0x3DAEE9), hex(0xFFFFFF) };
}

void aes_native_theme(struct theme *t)
{
    const char *lk = getenv("AXL_LOOK");
    if (lk && !strcmp(lk, "gemx"))
        return;
    struct desk d;
    memset(&d, 0, sizeof(d));
    d.scheme = -1;
    const char *xdg = getenv("XDG_CURRENT_DESKTOP");
    d.kde = xdg && strstr(xdg, "KDE") != NULL;
    portal(&d);
    xsettings(&d);
    kdeglobals(&d);
    const char *sc = getenv("AXL_SCHEME");
    if (sc && (!strcmp(sc, "dark") || !strcmp(sc, "light"))) {
        d.scheme = !strcmp(sc, "dark");
        snprintf(d.from + strlen(d.from), sizeof(d.from) - strlen(d.from), " AXL_SCHEME");
    }
    int dark = d.scheme > 0;
    struct palette p = d.kde ? breeze(dark) : adwaita(dark);
    if (d.kde && d.kde_colours) {           /* KDE's own colours, its scheme's */
        p.win = d.k_win, p.text = d.k_win_text, p.view = d.k_view, p.view_text = d.k_view_text;
        p.button = d.k_button, p.button_text = d.k_button_text;
        p.bar = d.k_have_header ? d.k_header : mix(d.k_win, d.k_win_text, 60);
        p.menu = d.k_view;
        p.border = mix(d.k_win, d.k_win_text, 250);
        p.gray = d.k_gray.a ? d.k_gray : mix(d.k_win, d.k_win_text, 450);
        dark = !light(d.k_win);
    }
    if (d.have_accent) {
        p.accent = d.accent;
        p.accent_text = light(d.accent) ? hex(0x000000) : hex(0xFFFFFF);
        if (d.kde && d.kde_colours && d.accent.r == d.k_sel.r && d.accent.g == d.k_sel.g && d.accent.b == d.k_sel.b)
            p.accent_text = d.k_sel_text;   /* (the selection's: its own text; an accent of its own: black or white) */
    }
    struct theme_rgba shade = mix(p.win, p.text, dark ? 60 : 40), line = mix(p.win, p.text, dark ? 280 : 200);

    t->color[TC_SCREEN] = shade;
    t->color[TC_DESKTOP] = shade;
    t->color[TC_DESKTOP_TEXT] = p.text;
    t->color[TC_SELECTION] = p.accent;      /* a menu's lit item, an open title */
    t->color[TC_SELECTION_TEXT] = p.accent_text;
    t->color[TC_BAR] = p.bar;
    t->color[TC_BAR_TEXT] = p.text;
    t->color[TC_BAR_RULE] = line;
    t->color[TC_MENU] = p.menu;
    t->color[TC_MENU_TEXT] = p.text;
    t->color[TC_MENU_DISABLED] = p.gray;
    t->color[TC_MENU_SEPARATOR] = line;
    t->color[TC_MENU_FRAME] = p.border;
    t->color[TC_SHADOW] = (struct theme_rgba){ 0, 0, 0, (unsigned char)(dark ? 160 : 60) };
    t->color[TC_TITLE_ACTIVE] = p.bar;
    t->color[TC_TITLE_INACTIVE] = p.win;
    t->color[TC_TITLE_TEXT] = p.text;
    t->color[TC_TITLE_LINES] = line;
    t->color[TC_WINDOW] = p.view;
    t->color[TC_WINDOW_FRAME] = p.border;
    t->color[TC_DOCK] = p.bar;
    t->color[TC_DOCK_FRAME] = p.border;
    t->color[TC_DOCK_TILE] = p.button;
    t->color[TC_DOCK_TILE_FOCUS] = mix(p.button, p.accent, 250);
    t->color[TC_DOCK_MARK] = p.accent;
    t->color[TC_ACCENT] = p.accent;
    t->color[TC_CLICK] = p.accent;
    t->color[TC_PAPER] = p.win;             /* a form: the window's ground */
    t->color[TC_INK] = p.text;
    t->color[TC_BUTTON] = p.button;
    t->color[TC_BUTTON_TEXT] = p.button_text;
    t->color[TC_BUTTON_FRAME] = d.kde ? p.border : p.button;     /* (Adwaita's buttons have no frame) */
    t->color[TC_BUTTON_SELECTED] = mix(p.button, p.text, dark ? 180 : 110);  /* pressed */
    t->color[TC_BUTTON_SELECTED_TEXT] = p.button_text;
    t->color[TC_BUTTON_DEFAULT] = d.kde ? p.button : p.accent;   /* (Adwaita's suggested action: the accent) */
    t->color[TC_BUTTON_DEFAULT_TEXT] = d.kde ? p.button_text : p.accent_text;
    t->color[TC_BUTTON_DEFAULT_FRAME] = p.accent;
    t->color[TC_SELECTED] = p.accent;       /* a chosen radio's, a ticked box's */
    t->color[TC_SELECTED_TEXT] = p.accent_text;
    t->color[TC_SCROLL_TROUGH] = mix(p.view, p.text, dark ? 50 : 30);
    t->color[TC_SCROLL_BUTTON] = t->color[TC_SCROLL_TROUGH];
    t->color[TC_SCROLL_THUMB] = mix(p.view, p.text, dark ? 400 : 300);
    t->color[TC_SCROLL_LINE] = mix(p.view, p.text, dark ? 550 : 450);
    t->color[TC_DIALOG_FRAME] = p.border;
    t->color[TC_LIGHT] = dark ? mix(p.button, p.text, 200) : mix(p.button, hex(0xFFFFFF), 700);
    t->color[TC_DARK] = p.border;
    t->color[TC_FM_SELECTION] = p.accent;
    t->color[TC_FM_SIDE] = shade;
    t->color[TC_FM_BAR] = p.bar;
    t->color[TC_FM_PLATE] = mix(p.win, p.accent, 150);
    t->color[TC_FM_LINE] = line;
    t->color[TC_FM_HEAD] = shade;
    t->color[TC_FM_DIM] = p.gray;
    for (int k = 0; k < TC_COUNT; k++)
        t->paint[k].op = THEME_PAINT_VALUE, t->paint[k].a = t->color[k];
    t->accent = p.accent;
    snprintf(t->accent_name, sizeof(t->accent_name), "#%02x%02x%02x", p.accent.r, p.accent.g, p.accent.b);
    t->metric[TM_BOX_STYLE] = 0;
    t->metric[TM_WINDOW_STYLE] = 0;
    t->metric[TM_BEVEL] = 0;                /* flat, as both are */
    t->metric[TM_BUTTON_RADIUS] = d.kde ? 3 : 6;
    t->metric[TM_TROUGH_PATTERN] = 0;
    t->metric[TM_DESKTOP_PATTERN] = 0;
    t->metric[TM_TITLE_LINES] = 0;

    snprintf(t->font[TF_UI].family, sizeof(t->font[TF_UI].family), "Noto Sans");
    if (d.points)                           /* (the desktop's size, its points at the VDI's 96 dpi) */
        t->font[TF_UI].points = (int)(d.points + 0.5);
    t->font[TF_UI].weight = 80;
    t->font[TF_UI].italic = 0;

    t->scheme = dark ? THEME_SCHEME_DARK : THEME_SCHEME_LIGHT;
    snprintf(t->name, sizeof(t->name), "%s-%s", d.kde ? "breeze" : "adwaita", dark ? "dark" : "light");
    snprintf(t->label, sizeof(t->label), "The desktop's (%s, %s)", d.kde ? "Breeze" : "Adwaita", dark ? "dark" : "light");
    t->path[0] = 0;
    if (getenv("AXTRACE")) {
        fprintf(stderr, "AESX11: look %s accent %s font %d pt (%s;%s)\n", t->name, t->accent_name,
                t->font[TF_UI].points, d.from[0] ? d.from + 1 : "nothing read", d.font[0] ? d.font : "");
        fflush(stderr);
    }
}
