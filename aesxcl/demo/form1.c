/* AESXCL A2: a C form -- what C++Builder's Unit1.cpp is, in C: the form's controls made and placed, their
 * events handled.  It is plain C against aesxcl.h: the same source on every system.
 *
 * form1.exe prints what happens (the tests read it); -modal opens the second form at once. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Panel1, *LabelTitle, *Label1, *Edit1, *Label2, *Edit2, *GroupBox1, *RadioButton1,
                 *RadioButton2, *RadioButton3, *CheckBox1, *CheckBox2, *LabelResult, *ButtonHello, *ButtonAbout,
                 *ButtonClose;
static AxControl *Form2, *Label21, *Edit21, *ButtonOK, *ButtonCancel;

static const char *size_name(void)
{
    return ax_checked(RadioButton1) ? "small" : ax_checked(RadioButton2) ? "medium" : "large";
}

static void ButtonHelloClick(AxControl *Sender, void *data)
{
    (void)Sender, (void)data;
    char s[300];
    snprintf(s, sizeof(s), "Hello, %s (%s%s)", ax_text(Edit1), size_name(),
             ax_state(CheckBox1) == AX_CBGRAYED ? ", maybe bold" : ax_checked(CheckBox1) ? ", bold" : "");
    ax_set_caption(LabelResult, s);
    printf("click: ButtonHello -> \"%s\"\n", s);
}

static void Edit1Change(AxControl *Sender, void *data)
{
    (void)data;
    printf("change: Edit1 \"%s\"\n", ax_text(Sender));
}

static void Edit2Change(AxControl *Sender, void *data)
{
    (void)data;
    printf("change: Edit2 %d characters\n", (int)strlen(ax_text(Sender)));
}

static void RadioClick(AxControl *Sender, void *data)
{
    (void)data;
    printf("click: %s checked %d\n", ax_name(Sender), ax_checked(Sender));
}

static void CheckBox1Click(AxControl *Sender, void *data)
{
    (void)data;
    printf("click: CheckBox1 state %d\n", ax_state(Sender));
}

static void CheckBox2Click(AxControl *Sender, void *data)
{
    (void)data;
    ax_set_enabled(GroupBox1, !ax_checked(Sender));    /* the group off while it is ticked */
    printf("click: CheckBox2 -> GroupBox1 enabled %d\n", ax_enabled(GroupBox1));
}

static void ButtonAboutClick(AxControl *Sender, void *data)
{
    (void)Sender, (void)data;
    ax_set_text(Edit21, ax_text(Edit1));
    int r = ax_show_modal(Form2);
    printf("modal: %d \"%s\"\n", r, ax_text(Edit21));
    if (r == AX_MROK)
        ax_set_text(Edit1, ax_text(Edit21));
}

static void ButtonCloseClick(AxControl *Sender, void *data)
{
    (void)Sender, (void)data;
    printf("click: ButtonClose\n");
    ax_close(Form1);
}

static void Form1Resize(AxControl *Sender, void *data)
{
    (void)data;
    printf("resize: %d x %d\n", ax_client_width(Sender), ax_client_height(Sender));
}

static void Form1CloseQuery(AxControl *Sender, int *can_close, void *data)
{
    (void)Sender, (void)data;
    printf("closequery\n");
    *can_close = 1;
}

static void Edit1Enter(AxControl *Sender, void *data)
{
    (void)data;
    printf("enter: %s\n", ax_name(Sender));
}

static AxControl *make(AxKind kind, AxControl *parent, const char *name, const char *caption, int l, int t, int w,
                       int h)
{
    AxControl *c = ax_create(kind, parent, name);
    ax_set_caption(c, caption);
    if (w >= 0)
        ax_set_bounds(c, l, t, w, h);
    else
        ax_set_bounds(c, l, t, ax_width(c), ax_height(c));
    return c;
}

