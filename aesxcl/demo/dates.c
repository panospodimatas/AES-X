/* AESXCL A3d: a month calendar, date and time pickers, a colour box, an image list (pictures on a tree's nodes),
 * the dialogs (open, colour, find, a message, an input query) and an action shared by a button, a menu item and
 * a shortcut, enabled by its OnUpdate.  It prints what happens (the tests read it). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Calendar1, *DatePicker1, *TimePicker1, *ColorBox1, *Tree1, *Images1, *OpenDialog1,
                 *ColorDialog1, *FindDialog1, *Actions1, *ActionSave, *AllowSave, *SaveButton;
static int saves;

static void print_date(const char *what, AxControl *c)
{
    int y, m, d;
    ax_date(c, &y, &m, &d);
    printf("%s: %04d-%02d-%02d\n", what, y, m, d);
}

static void CalendarChange(AxControl *s, void *d) { (void)d; print_date("calendar", s); }
static void DateChange(AxControl *s, void *d) { (void)d; print_date("picker", s); }

static void TimeChange(AxControl *s, void *d)
{
    (void)d;
    int h, m, sec;
    ax_time(s, &h, &m, &sec);
    printf("time: %02d:%02d:%02d\n", h, m, sec);
}

static void ColorChange(AxControl *s, void *d)
{
    (void)d;
    printf("color: #%06X %s\n", (unsigned)ax_selected_color(s), ax_text(s));
}

static void OpenClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    if (ax_execute(OpenDialog1))
        printf("open: %s (filter %d)\n", ax_file_name(OpenDialog1), ax_filter_index(OpenDialog1));
    else
        printf("open: cancelled\n");
}

static void ColorClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    int r = ax_execute(ColorDialog1);
    printf("colordlg: %d #%06X\n", r, (unsigned)ax_color(ColorDialog1));
}

static void FindClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    ax_execute(FindDialog1);
}

static void FindFind(AxControl *s, void *d)
{
    (void)d;
    printf("find: %s %d\n", ax_find_text(s), ax_find_options(s));
}

static void MessageClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    printf("message: %d\n", ax_message_dlg("Save the changes?", AX_MTCONFIRMATION, AX_MBYES | AX_MBNO));
}

static void NameClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    char name[64] = "nobody";
    int r = ax_input_query("Name", "Your name:", name, sizeof(name));
    printf("input: %d \"%s\"\n", r, name);
}

static void SaveExecute(AxControl *s, void *d)
{
    (void)s, (void)d;
    printf("action: save %d\n", ++saves);
}

static void SaveUpdate(AxControl *s, void *d)
{
    (void)d;
    if (ax_enabled(s) != ax_checked(AllowSave))
        ax_set_enabled(s, ax_checked(AllowSave));
}

static AxControl *make(AxKind k, AxControl *p, const char *name, const char *caption, int l, int t, int w, int h)
{
    AxControl *c = ax_create(k, p, name);
    if (caption)
        ax_set_caption(c, caption);
    ax_set_bounds(c, l, t, w < 0 ? ax_width(c) : w, h < 0 ? ax_height(c) : h);
    return c;
}

/* a picture made in code: a disc or a square of a colour, 16 by 16 */
static void picture(uint32_t *px, uint32_t rgb, int disc)
{
    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            int in = disc ? (x - 7.5) * (x - 7.5) + (y - 7.5) * (y - 7.5) <= 49 : x >= 2 && x < 14 && y >= 2 && y < 14;
            px[y * 16 + x] = in ? 0xFF000000u | rgb : 0;
        }
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: dates, colours, dialogs, actions");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 600, 300);

    Calendar1 = make(AX_MONTHCALENDAR, Form1, "Calendar1", NULL, 8, 8, 240, 200);
    ax_set_date(Calendar1, 2026, 12, 3);
    ax_on_change(Calendar1, CalendarChange, NULL);
    DatePicker1 = make(AX_DATETIMEPICKER, Form1, "DatePicker1", NULL, 260, 8, 150, 23);
    ax_set_date(DatePicker1, 2026, 12, 3);
    ax_on_change(DatePicker1, DateChange, NULL);
    TimePicker1 = make(AX_DATETIMEPICKER, Form1, "TimePicker1", NULL, 260, 40, 150, 23);
    ax_set_date_kind(TimePicker1, AX_DTKTIME);
    ax_set_time(TimePicker1, 14, 30, 0);
    ax_on_change(TimePicker1, TimeChange, NULL);
    ColorBox1 = make(AX_COLORBOX, Form1, "ColorBox1", NULL, 260, 72, 150, 23);
    ax_on_change(ColorBox1, ColorChange, NULL);

    Images1 = ax_create(AX_IMAGELIST, Form1, "Images1");
    uint32_t px[256];
    picture(px, 0xD03030, 1);
    ax_images_add_rgba(Images1, px, 16, 16);
    picture(px, 0x3060D0, 0);
    ax_images_add_rgba(Images1, px, 16, 16);
    Tree1 = make(AX_TREEVIEW, Form1, "Tree1", NULL, 424, 8, 168, 120);
    ax_set_images(Tree1, Images1);
    AxNode a = ax_node_add(Tree1, -1, "Red disc"), b = ax_node_add(Tree1, -1, "Blue square");
    ax_set_item_image(Tree1, a, 0);
    ax_set_item_image(Tree1, b, 1);

    OpenDialog1 = ax_create(AX_OPENDIALOG, Form1, "OpenDialog1");
    ax_set_filter(OpenDialog1, "Settings (*.ini)|*.ini|All files (*.*)|*.*");
    ax_set_initial_dir(OpenDialog1, "C:\\Windows");
    ax_set_title(OpenDialog1, "Open a settings file");
    ColorDialog1 = ax_create(AX_COLORDIALOG, Form1, "ColorDialog1");
    ax_set_color(ColorDialog1, 0xFF0000);
    FindDialog1 = ax_create(AX_FINDDIALOG, Form1, "FindDialog1");
    ax_on_find(FindDialog1, FindFind, NULL);

    AxControl *btn = make(AX_BUTTON, Form1, "OpenButton", "&Open...", 260, 108, 70, 26);
    ax_on_click(btn, OpenClick, NULL);
    btn = make(AX_BUTTON, Form1, "ColorButton", "Co&lour...", 340, 108, 70, 26);
    ax_on_click(btn, ColorClick, NULL);
    btn = make(AX_BUTTON, Form1, "FindButton", "&Find...", 260, 140, 70, 26);
    ax_on_click(btn, FindClick, NULL);
    btn = make(AX_BUTTON, Form1, "MessageButton", "&Message", 340, 140, 70, 26);
    ax_on_click(btn, MessageClick, NULL);
    btn = make(AX_BUTTON, Form1, "NameButton", "&Name...", 260, 172, 70, 26);
    ax_on_click(btn, NameClick, NULL);

    Actions1 = ax_create(AX_ACTIONLIST, Form1, "Actions1");
    ActionSave = ax_create(AX_ACTION, Actions1, "ActionSave");
    ax_set_caption(ActionSave, "&Save");
    ax_set_short_cut(ActionSave, "Ctrl+S");
    ax_on_execute(ActionSave, SaveExecute, NULL);
    ax_on_update(ActionSave, SaveUpdate, NULL);
    SaveButton = make(AX_BUTTON, Form1, "SaveButton", NULL, 424, 140, 80, 26);
    ax_set_action(SaveButton, ActionSave);
    AllowSave = make(AX_CHECKBOX, Form1, "AllowSave", "&Allow saving", 424, 172, 160, 20);
    AxControl *menu = ax_create(AX_MAINMENU, Form1, "MainMenu1");
    AxControl *file = ax_create(AX_MENUITEM, menu, "FileMenu");
    ax_set_caption(file, "&File");
    AxControl *save = ax_create(AX_MENUITEM, file, "SaveItem");
    ax_set_action(save, ActionSave);
    ax_set_menu(Form1, menu);

    ax_run();
    int y, m, d, hh, mi, ss;
    ax_date(Calendar1, &y, &m, &d);
    ax_time(TimePicker1, &hh, &mi, &ss);
    printf("ended: calendar %04d-%02d-%02d, time %02d:%02d, colour %s, saves %d\n", y, m, d, hh, mi, ax_text(ColorBox1), saves);
    ax_done();
    return 0;
}
