/* AESXCL (A6b): fonts, colours and hints -- a form whose Font its controls take (ParentFont), a title label of its own
 * font and colour, labels on their own grounds, a button, a check box and a group box in fonts of their own, a panel's
 * Color, an edit and a memo in a monospace font and colour, and hints (tool tips).  It prints what it finds (the
 * tests read it): sizes measured in each font, members read back through the descriptors' layer, the tip shown. */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Title, *Small, *Mono, *Ground, *Button1, *Check1, *Group1, *Panel1, *Edit1, *Memo1, *Done;
static int tick;

static void check(const char *what, int ok)
{
    printf("%s: %s\n", what, ok ? "ok" : "FAIL");
}

static const char *get_str(AxControl *c, const char *m)
{
    static char buf[128];
    AxValue v;
    buf[0] = '\0';
    if (ax_member_get(c, m, NULL, 0, &v) != AX_MEMBER_OK)
        return buf;
    if (v.s)                                /* (a colour: its #RRGGBB beside its TColor) */
        snprintf(buf, sizeof(buf), "%s", v.s);
    else
        snprintf(buf, sizeof(buf), "%lld", v.i);
    return buf;
}

static void set(AxControl *c, const char *m, AxValue v)
{
    if (ax_member_set(c, m, NULL, 0, &v) != AX_MEMBER_OK)
        printf("set %s.%s: FAIL\n", ax_name(c), m);
}

static void Timer(AxControl *s, void *d)
{
    (void)s, (void)d;
    tick++;
    AxControl *shown = ax_hint_shown();
    if (shown)
        printf("tip: %s \"%s\"\n", ax_name(shown), ax_hint(shown));
}

static void DeepClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    printf("deep: clicked\n");
}

