/* AESXCL (A3d): the dialogs -- TOpenDialog, TSaveDialog, TColorDialog and TFontDialog as the system's own (Windows:
 * spike\dialogs_win.c; elsewhere the AES's file selector until each system's shell has its own); TFindDialog and
 * TReplaceDialog as AESXCL forms, modeless as the VCL's are; ShowMessage and MessageDlg as the system's message
 * box (the AES's alert where there is none); InputQuery as an AESXCL form.
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <sys/stat.h>
#include <unistd.h>
#endif
#include "ax_int.h"
#include "look.h"

#ifdef AESXCL_GDI
int aesw_file_dialog(int save, const char *title, const char *filter, int *filter_index, const char *initial_dir,
                     const char *def_ext, int options, char *path, int room);
int aesw_color_dialog(uint32_t *rgb);
extern uint32_t aesw_custom_colors[16];     /* the colour dialog's own; how it opens (AX_CD*) */
extern int aesw_color_options;
extern int aesw_font_least, aesw_font_greatest, aesw_font_effects;
int aesw_folder_dialog(const char *title, const char *initial_dir, char *path, int room);
int aesw_font_dialog(char *name, int room, int *size, int *style, int mono);
int aesw_message_box(const char *text, const char *caption, int type, int buttons);
extern uint32_t *(*aesw_picture)(const char *path, int *w, int *h);     /* (A13) what the file dialog's preview reads with */
#endif
#ifdef AESXCL_X11                           /* (A8 L5) the desktop portal's file chooser: 1, 0 cancelled, -1 none */
int aesx_file_dialog(int kind, const char *title, const char *filter, int *filter_index, const char *file_name,
                     const char *initial_dir, char *path, int room);
#endif
#if !defined(_WIN32)                        /* (A7b) GemX's AES's own: ax_dialogs_gemx.c */
#define AX_SHELL_DIALOGS
int aesw_color_dialog(uint32_t *rgb);
int aesw_folder_dialog(const char *title, const char *initial_dir, char *path, int room);
int aesw_font_dialog(char *name, int room, int *size, int *style, int mono);
#elif defined(AESXCL_GDI)
#define AX_SHELL_DIALOGS
#endif

#ifdef _WIN32                               /* (spike\dialogs_win.c) */
int aesw_find_dialog(void *who, int replace, const char *find, const char *with, int options);
void aesw_find_close(void *who, int forget);
int aesw_find_next(void **who, int *options, char *find, char *with, int room);
#endif

struct dlgdata {
    char *file_name, *filter, *initial_dir, *def_ext, *title;
    int filter_index, options;
    uint32_t color;
    char font_name[64];
    int font_size, font_style;
    int font_mono;                          /* (B14a) fixed-pitch fonts only */
    char *files;                            /* those chosen, one a line, when more than one may be */
    uint32_t custom[16];
    int font_least, font_greatest, font_effects;
    char *find_text, *replace_text;
    int find_options;
    AxControl *form;                        /* a find or replace dialog's */
    char lang[32];                          /*   made in that language (A6d) */
};

static int is_dialog(const AxControl *c)
{
    return c && c->kind >= AX_OPENDIALOG && c->kind <= AX_REPLACEDIALOG;
}

static struct dlgdata *dlg(const AxControl *c)
{
    return is_dialog(c) ? c->ud : NULL;
}

static void set_str(char **p, const char *s)
{
    free(*p);
    *p = ax_strdup(s ? s : "");
}

void ax_nonvisual_init(AxControl *c)
{
    if (is_dialog(c)) {
        struct dlgdata *d = calloc(1, sizeof(*d));
        d->file_name = ax_strdup(""), d->filter = ax_strdup(""), d->initial_dir = ax_strdup("");
        d->def_ext = ax_strdup(""), d->title = ax_strdup(""), d->find_text = ax_strdup(""), d->replace_text = ax_strdup("");
        d->filter_index = 1, d->find_options = AX_FRDOWN, d->font_effects = 1;
        for (int i = 0; i < 16; i++)
            d->custom[i] = AX_CLNONE;
        if (c->kind == AX_COLORDIALOG)
            d->options = AX_CDFULLOPEN;
        short pts;
        ax_ui_font(&pts);
        snprintf(d->font_name, sizeof(d->font_name), "%s", look()->font[TF_UI].family);
        d->font_size = pts;
        if (c->kind == AX_OPENDIALOG)
            d->options = AX_OFFILEMUSTEXIST | AX_OFPATHMUSTEXIST;
        c->ud = d;
    } else if (c->kind == AX_IMAGELIST) {
        ax_images_init(c);
    }
    c->image_index = -1;
}

