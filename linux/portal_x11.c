/* AESXCL for Linux and the BSDs (A8 L4, L5): the desktop portal (xdg-desktop-portal) over D-Bus -- its settings (the
 * look's: look_x11.c) and its file chooser (AESXCL's Open, Save and folder dialogs: the desktop's own).
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * libdbus is loaded when it is there (dlopen: no build dependency); no D-Bus session, no portal, no file chooser in it:
 * -1, and AESXCL takes GemX's own (the AES's file selector).  The file chooser (org.freedesktop.portal.FileChooser,
 * OpenFile or SaveFile) is the program's window's (its parent "x11:XID", modal); its answer comes as the request's
 * Response signal, which is waited for while the shell keeps the program's windows drawn (aesx_modal_pump: what was
 * under the dialog put back; the keys and the mouse not the program's meanwhile).  Its file's URI (file://) is the
 * path, unescaped; its filter is AESXCL's by its name ("Settings (*.ini)|*.ini|All files (*.*)|*.*": each one's
 * patterns; *.* as * -- every file, as Windows means it).
 *
 * AXTRACE=1: "AESX11: portal ..." lines (the dialog asked for, its answer). */
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

typedef struct DBusConnection DBusConnection;
typedef struct DBusMessage DBusMessage;
typedef struct { void *a; void *b; unsigned c : 1; void *d; } DBusError;          /* (libdbus's own layout) */
typedef union { char room[128]; void *align_p; double align_d; } DBusMessageIter;  /* (its 70-odd bytes, and room) */

static struct {
    int tried, ok;
    void (*error_init)(DBusError *);
    void (*error_free)(DBusError *);
    unsigned (*error_is_set)(const DBusError *);
    DBusConnection *(*bus_get_private)(int, DBusError *);
    const char *(*unique_name)(DBusConnection *);
    void (*add_match)(DBusConnection *, const char *, DBusError *);
    void (*set_exit_on_disconnect)(DBusConnection *, unsigned);
    void (*close)(DBusConnection *);
    void (*conn_unref)(DBusConnection *);
    unsigned (*read_write)(DBusConnection *, int);
    DBusMessage *(*pop)(DBusConnection *);
    DBusMessage *(*new_method_call)(const char *, const char *, const char *, const char *);
    DBusMessage *(*send_block)(DBusConnection *, DBusMessage *, int, DBusError *);
    void (*msg_unref)(DBusMessage *);
    unsigned (*is_signal)(DBusMessage *, const char *, const char *);
    const char *(*get_path)(DBusMessage *);
    unsigned (*iter_init)(DBusMessage *, DBusMessageIter *);
    void (*iter_init_append)(DBusMessage *, DBusMessageIter *);
    unsigned (*open_container)(DBusMessageIter *, int, const char *, DBusMessageIter *);
    unsigned (*close_container)(DBusMessageIter *, DBusMessageIter *);
    unsigned (*append_basic)(DBusMessageIter *, int, const void *);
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
    F(error_is_set, "dbus_error_is_set");
    F(bus_get_private, "dbus_bus_get_private");
    F(unique_name, "dbus_bus_get_unique_name");
    F(add_match, "dbus_bus_add_match");
    F(set_exit_on_disconnect, "dbus_connection_set_exit_on_disconnect");
    F(close, "dbus_connection_close");
    F(conn_unref, "dbus_connection_unref");
    F(read_write, "dbus_connection_read_write");
    F(pop, "dbus_connection_pop_message");
    F(new_method_call, "dbus_message_new_method_call");
    F(send_block, "dbus_connection_send_with_reply_and_block");
    F(msg_unref, "dbus_message_unref");
    F(is_signal, "dbus_message_is_signal");
    F(get_path, "dbus_message_get_path");
    F(iter_init, "dbus_message_iter_init");
    F(iter_init_append, "dbus_message_iter_init_append");
    F(open_container, "dbus_message_iter_open_container");
    F(close_container, "dbus_message_iter_close_container");
    F(append_basic, "dbus_message_iter_append_basic");
    F(iter_type, "dbus_message_iter_get_arg_type");
    F(iter_recurse, "dbus_message_iter_recurse");
    F(iter_basic, "dbus_message_iter_get_basic");
    F(iter_next, "dbus_message_iter_next");
#undef F
    db.ok = 1;
    return 1;
}

static DBusConnection *bus(void)
{
    if (!getenv("DBUS_SESSION_BUS_ADDRESS") || !dbus_load())
        return NULL;
    DBusError e;
    db.error_init(&e);
    DBusConnection *c = db.bus_get_private(0 /* DBUS_BUS_SESSION */, &e);
    db.error_free(&e);
    if (c)
        db.set_exit_on_disconnect(c, 0);
    return c;
}

