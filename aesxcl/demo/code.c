/* AESXCL B1: TCodeEdit (axcode.h) -- a source file in Scintilla, coloured, with the File and Edit menus, the caret's
 * place in a status bar; Scintilla's autocompletion list and call tip (Edit > Complete, Call tip: AESBuilder's code
 * help shows its own so); View > Next colours (each scheme in turn, then the theme's again) and Font (another font,
 * then the system's again: B14a); View > Many lines (200 of them, to scroll: on GemX and the Atari by the window's
 * own slider, the editor filling its right edge).  code.exe [file]: the file opened (else a C sample).  It prints what happens (the tests
 * read it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"
#include "axcode.h"

/* Scintilla.h's (ax_code_send) */
#define SCI_GETCURRENTPOS 2008
#define SCI_GETXOFFSET 2398
#define SCI_AUTOCSHOW 2100
#define SCI_AUTOCACTIVE 2102
#define SCI_AUTOCSETSEPARATOR 2106
#define SCI_AUTOCSETMAXHEIGHT 2210
#define SCI_CALLTIPSHOW 2200
#define SCI_CALLTIPACTIVE 2202
#define SCI_CALLTIPSETHLT 2204
#define SCN_CALLTIPCLICK 2021
#define SCN_AUTOCCANCELLED 2025
#define SCN_AUTOCCOMPLETED 2030
#define SCI_STYLEGETFORE 2481
#define SCI_STYLEGETBACK 2482
#define SCI_STYLEGETSIZE 2485
#define SCI_STYLEGETFONT 2486
#define STYLE_DEFAULT 32
#define SCE_C_WORD 5
#define SCI_GETFIRSTVISIBLELINE 2152

static AxControl *Form1, *Code1, *StatusBar1, *MainMenu1;
static char path[1024];
static int changes;

static const char SAMPLE[] =
    "/* a C sample */\n"
    "#include <stdio.h>\n"
    "\n"
    "int main(void)\n"
    "{\n"
    "    printf(\"Hello, AESXCL\\n\");   // a greeting\n"
    "    return 0;\n"
    "}\n";

static void status(void)
{
    char t[128];
    snprintf(t, sizeof(t), "%d: %d", ax_code_line(Code1), ax_code_column(Code1));
    ax_set_panel_text(StatusBar1, 0, t);
    ax_set_panel_text(StatusBar1, 1, ax_code_modified(Code1) ? "Modified" : "");
    ax_set_panel_text(StatusBar1, 2, path[0] ? path : "(sample)");
}

static void CodeChange(AxControl *s, void *d)
{
    (void)d;
    changes++;
    printf("change: %d lines\n", ax_code_line_count(s));
}

static void CodeStatus(AxControl *s, void *d)
{
    (void)s, (void)d;
    static int line = -1, col = -1, mod = -1;
    int l = ax_code_line(Code1), c = ax_code_column(Code1), m = ax_code_modified(Code1);
    if (l != line || c != col || m != mod) {
        line = l, col = c, mod = m;
        printf("status: %d:%d%s\n", l, c, m ? " modified" : "");
    }
    status();
}

/* the list's words, and the call tip's (its parameter lit) */
static const char WORDS[] = "printf\nputchar\nputs\nreturn\nsizeof\nstatic\nstruct\nswitch";
static const char TIP[] = "int printf(const char *format, ...)";

/* the caret's line, as the text has it */
static void print_line(const char *what)
{
    const char *t = ax_text(Code1);
    for (int l = ax_code_line(Code1); l > 1 && t; l--)
        if ((t = strchr(t, '\n')))
            t++;
    if (!t)
        t = "";
    const char *nl = strchr(t, '\n');
    printf("%s \"%.*s\"\n", what, nl ? (int)(nl - t) : (int)strlen(t), t);
}

static void CodeNotify(AxControl *c, int code, intptr_t a, intptr_t b, void *d)
{
    (void)c, (void)a, (void)b, (void)d;
    if (code == SCN_AUTOCCOMPLETED)
        print_line("autoc: completed, line");
    else if (code == SCN_AUTOCCANCELLED)
        printf("autoc: cancelled\n");
    else if (code == SCN_CALLTIPCLICK)
        printf("tip: click %d\n", (int)a);
}

static void CodeEnter(AxControl *s, void *d)
{
    (void)d;
    printf("enter: %s\n", ax_name(s));
}

static void CodeChange(AxControl *s, void *d);
static void CodeStatus(AxControl *s, void *d);
static void CodeEnter(AxControl *s, void *d);
static void CodeNotify(AxControl *c, int code, intptr_t a, intptr_t b, void *d);

