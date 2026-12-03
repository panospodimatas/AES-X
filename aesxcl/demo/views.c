/* AESXCL A3c: a tree view, a list view (report style: columns, check boxes, grid lines), a string grid one can
 * type into, a header control.  It prints what happens (the tests read it); -ai drives it by the AI view. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aesxcl.h"

static AxControl *Form1, *Tree1, *List1, *Grid1, *Header1;

static void TreeChange(AxControl *s, void *d)
{
    (void)d;
    printf("tree: %s\n", ax_node_text(s, ax_selected_node(s)));
}

static void TreeExpanded(AxControl *s, void *d)
{
    (void)d;
    printf("expanded: %s\n", ax_node_text(s, ax_event_node(s)));
}

static void TreeCollapsed(AxControl *s, void *d)
{
    (void)d;
    printf("collapsed: %s\n", ax_node_text(s, ax_event_node(s)));
}

static void ListSelect(AxControl *s, void *d)
{
    (void)d;
    int i = ax_item_index(s);
    printf("list: index %d \"%s\" %s\n", i, ax_item(s, i), ax_sub_item(s, i, 0));
}

static void ListColumn(AxControl *s, void *d)
{
    (void)d;
    printf("column: %d\n", ax_clicked_section(s));
}

static void ListCheck(AxControl *s, void *d)
{
    (void)d;
    int i = ax_item_index(s);
    printf("check: %d %d\n", i, ax_item_checked(s, i));
}

static void GridSelect(AxControl *s, void *d)
{
    (void)d;
    printf("cell: %d,%d\n", ax_col(s), ax_row(s));
}

static void GridSet(AxControl *s, void *d)
{
    (void)d;
    printf("set: %d,%d \"%s\"\n", ax_col(s), ax_row(s), ax_cell(s, ax_col(s), ax_row(s)));
}

static void HeaderClick(AxControl *s, void *d)
{
    (void)d;
    printf("section: %d\n", ax_clicked_section(s));
}

static void HeaderResize(AxControl *s, void *d)
{
    (void)d;
    int i = ax_clicked_section(s);
    printf("resize: %d %d\n", i, ax_section_width(s, i));
}

static AxControl *make(AxKind k, AxControl *p, const char *name, int l, int t, int w, int h)
{
    AxControl *c = ax_create(k, p, name);
    ax_set_bounds(c, l, t, w, h);
    return c;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (ax_init(argc, argv))
        return 1;
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: tree, list view, grid, header");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 720, 420);

    Tree1 = make(AX_TREEVIEW, Form1, "Tree1", 8, 8, 200, 330);
    AxNode docs = ax_node_add(Tree1, -1, "Documents");
    AxNode letters = ax_node_add(Tree1, docs, "Letters");
    ax_node_add(Tree1, letters, "a.txt");
    ax_node_add(Tree1, letters, "b.txt");
    ax_node_add(Tree1, docs, "Reports");
    AxNode pics = ax_node_add(Tree1, -1, "Pictures");
    ax_node_add(Tree1, pics, "Holiday");
    ax_node_add(Tree1, -1, "Music");
    ax_on_change(Tree1, TreeChange, NULL);
    ax_on_expanded(Tree1, TreeExpanded, NULL);
    ax_on_collapsed(Tree1, TreeCollapsed, NULL);

    List1 = make(AX_LISTVIEW, Form1, "List1", 216, 8, 496, 180);
    ax_columns_add(List1, "Name", 160);
    ax_columns_add(List1, "Size", 80);
    ax_columns_add(List1, "Type", 120);
    static const char *names[] = { "readme.txt", "photo.png", "song.mp3", "report.odt", "data.csv", "notes.md",
                                   "logo.svg", "setup.exe", "archive.zip", "letter.docx", "slides.pdf", "clip.mp4" };
    static const char *types[] = { "Text", "Picture", "Sound", "Document", "Table", "Text", "Picture", "Program",
                                   "Archive", "Document", "Document", "Film" };
    for (int i = 0; i < 12; i++) {
        int k = ax_items_add(List1, names[i]);
        char size[32];
        snprintf(size, sizeof(size), "%d KB", (i + 1) * 37);
        ax_set_sub_item(List1, k, 0, size);
        ax_set_sub_item(List1, k, 1, types[i]);
    }
    ax_set_check_boxes(List1, 1);
    ax_set_grid_lines(List1, 1);
    ax_on_select(List1, ListSelect, NULL);
    ax_on_column_click(List1, ListColumn, NULL);
    ax_on_click_check(List1, ListCheck, NULL);

    Grid1 = make(AX_STRINGGRID, Form1, "Grid1", 216, 196, 496, 142);
    ax_set_col_count(Grid1, 6);
    ax_set_row_count(Grid1, 8);
    ax_set_grid_options(Grid1, ax_grid_options(Grid1) | AX_GOEDITING | AX_GOCOLSIZING);
    for (int k = 1; k < 6; k++) {
        char t[4] = { (char)('A' + k - 1), 0 };
        ax_set_cell(Grid1, k, 0, t);
    }
    for (int r = 1; r < 8; r++) {
        char t[8];
        snprintf(t, sizeof(t), "%d", r);
        ax_set_cell(Grid1, 0, r, t);
    }
    ax_set_cell(Grid1, 1, 1, "AESXCL");
    ax_on_select(Grid1, GridSelect, NULL);
    ax_on_change(Grid1, GridSet, NULL);

    Header1 = make(AX_HEADERCONTROL, Form1, "Header1", 8, 348, 704, 24);
    ax_set_align(Header1, AX_ALNONE);
    ax_sections_add(Header1, "One", 100);
    ax_sections_add(Header1, "Two", 100);
    ax_sections_add(Header1, "Three", 100);
    ax_on_column_click(Header1, HeaderClick, NULL);
    ax_on_section_resize(Header1, HeaderResize, NULL);

    if (argc > 1 && !strcmp(argv[1], "-ai")) {     /* driven by the AI view, then described */
        ax_show(Form1);
        for (int i = 0; i < 3; i++)
            ax_process_messages();
        static const char *acts[] = {
            "{\"control\":\"Tree1\",\"action\":\"select\",\"value\":\"Pictures/Holiday\"}",
            "{\"control\":\"Tree1\",\"action\":\"collapse\",\"value\":\"Pictures\"}",
            "{\"control\":\"List1\",\"action\":\"select\",\"value\":\"data.csv\"}",
            "{\"control\":\"Grid1\",\"action\":\"set_cell\",\"value\":\"2,3,from the AI\"}",
            "{\"control\":\"Grid1\",\"action\":\"set_cell\",\"value\":\"9,9,x\"}",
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
    printf("ended: node \"%s\", item %d, cell 2,2 \"%s\", section 0 width %d\n", ax_node_text(Tree1, ax_selected_node(Tree1)),
           ax_item_index(List1), ax_cell(Grid1, 2, 2), ax_section_width(Header1, 0));
    ax_done();
    return 0;
}