static void bus_end(DBusConnection *c)
{
    db.close(c);
    db.conn_unref(c);
}

static int tracing(void)
{
    return getenv("AXTRACE") != NULL;
}

/* ---- settings (look_x11.c's) ---------------------------------------------------------------------------------- */

/* Settings.Read(org.freedesktop.appearance, key): its value, through the variants it comes in (Read's v of a v) */
static int setting(DBusConnection *c, const char *key, DBusMessageIter *it, DBusMessage **reply)
{
    DBusMessage *m = db.new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                        "org.freedesktop.portal.Settings", "Read");
    if (!m)
        return 0;
    DBusMessageIter a;
    const char *ns = "org.freedesktop.appearance";
    db.iter_init_append(m, &a);
    db.append_basic(&a, 's', &ns);
    db.append_basic(&a, 's', &key);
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

/* the appearance: its colour scheme (0 none, 1 dark, 2 light; -1 not known) and its accent (rgb 0..1: 1 given) */
int axl_portal_appearance(int *scheme, double rgb[3])
{
    *scheme = -1;
    DBusConnection *c = bus();
    if (!c)
        return 0;
    DBusMessageIter it;
    DBusMessage *r = NULL;
    if (setting(c, "color-scheme", &it, &r) == 'u') {
        uint32_t v = 0;
        db.iter_basic(&it, &v);
        *scheme = (int)v;
    }
    if (r)
        db.msg_unref(r), r = NULL;
    int accent = 0;
    if (setting(c, "accent-color", &it, &r) == 'r') {
        DBusMessageIter s;
        double v[3] = { -1, -1, -1 };
        db.iter_recurse(&it, &s);
        for (int k = 0; k < 3 && db.iter_type(&s) == 'd'; k++, db.iter_next(&s))
            db.iter_basic(&s, &v[k]);
        if (v[0] >= 0 && v[0] <= 1 && v[1] >= 0 && v[1] <= 1 && v[2] >= 0 && v[2] <= 1)
            rgb[0] = v[0], rgb[1] = v[1], rgb[2] = v[2], accent = 1;
    }
    if (r)
        db.msg_unref(r);
    bus_end(c);
    return accent;
}

/* ---- the file chooser ------------------------------------------------------------------------------------------ */

unsigned long aesx_top_xid(void);           /* aes_x11.c: the program's top window */
void aesx_modal_pump(void);                 /* aes_x11.c: its windows kept drawn, input not the program's */

/* an option of a{sv}: its entry (e) and its variant (var) opened, then closed */
static void opt_begin(DBusMessageIter *dict, const char *key, const char *sig, DBusMessageIter *e, DBusMessageIter *var)
{
    db.open_container(dict, 'e', NULL, e);
    db.append_basic(e, 's', &key);
    db.open_container(e, 'v', sig, var);
}

static void opt_end(DBusMessageIter *dict, DBusMessageIter *e, DBusMessageIter *var)
{
    db.close_container(e, var);
    db.close_container(dict, e);
}

static void opt_string(DBusMessageIter *dict, const char *key, const char *v)
{
    DBusMessageIter e, var;
    opt_begin(dict, key, "s", &e, &var);
    db.append_basic(&var, 's', &v);
    opt_end(dict, &e, &var);
}

static void opt_bool(DBusMessageIter *dict, const char *key, int v)
{
    DBusMessageIter e, var;
    uint32_t b = v != 0;
    opt_begin(dict, key, "b", &e, &var);
    db.append_basic(&var, 'b', &b);
    opt_end(dict, &e, &var);
}

static void opt_bytes(DBusMessageIter *dict, const char *key, const char *s)       /* (a path: ay, NUL-ended) */
{
    DBusMessageIter e, var, arr;
    opt_begin(dict, key, "ay", &e, &var);
    db.open_container(&var, 'a', "y", &arr);
    for (const char *p = s;; p++) {
        unsigned char y = (unsigned char)*p;
        db.append_basic(&arr, 'y', &y);
        if (!*p)
            break;
    }
    db.close_container(&var, &arr);
    opt_end(dict, &e, &var);
}

/* AESXCL's filter, its N-th part (0 up): its name, its patterns (';' between) */
static int filter_part(const char *f, int n, char *name, size_t nroom, char *pats, size_t proom)
{
    for (int i = 0; f && *f; i++) {
        const char *bar = strchr(f, '|');
        if (!bar)
            return 0;
        const char *end = strchr(bar + 1, '|');
        size_t pn = end ? (size_t)(end - bar - 1) : strlen(bar + 1);
        if (i == n) {
            snprintf(name, nroom, "%.*s", (int)(bar - f), f);
            snprintf(pats, proom, "%.*s", (int)pn, bar + 1);
            return 1;
        }
        f = end ? end + 1 : bar + 1 + pn;
    }
    return 0;
}