void ax_nonvisual_fini(AxControl *c)
{
    struct dlgdata *d = dlg(c);
    if (d) {
#ifdef _WIN32
        aesw_find_close(c, 1);
#endif
        free(d->file_name), free(d->filter), free(d->initial_dir), free(d->def_ext), free(d->title);
        free(d->find_text), free(d->replace_text), free(d->files);
        /* (a find dialog's form goes with the forms, ax_done) */
        free(d);
        c->ud = NULL;
    } else if (c->kind == AX_IMAGELIST) {
        ax_images_fini(c);
    }
}

static AxControl *put(AxKind k, AxControl *p, const char *name, const char *caption, int l, int t, int w, int h)
{
    AxControl *c = ax_create(k, p, name);
    if (caption)
        ax_set_caption(c, caption);
    ax_set_bounds(c, l, t, w < 0 ? ax_width(c) : w, h < 0 ? ax_height(c) : h);
    return c;
}

/* ---- find and replace: Windows's own; on the other systems AESXCL forms ------------------------------------- */

#ifdef _WIN32
void ax_find_deliver(void)                  /* what was pressed in them */
{
    void *who;
    int options;
    char find[2048], with[2048];
    while (aesw_find_next(&who, &options, find, with, sizeof(find))) {
        struct dlgdata *d = ((AxControl *)who)->ud;
        set_str(&d->find_text, find), set_str(&d->replace_text, with);
        d->find_options = options & (AX_FRDOWN | AX_FRWHOLEWORD | AX_FRMATCHCASE | AX_FRREPLACE | AX_FRREPLACEALL);
        ax_fire(who, options & (AX_FRREPLACE | AX_FRREPLACEALL) ? EV_REPLACE : EV_FIND);
    }
}

static void fd_show(AxControl *c)
{
    struct dlgdata *d = c->ud;
    aesw_find_dialog(c, c->kind == AX_REPLACEDIALOG, d->find_text, d->replace_text, d->find_options);
}

void ax_close_dialog(AxControl *c)
{
    if (dlg(c))
        aesw_find_close(c, 0);
}
#else
void ax_find_deliver(void) { }

static void fd_take(AxControl *c)            /* the form's fields into the dialog's properties */
{
    struct dlgdata *d = c->ud;
    AxControl *f = d->form;
    set_str(&d->find_text, ax_text(ax_find(f, "FindEdit")));
    AxControl *re = ax_find(f, "ReplaceEdit");
    if (re)
        set_str(&d->replace_text, ax_text(re));
    int o = 0;
    if (ax_checked(ax_find(f, "WholeWord")))
        o |= AX_FRWHOLEWORD;
    if (ax_checked(ax_find(f, "MatchCase")))
        o |= AX_FRMATCHCASE;
    AxControl *down = ax_find(f, "Down");
    if (!down || ax_checked(down))
        o |= AX_FRDOWN;
    d->find_options = o;
}

static void FindNextClick(AxControl *s, void *data)
{
    AxControl *c = data;
    (void)s;
    fd_take(c);
    ax_fire(c, EV_FIND);
}

static void ReplaceClick(AxControl *s, void *data)
{
    AxControl *c = data;
    struct dlgdata *d = c->ud;
    fd_take(c);
    d->find_options |= !strcmp(ax_name(s), "ReplaceAllButton") ? AX_FRREPLACEALL : AX_FRREPLACE;
    ax_fire(c, EV_REPLACE);
}

static void CancelClick(AxControl *s, void *data)
{
    (void)s;
    ax_close_dialog(data);
}

