/* AESXCL A3a: the self-drawn components -- a list box, a check list box, combo boxes (a drop-down list and an
 * editable one), a memo with a scroll bar, a scroll bar, a timer -- and menus: a main menu with a submenu and
 * shortcuts, a pop-up menu on the list box.  It prints what happens (the tests read it). */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *ListBox1, *CheckListBox1, *ComboBox1, *ComboBox2, *ScrollBar1, *LabelPos, *Memo1,
                 *LabelTimer, *Timer1, *ButtonOK, *ButtonClose, *MainMenu1, *PopupMenu1;
static int ticks;

static void ListBox1Click(AxControl *s, void *d)
{
    (void)d;
    int i = ax_item_index(s);
    printf("list: index %d \"%s\"\n", i, i >= 0 ? ax_item(s, i) : "");
}

static void ListBox1DblClick(AxControl *s, void *d)
{
    (void)d;
    printf("list: double click %d\n", ax_item_index(s));
}

static void CheckClick(AxControl *s, void *d)
{
    (void)d;
    int i = ax_item_index(s);
    printf("check: %d %d\n", i, ax_item_checked(s, i));
}

static void Combo1Change(AxControl *s, void *d)
{
    (void)d;
    printf("combo1: %d \"%s\"\n", ax_item_index(s), ax_text(s));
}

static void Combo2Change(AxControl *s, void *d)
{
    (void)d;
    printf("combo2: \"%s\" index %d\n", ax_text(s), ax_item_index(s));
}

static void ScrollChange(AxControl *s, void *d)
{
    (void)d;
    char t[64];
    snprintf(t, sizeof(t), "Position: %d", ax_position(s));
    ax_set_caption(LabelPos, t);
    printf("scroll: %d\n", ax_position(s));
}

static void MemoChange(AxControl *s, void *d)
{
    (void)d;
    printf("memo: %d lines\n", ax_items_count(s));
}

static void TimerTick(AxControl *s, void *d)
{
    (void)d;
    char t[64];
    snprintf(t, sizeof(t), "Ticks: %d", ++ticks);
    ax_set_caption(LabelTimer, t);
    printf("timer: tick %d\n", ticks);
    if (ticks == 3)
        ax_set_enabled(s, 0);
}

static void MenuClick(AxControl *s, void *d)
{
    (void)d;
    printf("menu: %s\n", ax_name(s));
    if (!strcmp(ax_name(s), "Exit"))
        ax_close(Form1);
}

static void PopupClick(AxControl *s, void *d)
{
    (void)d;
    printf("popup: %s\n", ax_name(s));
    if (!strcmp(ax_name(s), "Sort"))
        ax_set_sorted(ListBox1, 1);
    else
        ax_items_clear(ListBox1);
}

static void OKClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    static int n;
    printf("ok: click %d\n", ++n);
}

static void CloseClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    ax_close(Form1);
}

/* -dialog: a modal dialog (bsDialog) over the form, its menu bar the form's alone (on Windows and X11 a dialog has
 * none); OK ends it */
static void DialogTick(AxControl *s, void *d)
{
    (void)d;
    ax_set_enabled(s, 0);
    AxControl *dlg = ax_create(AX_FORM, NULL, "Dialog1");
    ax_set_caption(dlg, "About");
    ax_set_border_style(dlg, AX_BSDIALOG);
    ax_set_form_position(dlg, AX_POMAINFORMCENTER);
    ax_set_client_size(dlg, 300, 120);
    AxControl *l = ax_create(AX_LABEL, dlg, "Label1");
    ax_set_bounds(l, 16, 16, 260, 20);
    ax_set_caption(l, "AESXCL: lists, menus, a memo");
    AxControl *ok = ax_create(AX_BUTTON, dlg, "OK");
    ax_set_bounds(ok, 110, 76, 80, 28);
    ax_set_caption(ok, "OK");
    ax_set_default(ok, 1);
    ax_set_modal_result(ok, AX_MROK);
    int mr = ax_show_modal(dlg);
    printf("dialog: %d, client %dx%d\n", mr, ax_client_width(dlg), ax_client_height(dlg));
    ax_free(dlg);
}