/* (sa(us)): a filter's name and its globs (0: a glob) */
static void filter_struct(DBusMessageIter *into, const char *name, char *pats)
{
    DBusMessageIter st, arr;
    db.open_container(into, 'r', NULL, &st);
    db.append_basic(&st, 's', &name);
    db.open_container(&st, 'a', "(us)", &arr);
    for (char *p = strtok(pats, ";"); p; p = strtok(NULL, ";")) {
        while (*p == ' ')
            p++;
        const char *glob = !strcmp(p, "*.*") ? "*" : p;
        DBusMessageIter g;
        uint32_t kind = 0;
        db.open_container(&arr, 'r', NULL, &g);
        db.append_basic(&g, 'u', &kind);
        db.append_basic(&g, 's', &glob);
        db.close_container(&arr, &g);
    }
    db.close_container(&st, &arr);
    db.close_container(into, &st);
}

static void opt_filters(DBusMessageIter *dict, const char *filter, int index)
{
    char name[128], pats[256];
    if (!filter || !filter_part(filter, 0, name, sizeof(name), pats, sizeof(pats)))
        return;
    DBusMessageIter e, var, arr;
    opt_begin(dict, "filters", "a(sa(us))", &e, &var);
    db.open_container(&var, 'a', "(sa(us))", &arr);
    for (int i = 0; filter_part(filter, i, name, sizeof(name), pats, sizeof(pats)); i++)
        filter_struct(&arr, name, pats);
    db.close_container(&var, &arr);
    opt_end(dict, &e, &var);
    if (index > 0 && filter_part(filter, index - 1, name, sizeof(name), pats, sizeof(pats))) {
        opt_begin(dict, "current_filter", "(sa(us))", &e, &var);
        filter_struct(&var, name, pats);
        opt_end(dict, &e, &var);
    }
}