static void fd_make(AxControl *c)
{
    struct dlgdata *d = c->ud;
    int rep = c->kind == AX_REPLACEDIALOG;
    AxControl *f = ax_create(AX_FORM, NULL, rep ? "ReplaceDialog" : "FindDialog");
    d->form = f;
    ax_set_caption(f, ax_tr(rep ? "AX_REPLACE_TITLE" : "AX_FIND_TITLE"));
    ax_set_border_style(f, AX_BSDIALOG);
    ax_set_form_position(f, AX_POMAINFORMCENTER);
    ax_set_client_size(f, 400, rep ? 150 : 120);
    AxControl *l = put(AX_LABEL, f, "FindLabel", ax_tr("AX_FIND_WHAT"), 10, 14, -1, -1);
    AxControl *e = put(AX_EDIT, f, "FindEdit", NULL, 100, 10, 186, 23);
    ax_set_focus_control(l, e);
    int y = 44;
    if (rep) {
        l = put(AX_LABEL, f, "ReplaceLabel", ax_tr("AX_REPLACE_WITH"), 10, 48, -1, -1);
        e = put(AX_EDIT, f, "ReplaceEdit", NULL, 100, 44, 186, 23);
        ax_set_focus_control(l, e);
        y = 80;
    }
    put(AX_CHECKBOX, f, "WholeWord", ax_tr("AX_WHOLE_WORD"), 10, y, 170, 20);
    put(AX_CHECKBOX, f, "MatchCase", ax_tr("AX_MATCH_CASE"), 10, y + 24, 170, 20);
    if (!rep) {
        AxControl *g = put(AX_GROUPBOX, f, "Direction", ax_tr("AX_DIRECTION"), 186, 40, 100, 66);
        put(AX_RADIOBUTTON, g, "Up", ax_tr("AX_UP"), 10, 20, 80, 20);
        put(AX_RADIOBUTTON, g, "Down", ax_tr("AX_DOWN"), 10, 40, 80, 20);
    }
    AxControl *b = put(AX_BUTTON, f, "FindNextButton", ax_tr("AX_FIND_NEXT"), 300, 10, 90, 26);
    ax_set_default(b, 1);
    ax_on_click(b, FindNextClick, c);
    int by = 42;
    if (rep) {
        b = put(AX_BUTTON, f, "ReplaceButton", ax_tr("AX_REPLACE"), 300, by, 90, 26);
        ax_on_click(b, ReplaceClick, c);
        b = put(AX_BUTTON, f, "ReplaceAllButton", ax_tr("AX_REPLACE_ALL"), 300, by + 32, 90, 26);
        ax_on_click(b, ReplaceClick, c);
        by += 64;
    }
    b = put(AX_BUTTON, f, "CancelButton", ax_tr("AX_CANCEL"), 300, by, 90, 26);
    ax_set_cancel(b, 1);
    ax_on_click(b, CancelClick, c);
}

static void fd_show(AxControl *c)
{
    struct dlgdata *d = c->ud;
    if (d->form && strcmp(d->lang, ax_language())) {  /* (the language changed: its words made again) */
        ax_free(d->form);
        d->form = NULL;
    }
    if (!d->form) {
        fd_make(c);
        snprintf(d->lang, sizeof(d->lang), "%s", ax_language());
    }
    AxControl *f = d->form;
    ax_set_text(ax_find(f, "FindEdit"), d->find_text);
    AxControl *re = ax_find(f, "ReplaceEdit");
    if (re)
        ax_set_text(re, d->replace_text);
    ax_set_checked(ax_find(f, "WholeWord"), (d->find_options & AX_FRWHOLEWORD) != 0);
    ax_set_checked(ax_find(f, "MatchCase"), (d->find_options & AX_FRMATCHCASE) != 0);
    AxControl *down = ax_find(f, "Down");
    if (down)
        ax_set_checked((d->find_options & AX_FRDOWN) ? down : ax_find(f, "Up"), 1);
    ax_show(f);
    ax_set_focus(ax_find(f, "FindEdit"));
}

void ax_close_dialog(AxControl *c)
{
    struct dlgdata *d = dlg(c);
    if (d && d->form)
        ax_hide(d->form);
}
#endif

/* ---- Execute ---------------------------------------------------------------------------------------------- */