/* the editor: a new one in place of the old (freed under the mouse: the look's hot control forgotten) */
static void new_editor(void)
{
    char *text = strdup(ax_text(Code1));
    int lang = ax_code_language(Code1);
    ax_free(Code1);
    Code1 = ax_create(AX_CODEEDIT, Form1, "Code1");
    ax_set_align(Code1, AX_ALCLIENT);
    ax_code_set_language(Code1, lang);
    ax_set_text(Code1, text);
    free(text);
    ax_on_change(Code1, CodeChange, NULL);
    ax_on_status_change(Code1, CodeStatus, NULL);
    ax_on_enter(Code1, CodeEnter, NULL);
    ax_code_on_notify(Code1, CodeNotify, NULL);
    ax_code_goto(Code1, 6, 5);              /* (the caret placed while the editor is still small, before its layout) */
    printf("editor: new, %d lines\n", ax_code_line_count(Code1));
}

/* (B14a) what Scintilla has now: its scheme's ground and keyword colours, its font */
static void look_line(const char *what)
{
    char face[64] = "";
    ax_code_send(Code1, SCI_STYLEGETFONT, STYLE_DEFAULT, (intptr_t)face);
    intptr_t g = ax_code_send(Code1, SCI_STYLEGETBACK, STYLE_DEFAULT, 0), k = ax_code_send(Code1, SCI_STYLEGETFORE, SCE_C_WORD, 0);
    printf("%s: %s ground %06x keyword %06x font %s %d\n", what, *ax_code_colors(Code1) ? ax_code_colors(Code1) : "(theme)",
           (unsigned)(((g & 255) << 16) | (g & 0xFF00) | ((g >> 16) & 255)),
           (unsigned)(((k & 255) << 16) | (k & 0xFF00) | ((k >> 16) & 255)), face,
           (int)ax_code_send(Code1, SCI_STYLEGETSIZE, STYLE_DEFAULT, 0));
}

static void Menu(AxControl *s, void *d)
{
    (void)d;
    const char *n = ax_name(s);
    printf("menu: %s\n", n);
    if (!strcmp(n, "Save")) {
        if (path[0] && !ax_code_save_file(Code1, path))
            printf("saved: %s\n", path);
        status();
    } else if (!strcmp(n, "Exit")) {
        printf("xoffset: %d\n", (int)ax_code_send(Code1, SCI_GETXOFFSET, 0, 0));  /* (scrolled sideways: 0 none) */
        printf("top: %d\n", (int)ax_code_send(Code1, SCI_GETFIRSTVISIBLELINE, 0, 0));   /* (scrolled down: 0 none) */
        ax_close(Form1);
    } else if (!strcmp(n, "Undo")) {
        ax_code_undo(Code1);
    } else if (!strcmp(n, "FindMain")) {
        int found = ax_code_find(Code1, "main", AX_FIND_WRAP | AX_FIND_WORD);   /* (before the place is asked:
                                                                                 * printf's arguments in no order) */
        printf("find: %d at %d:%d\n", found, ax_code_line(Code1), ax_code_column(Code1));
    } else if (!strcmp(n, "GotoEnd")) {
        ax_code_goto(Code1, ax_code_line_count(Code1), 1);
    } else if (!strcmp(n, "NewEditor")) {
        new_editor();
    } else if (!strcmp(n, "Complete")) {
        ax_code_send(Code1, SCI_AUTOCSETSEPARATOR, '\n', 0);
        ax_code_send(Code1, SCI_AUTOCSETMAXHEIGHT, 5, 0);
        ax_code_send(Code1, SCI_AUTOCSHOW, 0, (intptr_t)WORDS);
        printf("autoc: shown %d\n", (int)ax_code_send(Code1, SCI_AUTOCACTIVE, 0, 0));
    } else if (!strcmp(n, "ManyLines")) {     /* (a text to scroll: the window's slider) */
        static char text[200 * 24];
        size_t at = 0;
        for (int i = 1; i <= 200; i++)
            at += (size_t)snprintf(text + at, sizeof(text) - at, "int line%d = %d;\n", i, i);
        ax_set_text(Code1, text);
        printf("lines: %d\n", ax_code_line_count(Code1));
    } else if (!strcmp(n, "NextColors")) {
        const char *const *l = ax_colors_list();
        const char *now = ax_code_colors(Code1);
        int i = 0;
        if (*now)
            while (l[i] && strcmp(l[i], now))
                i++;
        ax_code_set_colors(Code1, !*now ? l[0] : l[i] ? l[i + 1] : NULL);
        look_line("colors");
    } else if (!strcmp(n, "Font")) {
#if defined(_WIN32)
        const char *family = "Courier New";
        int size = 12;
#elif defined(__MINT__) || defined(AESXCL_TOS)
        const char *family = "System";     /* (the Atari: below 10 points its 8x8) */
        int size = 8;
#else
        const char *family = "Noto Sans";
        int size = 12;
#endif
        static int other;
        other = !other;
        if (other)
            ax_set_font(Code1, family, size, 0);
        else
            ax_set_font(Code1, NULL, 0, -1);
        printf("font: %s\n", other ? "other" : "system");
        look_line("font");
    } else if (!strcmp(n, "Tip")) {
        ax_code_send(Code1, SCI_CALLTIPSHOW, (uintptr_t)ax_code_send(Code1, SCI_GETCURRENTPOS, 0, 0), (intptr_t)TIP);
        ax_code_send(Code1, SCI_CALLTIPSETHLT, 11, 29);
        printf("tip: shown %d\n", (int)ax_code_send(Code1, SCI_CALLTIPACTIVE, 0, 0));
    }
}

