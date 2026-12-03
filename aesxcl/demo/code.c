/* AESXCL B1: TCodeEdit (axcode.h) -- a source file in Scintilla, coloured, with the File and Edit menus, the caret's
 * place in a status bar.  code.exe [file]: the file opened (else a C sample).  It prints what happens (the tests
 * read it). */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"
#include "axcode.h"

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

static void CodeEnter(AxControl *s, void *d)
{
    (void)d;
    printf("enter: %s\n", ax_name(s));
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
        ax_close(Form1);
    } else if (!strcmp(n, "Undo")) {
        ax_code_undo(Code1);
    } else if (!strcmp(n, "FindMain")) {
        printf("find: %d at %d:%d\n", ax_code_find(Code1, "main", AX_FIND_WRAP | AX_FIND_WORD), ax_code_line(Code1),
               ax_code_column(Code1));
    } else if (!strcmp(n, "GotoEnd")) {
        ax_code_goto(Code1, ax_code_line_count(Code1), 1);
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
    status();

    ax_run();
    const char *t = ax_text(Code1);
    const char *nl = strchr(t, '\n');
    printf("ended: %d lines, %d changes, modified %d, first line \"%.*s\"\n", ax_code_line_count(Code1), changes,
           ax_code_modified(Code1), nl ? (int)(nl - t) : (int)strlen(t), t);
    ax_done();
    return 0;
}