#ifndef AESXCL_GDI
#ifdef _WIN32
#define FSEP '\\'
#define FSEPS "\\"
#define FALL "*.*"
#else                                       /* GemX's: the system's paths, '/' between folders (its fsel.c) */
#define FSEP '/'
#define FSEPS "/"
#define FALL "*"
#endif
/* the filter's pattern by its index, 1 up ("Text files (*.txt)|*.txt|All files|*"); the first of "*.c;*.h" */
static void filter_mask(const struct dlgdata *d, char *out, size_t room)
{
    snprintf(out, room, FALL);
    const char *s = d->filter;
    int want = d->filter_index > 0 ? d->filter_index : 1;
    for (int i = 1, part = 0; s && *s; part++) {
        const char *bar = strchr(s, '|');
        size_t n = bar ? (size_t)(bar - s) : strlen(s);
        if (part & 1) {
            if (i == want) {
                size_t k = strcspn(s, ";|");
                if (k > 0 && k < room)
                    memcpy(out, s, k), out[k] = 0;
                return;
            }
            i++;
        }
        s = bar ? bar + 1 : s + n;
    }
}

#ifdef __EMSCRIPTEN__
/* (A10 W4) a web page's: the browser's own -- open: its file picker, the file copied into the page; save: its save
 * picker (the file written back as the program closes it) or a download (web\files_web.c, web\shell.html) */
int axw_file_dialog(int save, const char *title, const char *filter, int filter_index, const char *file_name,
                    char *path, int room);
#endif

/* the AES's file selector (GEM's path: a folder and a pattern) */
static int fsel_dialog(struct dlgdata *d, int save)
{
#ifdef __EMSCRIPTEN__
    {
        char got[1024];
        if (!axw_file_dialog(save, d->title, d->filter, d->filter_index, d->file_name, got, sizeof(got)))
            return 0;
        set_str(&d->file_name, got);
        return 1;
    }
#endif
    char path[512], file[256] = "", mask[64];
    filter_mask(d, mask, sizeof(mask));
    char dir[400];
    snprintf(dir, sizeof(dir), "%s", d->initial_dir);
#if !defined(_WIN32)
    struct stat st;                         /* none, or no folder (a Windows path): the current folder, the VCL's */
    if ((!dir[0] || stat(dir, &st) != 0 || !S_ISDIR(st.st_mode)) && !getcwd(dir, sizeof(dir)))
        dir[0] = 0;
#endif
    size_t dl = strlen(dir);
    snprintf(path, sizeof(path), "%s%s%s", dir, dl && dir[dl - 1] != FSEP ? FSEPS : "", mask);
    const char *slash = strrchr(d->file_name, FSEP);
    snprintf(file, sizeof(file), "%s", slash ? slash + 1 : d->file_name);
    short button = 0;
    fsel_exinput(path, file, &button, d->title[0] ? d->title : NULL);
    if (!button)
        return 0;
    char *star = strrchr(path, FSEP);
    if (star)
        star[1] = 0;
    else
        path[0] = 0;                        /* (the current folder's: the name alone) */
    char full[800];
    snprintf(full, sizeof(full), "%s%s", path, file);
    set_str(&d->file_name, full);
    return 1;
}
#endif