static AxControl *make(AxKind k, AxControl *p, const char *name, int l, int t, int w, int h)
{
    AxControl *c = ax_create(k, p, name);
    ax_set_bounds(c, l, t, w, h);
    return c;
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
    ax_set_caption(Form1, "AESXCL: lists, menus, a memo");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 560, 400);

    MainMenu1 = ax_create(AX_MAINMENU, Form1, "MainMenu1");
    AxControl *file = item(MainMenu1, "FileMenu", "&File", NULL, NULL);
    item(file, "New", "&New", "Ctrl+N", MenuClick);
    AxControl *recent = item(file, "Recent", "&Recent", NULL, NULL);
    item(recent, "One", "One.txt", NULL, MenuClick);
    item(recent, "Two", "Two.txt", NULL, MenuClick);
    item(file, "Sep1", "-", NULL, NULL);
    item(file, "Exit", "E&xit", "Ctrl+Q", MenuClick);
    AxControl *help = item(MainMenu1, "HelpMenu", "&Help", NULL, NULL);
    item(help, "About", "&About...", "F1", MenuClick);
    ax_set_menu(Form1, MainMenu1);

    PopupMenu1 = ax_create(AX_POPUPMENU, Form1, "PopupMenu1");
    item(PopupMenu1, "Sort", "&Sort", NULL, PopupClick);
    item(PopupMenu1, "Clear", "&Clear", NULL, PopupClick);

    ListBox1 = make(AX_LISTBOX, Form1, "ListBox1", 16, 16, 160, 120);
    ax_set_items_text(ListBox1, "Kiwi\nApple\nBanana\nCherry\nDate\nElderberry\nFig\nGrape\nHoneydew\nLemon");
    ax_on_click(ListBox1, ListBox1Click, NULL);
    ax_on_dbl_click(ListBox1, ListBox1DblClick, NULL);
    ax_set_popup_menu(ListBox1, PopupMenu1);

    CheckListBox1 = make(AX_CHECKLISTBOX, Form1, "CheckListBox1", 192, 16, 160, 120);
    ax_set_items_text(CheckListBox1, "Bold\nItalic\nUnderline");
    ax_set_item_checked(CheckListBox1, 1, 1);
    ax_on_click_check(CheckListBox1, CheckClick, NULL);

    ComboBox1 = make(AX_COMBOBOX, Form1, "ComboBox1", 368, 16, 170, 23);
    ax_set_style(ComboBox1, AX_CSDROPDOWNLIST);
    ax_set_items_text(ComboBox1, "Red\nGreen\nBlue");
    ax_on_change(ComboBox1, Combo1Change, NULL);

    ComboBox2 = make(AX_COMBOBOX, Form1, "ComboBox2", 368, 52, 170, 23);
    ax_set_items_text(ComboBox2, "One\nTwo\nThree");
    ax_on_change(ComboBox2, Combo2Change, NULL);

    ScrollBar1 = make(AX_SCROLLBAR, Form1, "ScrollBar1", 368, 92, 170, 17);
    ax_set_max(ScrollBar1, 100);
    ax_set_large_change(ScrollBar1, 10);
    ax_on_change(ScrollBar1, ScrollChange, NULL);
    LabelPos = make(AX_LABEL, Form1, "LabelPos", 368, 116, -1, -1);
    ax_set_caption(LabelPos, "Position: 0");

    Memo1 = make(AX_MEMO, Form1, "Memo1", 16, 152, 336, 140);
    ax_set_scroll_bars(Memo1, AX_SSVERTICAL);
    char lines[512] = "";
    for (int i = 1; i <= 20; i++) {
        char one[32];
        snprintf(one, sizeof(one), "%sLine %d", i > 1 ? "\n" : "", i);
        strcat(lines, one);
    }
    ax_set_text(Memo1, lines);
    ax_on_change(Memo1, MemoChange, NULL);
    ax_set_anchors(Memo1, AX_AKLEFT | AX_AKTOP | AX_AKRIGHT | AX_AKBOTTOM);

    LabelTimer = make(AX_LABEL, Form1, "LabelTimer", 368, 152, -1, -1);
    ax_set_caption(LabelTimer, "Ticks: 0");
    Timer1 = ax_create(AX_TIMER, Form1, "Timer1");
    ax_set_interval(Timer1, 200);
    ax_on_timer(Timer1, TimerTick, NULL);

    ButtonOK = make(AX_BUTTON, Form1, "ButtonOK", 350, 356, 90, 28);
    ax_set_caption(ButtonOK, "OK");
    ax_set_default(ButtonOK, 1);
    ax_set_anchors(ButtonOK, AX_AKRIGHT | AX_AKBOTTOM);
    ax_on_click(ButtonOK, OKClick, NULL);

    ButtonClose = make(AX_BUTTON, Form1, "ButtonClose", 450, 356, 90, 28);
    ax_set_caption(ButtonClose, "Close");
    ax_set_cancel(ButtonClose, 1);
    ax_set_anchors(ButtonClose, AX_AKRIGHT | AX_AKBOTTOM);
    ax_on_click(ButtonClose, CloseClick, NULL);

    if (argc > 1 && !strcmp(argv[1], "-dialog")) {
        AxControl *t = ax_create(AX_TIMER, Form1, "DialogTimer");
        ax_set_interval(t, 800);
        ax_on_timer(t, DialogTick, NULL);
    }
    ax_run();
    printf("ended: %d items, memo %d lines\n", ax_items_count(ListBox1), ax_items_count(Memo1));
    ax_done();
    return 0;
}
