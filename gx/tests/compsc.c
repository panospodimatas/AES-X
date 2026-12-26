/*
 * gx (AES-X A5): compsc on AESXCL -- lang\tests\basic\gui\comps.xfm loaded by AESXCL, its components reached
 * by ncompgen's typed functions (ncompc.h) over gx's NCtl. The checks are NappBuilder's tests\compsc.c's; only
 * NAppGUI's own calls (an edit's text, a radio's state...) are AESXCL's here. No window shows; the timer ticks three
 * times, then it ends. Prints "compsc: <n> failed" (0 when all is well).  compsc <comps.xfm>
 */
#include <stdio.h>
#include <string.h>
#include "aesxcl.h"
#include <ncomp/ncompc.h>

/* the form's components as the program has them: each by its name in the form the .xfm made */
#define COMPS(X) X(volume) X(done) X(todo) X(plain) X(note) X(top) X(opts) X(more) X(deep) X(tools) X(ok) X(who) \
    X(framed) X(bar) X(sizes) X(book) X(second) X(line) X(heads) X(grid) X(props) X(cal) X(when) X(paint) X(strip) \
    X(phone) X(board) X(tree) X(rich) X(pop) X(split) X(lefty) X(righty) X(tick) X(late) X(find) X(swap) X(open) \
    X(store) X(folder) X(font) X(pick) X(icons) X(acts)
typedef struct
{
#define FIELD(n) NCtl nc_##n; AxControl *n;
    COMPS(FIELD)
    AxControl *go, *popCut, *popAll, *split_half[2];
} Comps;

static int comps_load(Comps *f, const char *path)
{
    AxControl *form = ax_form_load_xfm(NULL, path, NULL, NULL);
    if (form == NULL)
    {
        printf("compsc: %s: %s\n", path, ax_xfm_error());
        return 0;
    }
#define FIND(n) f->n = ax_find(form, #n); nctl_init(&f->nc_##n, NULL, f->n);
    COMPS(FIND)
    f->go = ax_find(form, "go"), f->popCut = ax_find(form, "popCut"), f->popAll = ax_find(form, "popAll");
    f->split_half[0] = ax_find(form, "split_half0"), f->split_half[1] = ax_find(form, "split_half1");
    return 1;
}

static uint32_t i_FAILS = 0, i_EXECUTED = 0, i_TICKS = 0;
static int i_DONE;

static bool_t str_equ_c(const char *a, const char *b) { return a && b && strcmp(a, b) == 0; }

static const char *gx_member_text(void *c, const char *name)
{
    static AxValue v;
    return ax_member_get(c, name, NULL, 0, &v) >= 0 && v.type == AXV_STR ? v.s : "";
}

static void i_check(const bool_t ok, const char_t *what)
{
    if (ok == FALSE) {
        printf("compsc: FAILED %s\n", what);
        i_FAILS += 1;
    }
}

static void i_OnAction(void *data, uint32_t event)
{
    (void)data;
    if (event == NC_EV_EXECUTE)
        i_EXECUTED += 1;
}

static void i_OnTick(void *data, uint32_t event)
{
    Comps *form = (Comps *)data;
    if (event != NC_EV_TIMER)
        return;
    if (++i_TICKS == 3) {
        i_check(ncomp_timer_enabled(&form->nc_tick, FALSE) == NC_OK && ncomp_timer_get_interval(&form->nc_tick) == 20, "the timer: Enabled = False");
        printf("compsc: %d failed\n", i_FAILS);
        i_DONE = 1;
    }
}