int ax_execute(AxControl *c)
{
    struct dlgdata *d = dlg(c);
    if (!d)
        return 0;
    /* (AXTRACE) the system's dialog about to be up: a test answers it (GemX's ax0: dlg:1 Return, dlg:2 Escape) */
    if (c->kind != AX_FINDDIALOG && c->kind != AX_REPLACEDIALOG)    /* (those two: AESXCL's forms, traced as forms) */
        ax_trace("dialog %s %s", ax_trace_name(c), c->kind == AX_COLORDIALOG ? "color"
                 : c->kind == AX_FONTDIALOG ? "font" : c->kind == AX_SAVEDIALOG ? "save"
                 : c->variant == VAR_FOLDERDIALOG ? "folder" : "open");
    switch (c->kind) {
    case AX_OPENDIALOG:
    case AX_SAVEDIALOG: {
#ifdef AESXCL_GDI
        static char path[65536];            /* (many files: a line each) */
        snprintf(path, 4096, "%s", d->file_name);
        if (c->variant == VAR_FOLDERDIALOG) {   /* TSelectDirectoryDialog (ax_desc.c): a folder */
            if (!aesw_folder_dialog(d->title, d->initial_dir, path, sizeof(path)))
                return 0;
            set_str(&d->file_name, path);
            return 1;
        }
        aesw_picture = ax_load_argb;
        if (!aesw_file_dialog(c->kind == AX_SAVEDIALOG, d->title, d->filter, &d->filter_index, d->initial_dir,
                              d->def_ext, d->options, path, sizeof(path)))
            return 0;
        if (d->options & AX_OFALLOWMULTISELECT) {
            set_str(&d->files, path);
            path[strcspn(path, "\n")] = 0;
        }
        set_str(&d->file_name, path);
        return 1;
#else
#ifdef __EMSCRIPTEN__
        if (c->variant == VAR_FOLDERDIALOG) {   /* (A10 W8) a web page's: the browser's folder picker, the folder
                                                 * copied into the page (web\files_web.c, web\shell.html) */
            char got[1024];
            if (!axw_file_dialog(2, d->title, "", 0, d->file_name, got, sizeof(got)))
                return 0;
            set_str(&d->file_name, got);
            return 1;
        }
#endif
#ifdef AESXCL_X11
        {                                   /* (A8 L5) Linux's, the BSDs': the desktop's own -- the portal's file chooser
                                             * (linux\portal_x11.c); none there: GemX's, below */
            char got[4096];
            int r = aesx_file_dialog(c->variant == VAR_FOLDERDIALOG ? 2 : c->kind == AX_SAVEDIALOG, d->title, d->filter,
                                     &d->filter_index, d->file_name, d->initial_dir, got, sizeof(got));
            if (r >= 0) {
                if (r)
                    set_str(&d->file_name, got);
                return r;
            }
        }
#endif
#ifdef AX_SHELL_DIALOGS
        if (c->variant == VAR_FOLDERDIALOG) {   /* (GemX) */
            char path[1024];
            snprintf(path, sizeof(path), "%s", d->file_name);
            if (!aesw_folder_dialog(d->title, d->initial_dir, path, sizeof(path)))
                return 0;
            set_str(&d->file_name, path);
            return 1;
        }
#endif
        while (fsel_dialog(d, c->kind == AX_SAVEDIALOG)) {
            char ask[1200];
            struct stat st;
            int save = c->kind == AX_SAVEDIALOG, there;
            if (!(d->options & AX_OFASK) || !(d->options & (save ? AX_OFOVERWRITEPROMPT : AX_OFFILEMUSTEXIST)))
                return 1;
            there = stat(d->file_name, &st) == 0;
            if (there != save)
                return 1;
            if (save) {
                snprintf(ask, sizeof(ask), ax_tr("AX_OVERWRITE"), d->file_name);
                if (ax_message_dlg(ask, AX_MTCONFIRMATION, AX_MBYES | AX_MBNO) == AX_MRYES)
                    return 1;
            } else {
                snprintf(ask, sizeof(ask), ax_tr("AX_NO_FILE"), d->file_name);
                ax_message_dlg(ask, AX_MTWARNING, AX_MBOK);
            }
        }
        return 0;
#endif
    }
    case AX_COLORDIALOG:
#ifdef AESXCL_GDI
        memcpy(aesw_custom_colors, d->custom, sizeof(d->custom));
        aesw_color_options = d->options;
        if (!aesw_color_dialog(&d->color))
            return 0;
        memcpy(d->custom, aesw_custom_colors, sizeof(d->custom));
        return 1;
#elif defined(AX_SHELL_DIALOGS)
        return aesw_color_dialog(&d->color);
#else
        return 0;
#endif
    case AX_FONTDIALOG:
#ifdef AESXCL_GDI
        aesw_font_least = d->font_least, aesw_font_greatest = d->font_greatest, aesw_font_effects = d->font_effects;
#endif
#ifdef AX_SHELL_DIALOGS
        return aesw_font_dialog(d->font_name, sizeof(d->font_name), &d->font_size, &d->font_style,
                                d->font_mono || (d->options & AX_FDFIXEDPITCHONLY));
#else
        return 0;
#endif
    case AX_FINDDIALOG:
    case AX_REPLACEDIALOG:
        fd_show(c);
        return 1;
    default:
        return 0;
    }
}