static AxControl *item(AxControl *menu, const char *name, const char *caption, const char *keys, AxNotifyEvent fn)
{
    AxControl *c = ax_create(AX_MENUITEM, menu, name);
    ax_set_caption(c, caption);
    if (keys)
        ax_set_short_cut(c, keys);
    if (fn)
        ax_on_click(c, fn, NULL);
    return c;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: TCodeEdit");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 640, 420);

    MainMenu1 = ax_create(AX_MAINMENU, Form1, "MainMenu1");
    AxControl *file = item(MainMenu1, "FileMenu", "&File", NULL, NULL);
    item(file, "Save", "&Save", "Ctrl+S", Menu);
    item(file, "Sep1", "-", NULL, NULL);
    item(file, "Exit", "E&xit", "Ctrl+Q", Menu);
    AxControl *edit = item(MainMenu1, "EditMenu", "&Edit", NULL, NULL);
    item(edit, "Undo", "&Undo", NULL, Menu);
    item(edit, "FindMain", "&Find \"main\"", "F3", Menu);
    item(edit, "GotoEnd", "&Go to the last line", "Ctrl+G", Menu);
    item(edit, "Complete", "&Complete", "Ctrl+J", Menu);
    item(edit, "Tip", "Call &tip", "Ctrl+K", Menu);
    item(edit, "NewEditor", "&New editor", "Ctrl+N", Menu);
    AxControl *view = item(MainMenu1, "ViewMenu", "&View", NULL, NULL);
    item(view, "NextColors", "Next &colours", "Ctrl+L", Menu);
    item(view, "Font", "&Font", "Ctrl+T", Menu);
    item(view, "ManyLines", "&Many lines", "Ctrl+E", Menu);
    ax_set_menu(Form1, MainMenu1);

    StatusBar1 = ax_create(AX_STATUSBAR, Form1, "StatusBar1");
    ax_set_align(StatusBar1, AX_ALBOTTOM);
    ax_panels_add(StatusBar1, 90);
    ax_panels_add(StatusBar1, 90);
    ax_panels_add(StatusBar1, 100);

    Code1 = ax_create(AX_CODEEDIT, Form1, "Code1");
    ax_set_align(Code1, AX_ALCLIENT);
    if (argc > 1) {
        snprintf(path, sizeof(path), "%s", argv[1]);
        if (ax_code_load_file(Code1, path)) {
            printf("load failed: %s\n", path);
            path[0] = 0;
        }
    }
    if (!path[0]) {
        ax_code_set_language(Code1, AX_LANG_C);
        ax_set_text(Code1, SAMPLE);
    }
    printf("loaded: %d lines, language %d\n", ax_code_line_count(Code1), ax_code_language(Code1));
    ax_on_change(Code1, CodeChange, NULL);
    ax_on_status_change(Code1, CodeStatus, NULL);
    ax_on_enter(Code1, CodeEnter, NULL);
    ax_code_on_notify(Code1, CodeNotify, NULL);
    status();

    ax_run();
    /* the AI view: the editor's text in it, as a memo's is */
    {
        char *d = ax_describe(Form1);
        const char *at = d ? strstr(d, "\"name\":\"Code1\",\"class\":\"TCodeEdit\",\"text\":\"") : NULL;
        const char *t1 = ax_text(Code1), *nl1 = strchr(t1, '\n');
        size_t first = nl1 ? (size_t)(nl1 - t1) : strlen(t1);
        printf("ai: Code1 text %s\n", at && strncmp(at + strlen("\"name\":\"Code1\",\"class\":\"TCodeEdit\",\"text\":\""), t1, first) == 0 ? "ok" : "missing");
        free(d);
    }
    const char *t = ax_text(Code1);
    const char *nl = strchr(t, '\n');
    printf("ended: %d lines, %d changes, modified %d, first line \"%.*s\"\n", ax_code_line_count(Code1), changes,
           ax_code_modified(Code1), nl ? (int)(nl - t) : (int)strlen(t), t);
    ax_done();
    return 0;
}