static int hexval(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

/* a file:// URI's path, its %XX unescaped: 1 */
static int uri_path(const char *uri, char *path, int room)
{
    if (strncmp(uri, "file://", 7))
        return 0;
    const char *s = uri + 7;
    if (*s != '/')                          /* (file://host/path: the host's part skipped) */
        s = strchr(s, '/');
    if (!s)
        return 0;
    int n = 0;
    for (; *s && n < room - 1; s++) {
        if (*s == '%' && hexval(s[1]) >= 0 && hexval(s[2]) >= 0) {
            path[n++] = (char)(hexval(s[1]) * 16 + hexval(s[2]));
            s += 2;
        } else
            path[n++] = *s;
    }
    path[n] = 0;
    return 1;
}

static int is_dir(const char *p)
{
    struct stat st;
    return p && *p && !stat(p, &st) && S_ISDIR(st.st_mode);
}

/* kind 0 open, 1 save, 2 a folder: 1 chosen (path; *filter_index the filter the person had, 1 up), 0 cancelled,
 * -1 no portal's file chooser (the caller's own then) */
int aesx_file_dialog(int kind, const char *title, const char *filter, int *filter_index, const char *file_name,
                     const char *initial_dir, char *path, int room)
{
    if (getenv("AXL_PORTAL") && !strcmp(getenv("AXL_PORTAL"), "0"))
        return -1;
    DBusConnection *c = bus();
    if (!c)
        return -1;
    char token[32], want[256], match[400], parent[32];
    snprintf(token, sizeof(token), "axl%ld_%ld", (long)getpid(), (long)time(NULL) % 100000);
    const char *me = db.unique_name(c);
    char sender[96];
    snprintf(sender, sizeof(sender), "%s", me && *me == ':' ? me + 1 : me ? me : "");
    for (char *p = sender; *p; p++)
        if (*p == '.')
            *p = '_';
    snprintf(want, sizeof(want), "/org/freedesktop/portal/desktop/request/%s/%s", sender, token);
    snprintf(match, sizeof(match), "type='signal',interface='org.freedesktop.portal.Request',member='Response',path='%s'",
             want);
    DBusError e;
    db.error_init(&e);
    db.add_match(c, match, &e);
    db.error_free(&e);

    DBusMessage *m = db.new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                        "org.freedesktop.portal.FileChooser", kind == 1 ? "SaveFile" : "OpenFile");
    unsigned long xid = aesx_top_xid();
    snprintf(parent, sizeof(parent), xid ? "x11:%lx" : "", xid);
    const char *t = title && *title ? title : kind == 1 ? "Save" : kind == 2 ? "Select a folder" : "Open";
    const char *pp = parent;
    DBusMessageIter a, dict;
    db.iter_init_append(m, &a);
    db.append_basic(&a, 's', &pp);
    db.append_basic(&a, 's', &t);
    db.open_container(&a, 'a', "{sv}", &dict);
    opt_string(&dict, "handle_token", token);
    opt_bool(&dict, "modal", 1);
    if (kind == 2)
        opt_bool(&dict, "directory", 1);
    if (kind != 2)
        opt_filters(&dict, filter, filter_index ? *filter_index : 0);
    const char *base = file_name ? strrchr(file_name, '/') : NULL;
    base = base ? base + 1 : file_name;
    if (kind == 1 && base && *base)
        opt_string(&dict, "current_name", base);
    char dir[512] = "";
    if (is_dir(initial_dir))
        snprintf(dir, sizeof(dir), "%s", initial_dir);
    else if (file_name && base && base != file_name)
        snprintf(dir, sizeof(dir), "%.*s", (int)(base - file_name - 1), file_name);
    if (is_dir(dir))
        opt_bytes(&dict, "current_folder", dir);
    db.close_container(&a, &dict);

    db.error_init(&e);
    DBusMessage *r = db.send_block(c, m, 5000, &e);
    db.msg_unref(m);
    if (!r || db.error_is_set(&e)) {        /* (no portal, or none with a file chooser) */
        if (tracing())
            fprintf(stderr, "AESX11: portal: no file chooser (%s)\n", e.a ? (const char *)e.a : "no answer");
        db.error_free(&e);
        if (r)
            db.msg_unref(r);
        bus_end(c);
        return -1;
    }
    db.error_free(&e);
    char handle[256];
    snprintf(handle, sizeof(handle), "%s", want);
    DBusMessageIter it;
    if (db.iter_init(r, &it) && db.iter_type(&it) == 'o') {
        const char *h = NULL;
        db.iter_basic(&it, &h);
        if (h)
            snprintf(handle, sizeof(handle), "%s", h);     /* (an older portal's own path) */
    }
    db.msg_unref(r);
    if (strcmp(handle, want)) {
        snprintf(match, sizeof(match),
                 "type='signal',interface='org.freedesktop.portal.Request',member='Response',path='%s'", handle);
        db.error_init(&e);
        db.add_match(c, match, &e);
        db.error_free(&e);
    }
    if (tracing())
        fprintf(stderr, "AESX11: portal %s \"%s\" (parent %s)\n", kind == 1 ? "save" : kind == 2 ? "folder" : "open", t,
                parent[0] ? parent : "none");

    int result = -2;
    path[0] = 0;
    while (result == -2) {
        if (!db.read_write(c, 30)) {        /* (the bus gone) */
            result = -1;
            break;
        }
        DBusMessage *s;
        while (result == -2 && (s = db.pop(c))) {
            const char *sp = db.get_path(s);
            if (db.is_signal(s, "org.freedesktop.portal.Request", "Response") && sp && !strcmp(sp, handle) &&
                db.iter_init(s, &it) && db.iter_type(&it) == 'u') {
                uint32_t code = 2;
                db.iter_basic(&it, &code);
                result = 0;
                if (code == 0 && db.iter_next(&it) && db.iter_type(&it) == 'a') {
                    DBusMessageIter arr;
                    db.iter_recurse(&it, &arr);
                    for (; db.iter_type(&arr) == 'e'; db.iter_next(&arr)) {
                        DBusMessageIter ent, v;
                        const char *key = NULL;
                        db.iter_recurse(&arr, &ent);
                        db.iter_basic(&ent, &key);
                        db.iter_next(&ent);
                        db.iter_recurse(&ent, &v);
                        if (key && !strcmp(key, "uris") && db.iter_type(&v) == 'a') {
                            DBusMessageIter u;
                            db.iter_recurse(&v, &u);
                            const char *uri = NULL;
                            if (db.iter_type(&u) == 's') {
                                db.iter_basic(&u, &uri);
                                if (uri && uri_path(uri, path, room))
                                    result = 1;
                            }
                        } else if (key && !strcmp(key, "current_filter") && db.iter_type(&v) == 'r' && filter &&
                                   filter_index) {
                            DBusMessageIter st;
                            const char *fname = NULL;
                            db.iter_recurse(&v, &st);
                            db.iter_basic(&st, &fname);
                            char name[128], pats[256];
                            for (int i = 0; fname && filter_part(filter, i, name, sizeof(name), pats, sizeof(pats)); i++)
                                if (!strcmp(name, fname))
                                    *filter_index = i + 1;
                        }
                    }
                }
                if (tracing())
                    fprintf(stderr, "AESX11: portal answer %u%s%s\n", code, result == 1 ? " " : "", result == 1 ? path : "");
            }
            db.msg_unref(s);
        }
        aesx_modal_pump();
    }
    bus_end(c);
    return result;
}