static void i_OnLate(void *data, uint32_t event)
{
    (void)data, (void)event;
    i_check(FALSE, "the timer's ticks (5 s and not three)");
    printf("compsc: %d failed\n", i_FAILS);
    i_DONE = 1;
}
static void i_test(Comps *form)
{
    NCtl *volume = &form->nc_volume, *done = &form->nc_done, *todo = &form->nc_todo, *plain = &form->nc_plain, *note = &form->nc_note;

    /* Which components: a check list box is a list box with its own descriptor */
    i_check(str_equ_c(todo->comp->name, "TCheckListBox") && str_equ_c(plain->comp->name, "TListBox") && nctl_control(todo) == form->todo, "the components");

    /* The range only the .nform has; the design's value is half of it */
    i_check(ncomp_slider_get_min(volume) == 10 && ncomp_slider_get_max(volume) == 20, "the slider's Min and Max from the .nform");
    i_check(ncomp_slider_get_position(volume) == 15, "the slider's Position");
    i_check(ncomp_slider_position(volume, 12.5) == NC_OK && ncomp_slider_get_position(volume) == 12.5, "setting its Position");
    i_check(ncomp_progress_get_min(done) == 0 && ncomp_progress_get_max(done) == 50, "the progress bar's range");
    i_check(ncomp_progress_position(done, 25) == NC_OK && ncomp_progress_get_position(done) == 25, "its Position");

    /* Lists: VB6's members are here too (AddItem, ListCount), Delphi's ItemIndex */
    i_check(ncomp_checklistbox_get_listcount(todo) == 2 && str_equ_c(ncomp_checklistbox_get_list(todo, 1), "Bread") && str_equ_c(ncomp_listbox_get_list(plain, 0), "One"), "the lists' items");
    i_check(ncomp_checklistbox_additem(todo, "Eggs") == NC_OK && ncomp_checklistbox_itemindex(todo, 2) == NC_OK, "adding and choosing an item");
    i_check(str_equ_c(ncomp_checklistbox_get_text(todo), "Eggs") && ncomp_checklistbox_get_itemindex(todo) == 2, "the chosen item");
    i_check(ncomp_checklistbox_get_list(todo, 9)[0] == '\0' && ncomp_checklistbox_itemindex(todo, 9) == NC_ERR_VALUE, "out of range");
    i_check(ncomp_checklistbox_removeitem(todo, 0) == NC_OK && ncomp_checklistbox_get_listcount(todo) == 2, "removing an item");

    /* An edit, Enabled */
    i_check(str_equ_c(ncomp_edit_get_text(note), "hi") && ncomp_edit_text(note, "hello") == NC_OK && str_equ_c(ax_text(form->note), "hello"), "the edit's Text");
    i_check(ncomp_edit_readonly(note, TRUE) == NC_OK && ncomp_edit_get_readonly(note) == TRUE, "its ReadOnly");
    i_check(ncomp_edit_enabled(note, FALSE) == NC_OK && ncomp_edit_get_enabled(note) == FALSE, "Enabled");

    /* Containers: a panel, a group box's caption, a control in a scroll box (a group box: AESXCL's TGroupBox, where
     * NAppGUI has a framed layout and no control) */
    i_check(str_equ_c(form->nc_top.comp->name, "TPanel") && str_equ_c(form->nc_more.comp->name, "TScrollBox") && ax_kind(nctl_control(&form->nc_opts)) == AX_GROUPBOX, "the containers");
    i_check(str_equ_c(ncomp_groupbox_get_caption(&form->nc_opts), "Options") && ncomp_groupbox_caption(&form->nc_opts, "Choices") == NC_OK && str_equ_c(ncomp_groupbox_get_caption(&form->nc_opts), "Choices"), "the group box's Caption");
    i_check(ncomp_panel_get_visible(&form->nc_top) == TRUE && ncomp_panel_visible(&form->nc_top, FALSE) == NC_OK && ncomp_panel_get_visible(&form->nc_top) == FALSE, "the panel's Visible");
    i_check(str_equ_c(ncomp_edit_get_text(&form->nc_deep), "inside") && ncomp_scrollbox_enabled(&form->nc_more, FALSE) == NC_OK, "in the scroll box");

    /* A tool bar's buttons with pictures; wrapped controls: a labeled edit, a static text, a status bar */
    i_check(form->go != NULL && form->ok != NULL && str_equ_c(ncomp_bitbtn_get_caption(&form->nc_ok), "OK") && ncomp_toolbar_get_visible(&form->nc_tools) == TRUE, "the tool bar");
    i_check(nctl_control(&form->nc_who) == form->who && str_equ_c(ncomp_labelededit_get_text(&form->nc_who), "Ann"), "the labeled edit's edit");
    i_check(str_equ_c(ncomp_labelededit_get_editlabel_caption(&form->nc_who), "Name:") && ncomp_labelededit_editlabel_caption(&form->nc_who, "Who:") == NC_OK && str_equ_c(ncomp_labelededit_get_editlabel_caption(&form->nc_who), "Who:"), "its caption");
    i_check(str_equ_c(ncomp_statictext_get_caption(&form->nc_framed), "Framed") && nctl_control(&form->nc_framed) == form->framed, "the static text");
    i_check(str_equ_c(ncomp_statusbar_get_simpletext(&form->nc_bar), "Ready") && ncomp_statusbar_simpletext(&form->nc_bar, "Done") == NC_OK && str_equ_c(gx_member_text(form->bar, "SimpleText"), "Done"), "the status bar");

    /* A radio group: radio buttons from its items; a page control: its columns the pages */
    i_check(ncomp_radiogroup_get_itemindex(&form->nc_sizes) == 1 && ncomp_radiogroup_get_listcount(&form->nc_sizes) == 2 && str_equ_c(ncomp_radiogroup_get_list(&form->nc_sizes, 0), "Small") && str_equ_c(ncomp_radiogroup_get_caption(&form->nc_sizes), "Size"), "the radio group");
    i_check(ncomp_radiogroup_itemindex(&form->nc_sizes, 0) == NC_OK && ax_checked(ax_control(form->sizes, 0)) && !ax_checked(ax_control(form->sizes, 1)), "choosing in it");
    i_check(ncomp_pagecontrol_get_pagecount(&form->nc_book) == 2 && ncomp_pagecontrol_get_activepageindex(&form->nc_book) == 0 && str_equ_c(ncomp_edit_get_text(&form->nc_second), "two"), "the page control");
    i_check(ncomp_pagecontrol_activepageindex(&form->nc_book, 1) == NC_OK && ncomp_pagecontrol_get_activepageindex(&form->nc_book) == 1 && ncomp_pagecontrol_activepageindex(&form->nc_book, 5) == NC_ERR_VALUE, "turning its page");

    /* Drawn components (ncdraw.c): a bevel, a header's sections */
    i_check(str_equ_c(ncomp_bevel_get_shape(&form->nc_line), "topline") && str_equ_c(ncomp_bevel_get_style(&form->nc_line), "lowered") && ncomp_bevel_shape(&form->nc_line, "frame") == NC_OK && str_equ_c(ncomp_bevel_get_shape(&form->nc_line), "frame"), "the bevel");
    i_check(ncomp_bevel_shape(&form->nc_line, "nothing") == NC_ERR_VALUE, "a bevel's shape it has not");
    i_check(ncomp_headercontrol_get_sectioncount(&form->nc_heads) == 3 && str_equ_c(ncomp_headercontrol_get_sectiontext(&form->nc_heads, 2), "Date") && ncomp_headercontrol_get_clickedsection(&form->nc_heads) == -1, "the header's sections");
    /* Grids: a string grid's cells, a value list's keys and values */
    i_check(ncomp_stringgrid_get_colcount(&form->nc_grid) == 3 && ncomp_stringgrid_get_rowcount(&form->nc_grid) == 4 && ncomp_stringgrid_get_fixedrows(&form->nc_grid) == 1, "the string grid's size");
    i_check(ncomp_stringgrid_setcell(&form->nc_grid, 1, 2, "B2") == NC_OK && str_equ_c(ncomp_stringgrid_get_cells(&form->nc_grid, 1, 2), "B2") && ncomp_stringgrid_setcell(&form->nc_grid, 9, 0, "x") == NC_ERR_INDEX, "its cells");
    {
        NCVal v = ncval_str("x");           /* (nctl_set takes no index) */
        i_check(nctl_set(&form->nc_grid, ncomp_member(form->nc_grid.comp, "Cells", NCL_PASCAL), &v, NULL) == NC_ERR_INDEX && ncomp_stringgrid_get_cells(&form->nc_grid, 0, 0)[0] == '\0', "Cells set without a cell");
    }
    i_check(ncomp_stringgrid_row(&form->nc_grid, 3) == NC_OK && ncomp_stringgrid_get_row(&form->nc_grid) == 3 && ncomp_stringgrid_row(&form->nc_grid, 0) == NC_ERR_VALUE, "choosing a row (not a fixed one)");
    i_check(ncomp_stringgrid_rowcount(&form->nc_grid, 2) == NC_OK && ncomp_stringgrid_get_row(&form->nc_grid) == 1 && ncomp_stringgrid_colcount(&form->nc_grid, 0) == NC_ERR_VALUE, "fewer rows");
    i_check(ncomp_valuelisteditor_get_count(&form->nc_props) == 2 && str_equ_c(ncomp_valuelisteditor_get_keys(&form->nc_props, 0), "Name") && str_equ_c(ncomp_valuelisteditor_get_values(&form->nc_props, "Size"), "3"), "the value list");
    i_check(ncomp_valuelisteditor_setvalue(&form->nc_props, "Name", "Bo") == NC_OK && str_equ_c(ncomp_valuelisteditor_get_values(&form->nc_props, "Name"), "Bo") && ncomp_valuelisteditor_insertrow(&form->nc_props, "Kind", "file") == NC_OK && ncomp_valuelisteditor_get_count(&form->nc_props) == 3, "its values");

    /* Dates: a month calendar's, a date and time picker's; a day beyond the month's last comes back to it */
    i_check(str_equ_c(ncomp_monthcalendar_get_date(&form->nc_cal), "2026-11-30") && ncomp_monthcalendar_get_dayofweek(&form->nc_cal) == 2 && str_equ_c(ncomp_monthcalendar_get_firstdayofweek(&form->nc_cal), "sunday"), "the month calendar");
    i_check(ncomp_monthcalendar_month(&form->nc_cal, 2) == NC_OK && ncomp_monthcalendar_get_day(&form->nc_cal) == 28 && str_equ_c(ncomp_monthcalendar_get_date(&form->nc_cal), "2026-02-28"), "its Month");
    i_check(ncomp_monthcalendar_date(&form->nc_cal, "2026-13-01") == NC_ERR_VALUE && ncomp_monthcalendar_day(&form->nc_cal, 31) == NC_ERR_VALUE && ncomp_monthcalendar_date(&form->nc_cal, "2024-02-29") == NC_OK, "dates it has not");
    i_check(str_equ_c(ncomp_datetimepicker_get_date(&form->nc_when), "2024-02-29") && str_equ_c(ncomp_datetimepicker_get_time(&form->nc_when), "09:30:00") && ncomp_datetimepicker_get_hour(&form->nc_when) == 9 && str_equ_c(ncomp_datetimepicker_get_kind(&form->nc_when), "date"), "the date and time picker");
    i_check(ncomp_datetimepicker_year(&form->nc_when, 2025) == NC_OK && str_equ_c(ncomp_datetimepicker_get_date(&form->nc_when), "2025-02-28"), "its Year");
    i_check(ncomp_datetimepicker_time(&form->nc_when, "23:59:59") == NC_OK && ncomp_datetimepicker_get_second(&form->nc_when) == 59 && ncomp_datetimepicker_time(&form->nc_when, "24:00") == NC_ERR_VALUE, "its Time");
    i_check(ncomp_datetimepicker_kind(&form->nc_when, "time") == NC_OK && str_equ_c(ncomp_datetimepicker_get_kind(&form->nc_when), "time"), "its Kind");

    /* A colour box: TColor values (0x00BBGGRR); a colour it has not is added, named by its number */
    i_check(ncomp_colorbox_get_count(&form->nc_paint) == 21 && str_equ_c(ncomp_colorbox_get_style(&form->nc_paint), "extended") && ncomp_colorbox_get_selected(&form->nc_paint) == 0x0000FF && ncomp_colorbox_get_itemindex(&form->nc_paint) == 9, "the colour box");
    i_check(str_equ_c(ncomp_colorbox_get_colornames(&form->nc_paint, 20), "Ink") && ncomp_colorbox_get_colors(&form->nc_paint, 20) == 0x563412 && ncomp_colorbox_get_colors(&form->nc_paint, 99) == 0, "its custom colour");
    i_check(ncomp_colorbox_selected(&form->nc_paint, 0x00FFFF) == NC_OK && ncomp_colorbox_get_itemindex(&form->nc_paint) == 11, "choosing Yellow");
    i_check(ncomp_colorbox_selected(&form->nc_paint, 0x030201) == NC_OK && ncomp_colorbox_get_count(&form->nc_paint) == 22 && str_equ_c(ncomp_colorbox_get_colornames(&form->nc_paint, 21), "#010203"), "a colour it had not");
    i_check(ncomp_colorbox_addcolor(&form->nc_paint, 0xABCDEF, "Pale") == NC_OK && ncomp_colorbox_style(&form->nc_paint, "standard") == NC_OK && ncomp_colorbox_get_count(&form->nc_paint) == 19 && ncomp_colorbox_get_itemindex(&form->nc_paint) == 17 && ncomp_colorbox_get_selected(&form->nc_paint) == 0x030201, "another style keeps the added ones and the choice");
    i_check(ncomp_colorbox_itemindex(&form->nc_paint, 99) == NC_ERR_VALUE, "a row it has not");

    i_check(ncomp_headercontrol_addsection(&form->nc_heads, "Kind") == NC_OK && ncomp_headercontrol_get_sectioncount(&form->nc_heads) == 4 && ncomp_headercontrol_clearsections(&form->nc_heads) == NC_OK && ncomp_headercontrol_get_sectioncount(&form->nc_heads) == 0, "adding and clearing sections");

    /* Components not in a cell (W4): dialogs' properties, an image list, an action list */
    i_check(str_equ_c(ncomp_finddialog_get_findtext(&form->nc_find), "needle") && ncomp_finddialog_get_matchcase(&form->nc_find) == TRUE && ncomp_finddialog_get_wholeword(&form->nc_find) == FALSE, "the find dialog");
    i_check(ncomp_finddialog_findtext(&form->nc_find, "pin") == NC_OK && str_equ_c(ncomp_finddialog_get_findtext(&form->nc_find), "pin") && str_equ_c(ncomp_replacedialog_get_replacetext(&form->nc_swap), "b"), "find and replace texts");
    i_check(str_equ_c(ncomp_opendialog_get_title(&form->nc_open), "Open a file") && str_equ_c(ncomp_opendialog_get_filter(&form->nc_open), "Text (*.txt)|*.txt|All|*.*") && ncomp_opendialog_get_filterindex(&form->nc_open) == 1 && ncomp_opendialog_filterindex(&form->nc_open, 0) == NC_ERR_VALUE, "the open dialog");
    i_check(str_equ_c(ncomp_savedialog_get_filename(&form->nc_store), "") && str_equ_c(ncomp_folderdialog_get_filename(&form->nc_folder), ""), "the save and folder dialogs");
    i_check(str_equ_c(ncomp_fontdialog_get_font_name(&form->nc_font), "Arial") && ncomp_fontdialog_get_font_size(&form->nc_font) == 12 && ncomp_fontdialog_get_font_bold(&form->nc_font) == TRUE && ncomp_fontdialog_get_font_italic(&form->nc_font) == FALSE, "the font dialog");
    i_check(ncomp_colordialog_get_color(&form->nc_pick) == 0x0080FF && ncomp_colordialog_color(&form->nc_pick, 0x1000000) == NC_ERR_VALUE, "the colour dialog");
    i_check(ncomp_imagelist_get_count(&form->nc_icons) == 2 && str_equ_c(ncomp_imagelist_get_filenames(&form->nc_icons, 1), "moon.png") && ncomp_imagelist_add(&form->nc_icons, "star.png") == 2, "the image list");
    i_check(ncomp_imagelist_delete(&form->nc_icons, 0) == NC_OK && ncomp_imagelist_get_count(&form->nc_icons) == 2 && str_equ_c(ncomp_imagelist_get_filenames(&form->nc_icons, 0), "moon.png"), "taking a picture out");
    nctl_listen(&form->nc_acts, i_OnAction, NULL);
    i_check(ncomp_actionlist_execute(&form->nc_acts, "Load") == TRUE && i_EXECUTED == 1 && str_equ_c(ncomp_actionlist_get_actionname(&form->nc_acts), "Load"), "executing an action");
    i_check(ncomp_actionlist_setenabled(&form->nc_acts, "Save", FALSE) == NC_OK && ncomp_actionlist_execute(&form->nc_acts, "Save") == FALSE && i_EXECUTED == 1 && ncomp_actionlist_isenabled(&form->nc_acts, "Save") == FALSE, "a disabled action");
    i_check(ncomp_actionlist_add(&form->nc_acts, "Save") == NC_ERR_VALUE && ncomp_actionlist_add(&form->nc_acts, "Quit") == NC_OK && ncomp_actionlist_get_count(&form->nc_acts) == 3, "adding an action");

    /* A tab control: its tabs over one layout; a mask edit */
    i_check(ncomp_tabcontrol_get_tabcount(&form->nc_strip) == 2 && ncomp_tabcontrol_get_tabindex(&form->nc_strip) == 0 && str_equ_c(ncomp_tabcontrol_get_tabtext(&form->nc_strip, 1), "Two"), "the tab control");
    i_check(ncomp_tabcontrol_tabindex(&form->nc_strip, 1) == NC_OK && ncomp_tabcontrol_get_tabindex(&form->nc_strip) == 1 && ncomp_tabcontrol_tabindex(&form->nc_strip, 5) == NC_ERR_VALUE, "choosing a tab");
    i_check(str_equ_c(ncomp_maskedit_get_text(&form->nc_phone), "555-1234") && str_equ_c(ncomp_maskedit_get_cliptext(&form->nc_phone), "5551234") && ncomp_maskedit_get_iscomplete(&form->nc_phone) == TRUE, "the mask edit");
    i_check(ncomp_maskedit_text(&form->nc_phone, "12") == NC_OK && ncomp_maskedit_get_iscomplete(&form->nc_phone) == FALSE && str_equ_c(ncomp_maskedit_get_editmask(&form->nc_phone), "000-0000"), "an unfinished mask");

    /* A draw grid (its drawing only while a cell is drawn), a tree view, a rich edit */
    i_check(ncomp_drawgrid_get_colcount(&form->nc_board) == 3 && ncomp_drawgrid_get_cellwidth(&form->nc_board) == 64 && ncomp_drawgrid_fillcell(&form->nc_board, 0xFFFFFF) == NC_ERR_CALL, "the draw grid");
    i_check(ncomp_treeview_get_count(&form->nc_tree) == 4 && str_equ_c(ncomp_treeview_get_itemtext(&form->nc_tree, 1), "Apple") && ncomp_treeview_get_parentindex(&form->nc_tree, 1) == 0 && ncomp_treeview_get_parentindex(&form->nc_tree, 3) == -1, "the tree view's nodes");
    i_check(ncomp_treeview_selected(&form->nc_tree, 2) == NC_OK && str_equ_c(ncomp_treeview_get_selectedpath(&form->nc_tree), "Fruit/Pear") && ncomp_treeview_selected(&form->nc_tree, 9) == NC_ERR_VALUE, "choosing a node");
    i_check(ncomp_treeview_addchild(&form->nc_tree, 3, "Walnut") == 4 && ncomp_treeview_get_parentindex(&form->nc_tree, 4) == 3 && ncomp_treeview_expand(&form->nc_tree, 3) == NC_OK && ncomp_treeview_clear(&form->nc_tree) == NC_OK && ncomp_treeview_get_count(&form->nc_tree) == 0, "adding a node, clearing");
    i_check(ncomp_richedit_selattributes_bold(&form->nc_rich, TRUE) == NC_OK && ncomp_richedit_append(&form->nc_rich, " more") == NC_OK && str_equ_c(ncomp_richedit_get_text(&form->nc_rich), "plain more"), "the rich edit");

    /* A popup menu: its items are the form's MenuItems; Popup needs the window it shows over */
    i_check(ncomp_popupmenu_get_count(&form->nc_pop) == 3 && form->popCut != NULL && form->popAll != NULL && str_equ_c(ax_caption(form->popCut), "Cu&t"), "the popup menu's items");
    i_check(ncomp_popupmenu_popup(&form->nc_pop, 10, 10) == NC_ERR_CALL, "a popup menu with no window");

    /* A splitter: its halves' layouts are the form's; Position, the first one's size */
    i_check(form->split_half[0] != NULL && form->split_half[1] != NULL && str_equ_c(ncomp_edit_get_text(&form->nc_righty), "R") && nctl_control(&form->nc_lefty) == form->lefty, "the splitter's halves");
    i_check(ncomp_splitter_get_position(&form->nc_split) == 80 && ncomp_splitter_position(&form->nc_split, 120) == NC_OK && ncomp_splitter_get_position(&form->nc_split) == 120 && ncomp_splitter_position(&form->nc_split, -1) == NC_ERR_VALUE, "the splitter's Position");

    /* What the run time does not have: said so, nothing breaks (NAppGUI's lacked a list box's Items; AESXCL has them) */
    {
        static const NCMember none = { "NoSuchMember", "NoSuchMember", NULL, NCT_INT, NCM_RW };
        NCVal v = ncval_int(1);
        i_check(nctl_set(plain, &none, &v, NULL) == NC_NONE && nctl_get(plain, &none, NULL, 0, &v) == NC_NONE, "a member the run time does not have yet");
        i_check(ncomp_listbox_items(plain, "x") == NC_OK && ncomp_listbox_get_listcount(plain) == 1, "a list box's Items");
    }
}

/*---------------------------------------------------------------------------*/

int main(int argc, char **argv)
{
    static Comps form;
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    if (argc < 2 || !comps_load(&form, argv[1]))
        return 1;
    i_test(&form);
    {
        /* The splitter's halves side by side (a 2 x 1 layout): in one row */
        AxControl *l = nctl_control(&form.nc_lefty), *r = nctl_control(&form.nc_righty);
        i_check(l && r && ax_height(l) > 0 && ax_height(r) > 0 && ax_top(ax_parent(l)) == ax_top(ax_parent(r)), "the splitter: its halves side by side (one row; a 1 x 2 one stacks them)");
    }
    nctl_listen(&form.nc_tick, i_OnTick, &form);
    nctl_listen(&form.nc_late, i_OnLate, &form);
    nctl_start(&form.nc_tick, TRUE);
    nctl_start(&form.nc_late, TRUE);
    while (!i_DONE && ax_process_messages())
        ;
    ax_done();
    return 0;
}