static void Click(AxControl *s, void *d)
{
    (void)s, (void)d;
    ax_close(Form1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: fonts, colours, hints");
    ax_set_client_size(Form1, 520, 362);
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_font(Form1, "Segoe UI", 10, 0);  /* (its controls take it) */

    Title = ax_create(AX_LABEL, Form1, "Title");
    ax_set_bounds(Title, 12, 8, 0, 0);
    ax_set_caption(Title, "Fonts on AESXCL");
    Small = ax_create(AX_LABEL, Form1, "Small");
    ax_set_bounds(Small, 12, 50, 0, 0);
    ax_set_caption(Small, "Fonts on AESXCL");
    int w_parent = ax_width(Small);
    ax_set_font(Title, "Georgia", 18, AX_FSBOLD | AX_FSITALIC);
    ax_set_font_color(Title, 0x1F3F8F);
    check("label sized by its font", ax_width(Title) > w_parent + 40 && ax_height(Title) > ax_height(Small));
    check("parent font", ax_parent_font(Small) && !strcmp(ax_font_name(Small), "Segoe UI") && ax_font_size(Small) == 10);
    check("own font", !ax_parent_font(Title) && !strcmp(ax_font_name(Title), "Georgia") && ax_font_size(Title) == 18 &&
                      ax_font_style(Title) == (AX_FSBOLD | AX_FSITALIC) && ax_font_color(Title) == 0x1F3F8F);
    Mono = ax_create(AX_LABEL, Form1, "Mono");
    ax_set_bounds(Mono, 12, 74, 0, 0);
    ax_set_caption(Mono, "int main(void);");
    ax_set_font(Mono, "Consolas", 11, 0);
    ax_set_font_color(Mono, 0x008000);
    Ground = ax_create(AX_LABEL, Form1, "Ground");
    ax_set_bounds(Ground, 200, 74, 0, 0);
    ax_set_caption(Ground, " on a ground of its own ");
    ax_set_color(Ground, 0xFFE070);
    check("own colour", ax_color(Ground) == 0xFFE070 && ax_color(Small) == AX_CLBTNFACE);

    Button1 = ax_create(AX_BUTTON, Form1, "Button1");
    ax_set_bounds(Button1, 12, 104, 140, 32);
    ax_set_caption(Button1, "&Bold red");
    ax_set_font(Button1, NULL, 11, AX_FSBOLD);
    ax_set_font_color(Button1, 0xC00000);
    ax_set_hint(Button1, "A button in a font of its own|its long hint");
    Check1 = ax_create(AX_CHECKBOX, Form1, "Check1");
    ax_set_bounds(Check1, 170, 110, 160, 22);
    ax_set_caption(Check1, "Italic check box");
    ax_set_font(Check1, NULL, 0, AX_FSITALIC);
    set(Check1, "Font.Name", (AxValue){ AXV_STR, 0, 0, "Consolas" });      /* (AESBuilder's report: a check box's Font.Name) */
    check("check box font", !strcmp(ax_font_name(Check1), "Consolas"));
    set(Form1, "Color", (AxValue){ AXV_STR, 0, 0, "clInfoBk" });           /* a form's own ground, a system colour */
    check("form colour", ax_color(Form1) != AX_CLBTNFACE);
    Group1 = ax_create(AX_GROUPBOX, Form1, "Group1");
    ax_set_bounds(Group1, 356, 8, 156, 140);
    ax_set_caption(Group1, "A group's title");
    ax_set_font(Group1, "Segoe UI", 9, AX_FSBOLD);
    AxControl *inside = ax_create(AX_LABEL, Group1, "Inside");
    ax_set_bounds(inside, 10, 30, 0, 0);
    ax_set_caption(inside, "its label, bold too");
    check("group's font to its label", ax_font_style(inside) == AX_FSBOLD);
    AxControl *wrap = ax_create(AX_LABEL, Group1, "Wrapped");     /* WordWrap: lines at its width, its height theirs */
    ax_set_caption(wrap, "A label whose words wrap at its width, as the VCL's WordWrap has them.");
    int one = ax_height(wrap);
    set(wrap, "WordWrap", (AxValue){ AXV_BOOL, 1, 1, NULL });
    ax_set_bounds(wrap, 10, 54, 136, 0);
    check("word wrap", ax_width(wrap) == 136 && ax_height(wrap) > 2 * one);
    ax_set_hint(Group1, "The group's hint (its label's too)");

    Panel1 = ax_create(AX_PANEL, Form1, "Panel1");
    ax_set_bounds(Panel1, 12, 148, 240, 40);
    ax_set_caption(Panel1, "A panel's Color");
    set(Panel1, "Color", (AxValue){ AXV_STR, 0, 0, "#D0E8D0" });
    set(Panel1, "Font.Color", (AxValue){ AXV_STR, 0, 0, "clNavy" });
    set(Panel1, "BevelOuter", (AxValue){ AXV_STR, 0, 0, "bvNone" });     /* (AESBuilder's surface: a panel without one) */
    check("member Color", !strcmp(get_str(Panel1, "Color"), "#D0E8D0"));
    Edit1 = ax_create(AX_EDIT, Form1, "Edit1");
    ax_set_bounds(Edit1, 270, 154, 240, 26);
    ax_set_text(Edit1, "Consolas 11 in an edit");
    set(Edit1, "Font.Name", (AxValue){ AXV_STR, 0, 0, "Consolas" });
    set(Edit1, "Font.Size", (AxValue){ AXV_INT, 11, 11, NULL });
    check("member Font", !strcmp(get_str(Edit1, "Font.Name"), "Consolas") && !strcmp(get_str(Edit1, "Font.Size"), "11"));
    AxControl *e2 = ax_create(AX_EDIT, Form1, "Edit2");    /* TextHint, empty; Alignment right */
    ax_set_bounds(e2, 12, 324, 115, 26);
    set(e2, "TextHint", (AxValue){ AXV_STR, 0, 0, "Search..." });
    AxControl *e3 = ax_create(AX_EDIT, Form1, "Edit3");
    ax_set_bounds(e3, 140, 324, 115, 26);
    ax_set_text(e3, "42.50");
    set(e3, "Alignment", (AxValue){ AXV_STR, 0, 0, "taRightJustify" });
    check("member TextHint, Alignment", !strcmp(get_str(e2, "TextHint"), "Search...") && ax_alignment(e3) == AX_TARIGHTJUSTIFY);
    Memo1 = ax_create(AX_MEMO, Form1, "Memo1");
    ax_set_bounds(Memo1, 12, 198, 496, 110);
    ax_set_text(Memo1, "A memo in Consolas 12, dark red:\nfor (int i = 0; i < 10; i++)\n    printf(\"%d\\n\", i);");
    ax_set_font(Memo1, "Consolas", 12, 0);
    ax_set_font_color(Memo1, 0x800000);
    set(Memo1, "Hint", (AxValue){ AXV_STR, 0, 0, "The memo's hint" });
    check("member Hint", !strcmp(get_str(Memo1, "Hint"), "The memo's hint"));
    set(Small, "ParentFont", (AxValue){ AXV_BOOL, 0, 0, NULL });
    set(Small, "Font.Style", (AxValue){ AXV_STR, 0, 0, "[fsUnderline]" });
    check("member Font.Style", !strcmp(get_str(Small, "Font.Style"), "[fsUnderline]") &&
                               !strcmp(get_str(Small, "ParentFont"), "0"));

    /* a button below eleven panels: drawn and clicked however deep it is (GEM's MAX_DEPTH is 8) */
    AxControl *box = Form1;
    for (int i = 0; i < 11; i++) {
        AxControl *pn = ax_create(AX_PANEL, box, NULL);
        ax_set_bounds(pn, i ? 1 : 270, i ? 1 : 322, (i ? 140 - 2 * i : 140), (i ? 30 - 2 * i : 30));
        ax_set_bevel_outer(pn, 0);
        box = pn;
    }
    AxControl *deep = ax_create(AX_BUTTON, box, "Deep");
    ax_set_caption(deep, "Deep");
    ax_set_bounds(deep, 0, 0, 118, 8);
    ax_on_click(deep, DeepClick, NULL);
    Done = ax_create(AX_BUTTON, Form1, "Done");
    ax_set_caption(Done, "Done");
    ax_set_bounds(Done, 418, 320, 90, 28);
    ax_on_click(Done, Click, NULL);
    AxControl *t = ax_create(AX_TIMER, Form1, "Timer1");
    ax_set_interval(t, 200);
    ax_on_timer(t, Timer, NULL);
    ax_run();
    printf("ended\n");
    ax_done();
    return 0;
}