void ax_set_file_name(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->file_name, s); }
const char *ax_file_name(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->file_name : ""; }
void ax_set_filter(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->filter, s); }
void ax_set_filter_index(AxControl *c, int i) { struct dlgdata *d = dlg(c); if (d) d->filter_index = i; }
int ax_filter_index(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->filter_index : 0; }
void ax_set_initial_dir(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->initial_dir, s); }
void ax_set_default_ext(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->def_ext, s); }
void ax_set_title(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->title, s); }
void ax_set_options(AxControl *c, int o) { struct dlgdata *d = dlg(c); if (d) d->options = o; }
int ax_options(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->options : 0; }

/* the files chosen: the lines, or the one there is */
static const char *files(const AxControl *c)
{
    struct dlgdata *d = dlg(c);
    if (!d)
        return "";
    size_t n = strlen(d->file_name);        /* (FileName set since: that one) */
    int same = d->files && !strncmp(d->files, d->file_name, n) && (d->files[n] == '\n' || !d->files[n]);
    return (d->options & AX_OFALLOWMULTISELECT) && same ? d->files : d->file_name;
}

int ax_file_count(const AxControl *c)
{
    const char *s = files(c);
    int n = *s != 0;
    for (; *s; s++)
        n += *s == '\n';
    return n;
}

const char *ax_file_at(const AxControl *c, int i)
{
    static char one[4096];
    const char *s = files(c);
    while (i-- > 0 && *s) {
        s += strcspn(s, "\n");
        s += *s == '\n';
    }
    snprintf(one, sizeof(one), "%.*s", (int)strcspn(s, "\n"), s);
    return one;
}

void ax_set_custom_color(AxControl *c, int i, uint32_t rgb) { struct dlgdata *d = dlg(c); if (d && i >= 0 && i < 16) d->custom[i] = rgb; }
uint32_t ax_custom_color(const AxControl *c, int i) { struct dlgdata *d = dlg(c); return d && i >= 0 && i < 16 ? d->custom[i] : AX_CLNONE; }

void ax_set_font_limits(AxControl *c, int least, int greatest, int effects)
{
    struct dlgdata *d = dlg(c);
    if (d)
        d->font_least = least, d->font_greatest = greatest, d->font_effects = effects;
}
/* a colour dialog's Color; another control's (A6b: ax_font.c) */
void ax_set_color(AxControl *c, uint32_t rgb) { struct dlgdata *d = dlg(c); if (d) d->color = rgb & 0xFFFFFF; else ax_ctl_set_color(c, rgb); }
uint32_t ax_color(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->color : ax_ctl_color(c); }

/* a font dialog's Font; another control's (A6b: ax_font.c) */
void ax_set_font(AxControl *c, const char *name, int size, int style)
{
    struct dlgdata *d = dlg(c);
    if (!d) {
        ax_ctl_set_font(c, name, size, style);
        return;
    }
    if (name)
        snprintf(d->font_name, sizeof(d->font_name), "%s", name);
    if (size > 0)
        d->font_size = size;
    d->font_style = style;
}

void ax_set_font_mono(AxControl *c, int on) { struct dlgdata *d = dlg(c); if (d) d->font_mono = on != 0; }
int ax_font_mono(const AxControl *c) { struct dlgdata *d = dlg(c); return d && (d->font_mono || (d->options & AX_FDFIXEDPITCHONLY)); }
const char *ax_font_name(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->font_name : ax_ctl_font_name(c); }
int ax_font_size(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->font_size : ax_ctl_font_size(c); }
int ax_font_style(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->font_style : ax_ctl_font_style(c); }
void ax_set_find_text(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->find_text, s); }
const char *ax_find_text(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->find_text : ""; }
void ax_set_replace_text(AxControl *c, const char *s) { struct dlgdata *d = dlg(c); if (d) set_str(&d->replace_text, s); }
const char *ax_replace_text(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->replace_text : ""; }
void ax_set_find_options(AxControl *c, int o) { struct dlgdata *d = dlg(c); if (d) d->find_options = o; }
int ax_find_options(const AxControl *c) { struct dlgdata *d = dlg(c); return d ? d->find_options : 0; }

/* ---- messages ------------------------------------------------------------------------------------------------ */

