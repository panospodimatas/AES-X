/* AESXCL A3b: a track bar driving a progress bar, an up-down on an edit field, a page control with two pages, a
 * tab control, bevels, a splitter between a list and the pages, a status bar with panels.  It prints what
 * happens (the tests read it). */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *LeftPanel, *List1, *Splitter1, *Pages, *SheetNumbers, *SheetTabs, *Track1, *Progress1,
                 *Edit1, *UpDown1, *StepButton, *Tabs1, *TabLabel, *Status1;

static void status(int i, const char *fmt, int v)
{
    char t[64];
    snprintf(t, sizeof(t), fmt, v);
    ax_set_panel_text(Status1, i, t);
}

static void TrackChange(AxControl *s, void *d)
{
    (void)d;
    printf("track: %d\n", ax_position(s));
    ax_set_position(Progress1, ax_position(s) * 5);
    status(0, "Track: %d", ax_position(s));
}

static void ProgressChange(AxControl *s, void *d)
{
    (void)d;
    printf("progress: %d\n", ax_position(s));
}

static void UpDownChange(AxControl *s, void *d)
{
    (void)d;
    printf("updown: %d\n", ax_position(s));
    status(1, "Up-down: %d", ax_position(s));
}

static void StepClick(AxControl *s, void *d)
{
    (void)s, (void)d;
    ax_step_it(Progress1);
}

static void PagesChange(AxControl *s, void *d)
{
    (void)d;
    printf("page: %d %s\n", ax_tab_index(s), ax_name(ax_active_page(s)));
}

static void TabsChange(AxControl *s, void *d)
{
    (void)d;
    int i = ax_tab_index(s);
    printf("tab: %d\n", i);
    char t[64];
    snprintf(t, sizeof(t), "This is tab %s", ax_item(s, i));
    ax_set_caption(TabLabel, t);
}

static void SplitterMoved(AxControl *s, void *d)
{
    (void)s, (void)d;
    printf("splitter: %d\n", ax_width(LeftPanel));
}

static AxControl *make(AxKind k, AxControl *p, const char *name, int l, int t, int w, int h)
{
    AxControl *c = ax_create(k, p, name);
    ax_set_bounds(c, l, t, w < 0 ? ax_width(c) : w, h < 0 ? ax_height(c) : h);
    return c;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: bars, tabs, a splitter");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 600, 420);

    Status1 = ax_create(AX_STATUSBAR, Form1, "Status1");
    ax_panels_add(Status1, 120);
    ax_panels_add(Status1, 160);
    ax_panels_add(Status1, 100);
    ax_set_panel_text(Status1, 0, "Track: 0");
    ax_set_panel_text(Status1, 1, "Up-down: 0");
    ax_set_panel_text(Status1, 2, "AESXCL A3b");

    LeftPanel = make(AX_PANEL, Form1, "LeftPanel", 0, 0, 160, 100);
    ax_set_align(LeftPanel, AX_ALLEFT);
    ax_set_bevel_outer(LeftPanel, AX_BVNONE);
    List1 = make(AX_LISTBOX, LeftPanel, "List1", 0, 0, 100, 100);
    ax_set_align(List1, AX_ALCLIENT);
    ax_set_items_text(List1, "Track bar\nProgress bar\nUp-down\nTabs\nBevel\nSplitter\nStatus bar");
    Splitter1 = make(AX_SPLITTER, Form1, "Splitter1", 160, 0, 4, 100);
    ax_set_align(Splitter1, AX_ALLEFT);
    ax_on_moved(Splitter1, SplitterMoved, NULL);

    Pages = make(AX_PAGECONTROL, Form1, "Pages", 170, 0, 300, 300);
    ax_set_align(Pages, AX_ALCLIENT);
    ax_on_change(Pages, PagesChange, NULL);
    SheetNumbers = ax_create(AX_TABSHEET, Pages, "SheetNumbers");
    ax_set_caption(SheetNumbers, "Numbers");
    SheetTabs = ax_create(AX_TABSHEET, Pages, "SheetTabs");
    ax_set_caption(SheetTabs, "Tabs and bevels");

    Track1 = make(AX_TRACKBAR, SheetNumbers, "Track1", 16, 16, 200, 45);
    ax_set_max(Track1, 20);
    ax_set_frequency(Track1, 2);
    ax_on_change(Track1, TrackChange, NULL);
    Progress1 = make(AX_PROGRESSBAR, SheetNumbers, "Progress1", 16, 72, 200, 17);
    ax_on_change(Progress1, ProgressChange, NULL);
    Edit1 = make(AX_EDIT, SheetNumbers, "Edit1", 16, 104, 60, 23);
    UpDown1 = make(AX_UPDOWN, SheetNumbers, "UpDown1", 0, 0, -1, -1);
    ax_set_max(UpDown1, 10);
    ax_set_associate(UpDown1, Edit1);
    ax_on_change(UpDown1, UpDownChange, NULL);
    StepButton = make(AX_BUTTON, SheetNumbers, "StepButton", 120, 102, 96, 28);
    ax_set_caption(StepButton, "&Step");
    ax_on_click(StepButton, StepClick, NULL);
    AxControl *bv = make(AX_BEVEL, SheetNumbers, "Bevel1", 16, 144, 260, 2);
    ax_set_shape(bv, AX_SHTOPLINE);

    Tabs1 = make(AX_TABCONTROL, SheetTabs, "Tabs1", 16, 16, 300, 150);
    ax_set_items_text(Tabs1, "One\nTwo\nThree");
    ax_on_change(Tabs1, TabsChange, NULL);
    TabLabel = make(AX_LABEL, Tabs1, "TabLabel", 16, 48, -1, -1);
    ax_set_caption(TabLabel, "This is tab One");
    bv = make(AX_BEVEL, SheetTabs, "Bevel2", 16, 180, 140, 60);
    ax_set_shape(bv, AX_SHBOX);
    bv = make(AX_BEVEL, SheetTabs, "Bevel3", 176, 180, 140, 60);
    ax_set_shape(bv, AX_SHFRAME);

    ax_run();
    printf("ended: track %d, progress %d, updown %d, page %d, tab %d, left %d\n", ax_position(Track1),
           ax_position(Progress1), ax_position(UpDown1), ax_tab_index(Pages), ax_tab_index(Tabs1), ax_width(LeftPanel));
    ax_done();
    return 0;
}