static void make_form1(void)
{
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: a C form");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 440, 330);
    ax_on_resize(Form1, Form1Resize, NULL);
    ax_on_close_query(Form1, Form1CloseQuery, NULL);

    Panel1 = make(AX_PANEL, Form1, "Panel1", "Simple controls as AES objects", 0, 0, 440, 30);
    ax_set_align(Panel1, AX_ALTOP);

    Label1 = make(AX_LABEL, Form1, "Label1", "&Name:", 16, 48, -1, -1);
    Edit1 = make(AX_EDIT, Form1, "Edit1", "AESXCL", 96, 44, 200, 23);
    ax_set_anchors(Edit1, AX_AKLEFT | AX_AKTOP | AX_AKRIGHT);
    ax_set_focus_control(Label1, Edit1);
    ax_on_change(Edit1, Edit1Change, NULL);
    ax_on_enter(Edit1, Edit1Enter, NULL);

    Label2 = make(AX_LABEL, Form1, "Label2", "&Password:", 16, 80, -1, -1);
    Edit2 = make(AX_EDIT, Form1, "Edit2", "", 96, 76, 200, 23);
    ax_set_password_char(Edit2, 0x25CF);
    ax_set_focus_control(Label2, Edit2);
    ax_on_change(Edit2, Edit2Change, NULL);

    GroupBox1 = make(AX_GROUPBOX, Form1, "GroupBox1", "Size", 16, 112, 180, 100);
    RadioButton1 = make(AX_RADIOBUTTON, GroupBox1, "RadioButton1", "&Small", 12, 24, 150, 20);
    RadioButton2 = make(AX_RADIOBUTTON, GroupBox1, "RadioButton2", "&Medium", 12, 48, 150, 20);
    RadioButton3 = make(AX_RADIOBUTTON, GroupBox1, "RadioButton3", "&Large", 12, 72, 150, 20);
    ax_set_checked(RadioButton2, 1);
    ax_on_click(RadioButton1, RadioClick, NULL);
    ax_on_click(RadioButton2, RadioClick, NULL);
    ax_on_click(RadioButton3, RadioClick, NULL);

    CheckBox1 = make(AX_CHECKBOX, Form1, "CheckBox1", "&Bold", 216, 124, 160, 20);
    ax_set_allow_grayed(CheckBox1, 1);
    ax_on_click(CheckBox1, CheckBox1Click, NULL);
    CheckBox2 = make(AX_CHECKBOX, Form1, "CheckBox2", "&Lock the size", 216, 152, 160, 20);
    ax_on_click(CheckBox2, CheckBox2Click, NULL);

    LabelResult = make(AX_LABEL, Form1, "LabelResult", "", 16, 228, -1, -1);

    ButtonHello = make(AX_BUTTON, Form1, "ButtonHello", "&Hello", 16, 288, 90, 28);
    ax_set_default(ButtonHello, 1);
    ax_set_anchors(ButtonHello, AX_AKLEFT | AX_AKBOTTOM);
    ax_on_click(ButtonHello, ButtonHelloClick, NULL);
    ButtonAbout = make(AX_BUTTON, Form1, "ButtonAbout", "&Edit...", 116, 288, 90, 28);
    ax_set_anchors(ButtonAbout, AX_AKLEFT | AX_AKBOTTOM);
    ax_on_click(ButtonAbout, ButtonAboutClick, NULL);
    ButtonClose = make(AX_BUTTON, Form1, "ButtonClose", "&Close", 334, 288, 90, 28);
    ax_set_cancel(ButtonClose, 1);
    ax_set_anchors(ButtonClose, AX_AKRIGHT | AX_AKBOTTOM);
    ax_on_click(ButtonClose, ButtonCloseClick, NULL);
}

static void make_form2(void)
{
    Form2 = ax_create(AX_FORM, NULL, "Form2");
    ax_set_caption(Form2, "Edit the name");
    ax_set_border_style(Form2, AX_BSDIALOG);
    ax_set_client_size(Form2, 300, 110);
    Label21 = make(AX_LABEL, Form2, "Label21", "&Name:", 16, 20, -1, -1);
    Edit21 = make(AX_EDIT, Form2, "Edit21", "", 80, 16, 200, 23);
    ax_set_focus_control(Label21, Edit21);
    ButtonOK = make(AX_BUTTON, Form2, "ButtonOK", "OK", 104, 66, 85, 28);
    ax_set_default(ButtonOK, 1);
    ax_set_modal_result(ButtonOK, AX_MROK);
    ButtonCancel = make(AX_BUTTON, Form2, "ButtonCancel", "Cancel", 196, 66, 85, 28);
    ax_set_cancel(ButtonCancel, 1);
    ax_set_modal_result(ButtonCancel, AX_MRCANCEL);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    make_form1();
    make_form2();
    if (argc > 1 && !strcmp(argv[1], "-modal")) {
        ax_show(Form1);
        ButtonAboutClick(NULL, NULL);
    }
    if (argc > 1 && !strcmp(argv[1], "-ai")) {     /* the AI view: the form read and driven by names alone */
        ax_show(Form1);
        for (int i = 0; i < 3; i++)
            ax_process_messages();
        static const char *acts[] = {
            "{\"control\":\"Form1.Edit1\",\"action\":\"set_text\",\"value\":\"Mentor\"}",
            "{\"control\":\"CheckBox1\",\"action\":\"check\",\"value\":\"grayed\"}",
            "{\"control\":\"RadioButton1\",\"action\":\"check\"}",
            "{\"control\":\"ButtonHello\",\"action\":\"click\"}",
            "{\"control\":\"Edit2\",\"action\":\"set_text\",\"value\":\"secret\"}",
            "{\"control\":\"Nope\",\"action\":\"click\"}",
            "{\"control\":\"CheckBox2\",\"action\":\"check\",\"value\":\"1\"}",
            "{\"control\":\"RadioButton3\",\"action\":\"click\"}",
        };
        for (size_t i = 0; i < sizeof(acts) / sizeof(acts[0]); i++) {
            char *r = ax_act_json(acts[i]);
            printf("act %d: %s\n", (int)i, r);
            free(r);
        }
        char *d = ax_describe(Form1);
        printf("describe: %s\n", d);
        free(d);
        ax_close(Form1);
    }
    ax_run();
    printf("ended: Edit1 \"%s\"\n", ax_text(Edit1));
    ax_done();
    return 0;
}