static const char *app_title(void)
{
    AxControl *m = ax_main_form();
    return m ? ax_caption(m) : "";
}

int ax_message_dlg(const char *text, int type, int buttons)
{
#ifdef AESXCL_GDI
    return aesw_message_box(text, app_title(), type, buttons ? buttons : AX_MBOK);
#else
    /* the AES's alert: [icon][text|lines][buttons] */
    static const struct { int bit, mr; const char *word; } b[] = {
        { AX_MBYES, AX_MRYES, "AX_YES" }, { AX_MBNO, AX_MRNO, "AX_NO" }, { AX_MBOK, AX_MROK, "AX_OK" },
        { AX_MBCANCEL, AX_MRCANCEL, "AX_CANCEL" }, { AX_MBABORT, AX_MRABORT, "AX_ABORT" }, { AX_MBRETRY, AX_MRRETRY, "AX_RETRY" },
        { AX_MBIGNORE, AX_MRIGNORE, "AX_IGNORE" } };   /* (their words: ax_tr, the '&'s out) */
    char alert[1024], words[128] = "";
    int mr[8], n = 0;
    for (size_t k = 0; k < sizeof(b) / sizeof(b[0]) && n < 3; k++)
        if ((buttons ? buttons : AX_MBOK) & b[k].bit) {
            size_t at = strlen(words);
            if (n && at + 1 < sizeof(words))
                words[at++] = '|';
            for (const char *w = ax_tr(b[k].word); *w && at + 1 < sizeof(words); w++)
                if (*w != '&')
                    words[at++] = *w;
            words[at] = 0;
            mr[n++] = b[k].mr;
        }
    char body[700];
    snprintf(body, sizeof(body), "%s", text);
    for (char *p = body; *p; p++)
        if (*p == '\n')
            *p = '|';
    snprintf(alert, sizeof(alert), "[%d][%s][%s]", type == AX_MTERROR ? 3 : type == AX_MTWARNING ? 1 : 2, body, words);
    int r = form_alert(1, alert);
    return r >= 1 && r <= n ? mr[r - 1] : AX_MRCANCEL;
#endif
}

void ax_show_message(const char *text)
{
    ax_message_dlg(text, AX_MTCUSTOM, AX_MBOK);
}

int ax_input_query(const char *caption, const char *prompt, char *value, int room)
{
    return ax_input_query_at(caption, prompt, value, room, AX_NOPOS, AX_NOPOS);
}

int ax_input_query_at(const char *caption, const char *prompt, char *value, int room, int x, int y)
{
    AxControl *f = ax_create(AX_FORM, NULL, "InputQuery");
    ax_set_caption(f, caption ? caption : "");
    ax_set_border_style(f, AX_BSDIALOG);
    ax_set_form_position(f, AX_POMAINFORMCENTER);
    ax_set_client_size(f, 320, 110);
    if (x != AX_NOPOS || y != AX_NOPOS) {   /* one alone: the other in the middle of the screen */
        short dx, dy, dw, dh;
        wind_get(0, WF_WORKXYWH, &dx, &dy, &dw, &dh);
        ax_set_form_position(f, AX_PODESIGNED);
        ax_set_left(f, x != AX_NOPOS ? x : dx + (dw - 320) / 2);
        ax_set_top(f, y != AX_NOPOS ? y : dy + (dh - 110) / 2);
    }
    put(AX_LABEL, f, "Prompt", prompt ? prompt : "", 10, 12, -1, -1);
    AxControl *e = put(AX_EDIT, f, "Value", NULL, 10, 34, 300, 23);
    ax_set_text(e, value ? value : "");
    AxControl *b = put(AX_BUTTON, f, "OKButton", ax_tr("AX_OK"), 140, 72, 80, 28);
    ax_set_default(b, 1);
    ax_set_modal_result(b, AX_MROK);
    b = put(AX_BUTTON, f, "CancelButton", ax_tr("AX_CANCEL"), 230, 72, 80, 28);
    ax_set_cancel(b, 1);
    ax_set_modal_result(b, AX_MRCANCEL);
    int r = ax_show_modal(f) == AX_MROK;
    if (r && value && room > 0)
        snprintf(value, (size_t)room, "%s", ax_text(e));
    ax_free(f);
    return r;
}
