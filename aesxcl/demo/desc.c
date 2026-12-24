/* AESXCL: the descriptors' runner -- every component of NappBuilder's table (ncomp/ncdesc.c) made on one form by
 * its class name, each of its members set and read back by name and each method called, as NappPascal's and
 * NappBasic's programs would.  It prints each component's coverage and the totals (the tests read them):
 *   ok      done, and what was set read back the same
 *   kept    kept and given back, nothing shows it yet (A6)
 *   none    no such member here
 *   bad     a value refused; readonly: set refused
 *   differs set, but read back otherwise
 * Dialogs that wait for the user (Execute) and pop-up menus (Popup) are not called, and what works only in an event
 * (a draw grid's drawing, in OnDrawCell) says "not now": "interactive". */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "aesxcl.h"
#include "../ncomp/ncomp.h"

static AxControl *Form1, *Timer1;
static char g_dir[1024], g_pic[1100];
static int verbose;

/* a 16 by 16 picture of its own, a BMP (24 bits): the picture members' file */
static void write_bmp(const char *path)
{
    unsigned char h[54] = { 'B', 'M' };
    int w = 16, n = 16, row = w * 3, size = 54 + row * n;
    h[2] = (unsigned char)size, h[3] = (unsigned char)(size >> 8);
    h[10] = 54, h[14] = 40, h[18] = (unsigned char)w, h[22] = (unsigned char)n, h[26] = 1, h[28] = 24;
    FILE *f = fopen(path, "wb");
    if (!f)
        return;
    fwrite(h, 1, 54, f);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < w; x++) {
            int in = (x - 8) * (x - 8) + (y - 8) * (y - 8) < 40;
            unsigned char px[3] = { (unsigned char)(in ? 0x30 : 0xF0), (unsigned char)(in ? 0x90 : 0xF0), (unsigned char)(in ? 0xE0 : 0xF0) };
            fwrite(px, 1, 3, f);
        }
    fclose(f);
}

#ifdef _WIN32
#define ROOT_DRIVE "C"
#define DIR_SEP "\\"
#define ONE_ROOT 0
#else
#define ROOT_DRIVE "/"                      /* a system with one root: its drive list is "/" alone */
#define DIR_SEP "/"
#define ONE_ROOT 1
#endif

static int is(const char *a, const char *b) { return a && b && !strcmp(a, b); }

static AxValue S(const char *s) { AxValue v = { AXV_STR, 0, 0, s }; return v; }
static AxValue I(long long i) { AxValue v = { AXV_INT, i, (double)i, NULL }; return v; }
static AxValue B(int b) { AxValue v = { AXV_BOOL, b, b, NULL }; return v; }
static AxValue R(double r) { AxValue v = { AXV_REAL, (long long)r, r, NULL }; return v; }

/* a member's sample value; 0: none to give (a file member with no file) */
static int sample(AxControl *c, const NComp *comp, const NCMember *m, AxValue *v)
{
    const char *n = m->name ? m->name : m->basic;
    static char buf[1300];
    AxValue cur;
    if (is(n, "Width") || is(n, "Height") || is(n, "Length") || (is(n, "Position") && is(comp->name, "TSplitter"))) {
        ax_member_get(c, is(n, "Length") ? (is(comp->name, "THLine") ? "Width" : "Height") : n, NULL, 0, &cur);
        *v = I(cur.i);                     /* its own: the layout kept */
        return 1;
    }
    switch (m->type) {
    case NCT_STR:
    case NCT_TEXT:
        if (is(n, "Drive")) *v = S(ROOT_DRIVE);
        else if (is(n, "Directory")) *v = S(g_dir);
        else if (is(n, "Date")) *v = S("2026-12-03");
        else if (is(n, "Time")) *v = S("14:30:00");
        else if (is(n, "EditMask")) *v = S("000-0000;1;_");
        else if (is(n, "Mask")) *v = S("*.*");
        else if (is(n, "URL")) *v = S("https://example.org/");
        else if (is(n, "FindText")) *v = S("needle");
        else if (is(n, "ReplaceText")) *v = S("pin");
        else if (is(n, "Filter")) *v = S("Text files|*.txt|All files|*.*");
        else if (is(n, "InitialDir")) *v = S(g_dir);
        else if (is(n, "DefaultExt")) *v = S("txt");
        else if (is(n, "Font.Name")) *v = S("Arial");
        else if (is(n, "EditLabel.Caption")) *v = S("Label:");
        else if (is(n, "FileName") && is(comp->name, "TFileListBox")) {
            AxValue first, i0 = I(0);
            ax_member_get(c, "List", &i0, 1, &first);
            snprintf(buf, sizeof(buf), "%s" DIR_SEP "%s", g_dir, first.s ? first.s : "");
            *v = S(buf);
        } else if (is(n, "FileName")) *v = S("C:\\Temp\\sample.txt");
        else if (m->type == NCT_TEXT && is(comp->name, "TMemo")) *v = S("One\nTwo");
        else *v = S("Sample");
        return 1;
    case NCT_BOOL:
        *v = B(!is(n, "Vertical"));
        return 1;
    case NCT_INT:
        if (is(n, "ColCount") || is(n, "RowCount")) *v = I(5);
        else if (is(n, "DefaultColWidth")) *v = I(50);
        else if (is(n, "DefaultRowHeight")) *v = I(20);
        else if (is(n, "Interval")) *v = I(500);
        else if (is(n, "Steps")) *v = I(10);
        else if (is(n, "Year")) *v = I(2026);
        else if (is(n, "Month")) *v = I(12);
        else if (is(n, "Day")) *v = I(3);
        else if (is(n, "Hour")) *v = I(14);
        else if (is(n, "Minute")) *v = I(30);
        else if (is(n, "Second")) *v = I(15);
        else if (is(n, "FillStyle")) *v = I(0);
        else if (is(n, "DrawWidth")) *v = I(2);
        else if (is(n, "ItemIndex") && is(comp->name, "TDriveComboBox")) *v = I(ONE_ROOT ? 0 : 1);   /* ("/" alone) */
        else *v = I(1);
        return 1;
    case NCT_REAL:
        if (is(n, "Position")) *v = R(42);
        else if (is(n, "Min")) *v = R(0);
        else if (is(n, "Max")) *v = R(100);
        else if (is(n, "Font.Size") || is(n, "FontSize")) *v = R(11);
        else if (is(n, "DefaultColWidth")) *v = R(50);
        else if (is(n, "DefaultRowHeight")) *v = R(20);
        else *v = R(2);
        return 1;
    case NCT_COLOR:
        *v = I(0x0000FF);                   /* TColor: red */
        return 1;
    case NCT_ENUM:
        *v = I(1);
        return 1;
    case NCT_LIST:
        if (is(comp->name, "TTreeView")) *v = S("Fruit\nFruit/Apple\nFruit/Pear\nVeg");
        else if (is(comp->name, "TValueListEditor")) *v = S("Name=Ada\nYear=1843");
        else if (is(comp->name, "TImageList")) *v = S(g_pic);
        else if (is(comp->name, "TActionList")) *v = S("Open\nSave");
        else if (is(comp->name, "TColorBox")) *v = S("Ocean=#1060A0");
        else *v = S("One\nTwo\nThree");
        return 1;
    case NCT_FILE:
        if (!g_pic[0])
            return 0;
        *v = S(g_pic);
        return 1;
    case NCT_SIZE:
        ax_member_get(c, "Width", NULL, 0, &cur);
        *v = I(cur.i);
        return 1;
    default:
        return 0;
    }
}

/* a method's or an indexed property's arguments, from its parameters' types */
static int args_of(const NComp *comp, const NCMember *m, AxValue *a)
{
    const char *n = m->name ? m->name : m->basic;
    nctype_t t[8];
    uint32_t req, k = ncomp_params(m, t, 8, &req);
    for (uint32_t i = 0; i < k; i++)
        switch (t[i]) {
        case NCT_STR: a[i] = S(is(n, "Values") || is(n, "SetValue") ? "Name" : is(n, "Add") && is(comp->name, "TImageList")
                               ? g_pic : is(n, "Execute") || is(n, "SetEnabled") || is(n, "IsEnabled") ? "Open"
                               : is(n, "Navigate") ? "https://example.org/" : "Four"); break;
        case NCT_BOOL: a[i] = B(1); break;
        case NCT_REAL: a[i] = R(20 + 10 * (int)i); break;
        case NCT_COLOR: a[i] = I(0x0000FF); break;
        default: a[i] = I(is(n, "Cells") || is(n, "SetCell") ? 1 : is(n, "AddChild") ? 0 : 0); break;
        }
    return (int)k;
}

static const char *code(int r)
{
    switch (r) {
    case AX_MEMBER_OK: return "ok";
    case AX_MEMBER_KEPT: return "kept";
    case AX_MEMBER_NONE: return "none";
    case AX_MEMBER_BADVALUE: return "bad";
    case AX_MEMBER_READONLY: return "readonly";
    case AX_MEMBER_NOTNOW: return "notnow";
    }
    return "?";
}

static int same(const AxValue *a, const AxValue *b)
{
    if (a->type == AXV_STR && b->type == AXV_STR)
        return !strcmp(a->s ? a->s : "", b->s ? b->s : "");
    if (a->type == AXV_REAL || b->type == AXV_REAL)
        return (a->type == AXV_REAL ? a->r : (double)a->i) - (b->type == AXV_REAL ? b->r : (double)b->i) < 0.5 &&
               (b->type == AXV_REAL ? b->r : (double)b->i) - (a->type == AXV_REAL ? a->r : (double)a->i) < 0.5;
    return a->i == b->i;
}

static int worse(int a, int b)                  /* none, bad, readonly, kept, ok */
{
    static const int rank[] = { 0, 1 };
    (void)rank;
    int ra = a == AX_MEMBER_NONE ? 4 : a == AX_MEMBER_BADVALUE ? 3 : a == AX_MEMBER_READONLY ? 2 : a == AX_MEMBER_KEPT;
    int rb = b == AX_MEMBER_NONE ? 4 : b == AX_MEMBER_BADVALUE ? 3 : b == AX_MEMBER_READONLY ? 2 : b == AX_MEMBER_KEPT;
    return ra >= rb ? a : b;
}

static int tot_comp, tot_mem, tot_ok, tot_kept, tot_none, tot_bad, tot_ro, tot_diff, tot_inter, tot_skip, tot_failed;

static void run_one(const NComp *comp, AxControl *c)
{
    int ok = 0, kept = 0, none = 0, bad = 0, ro = 0, diff = 0, inter = 0, skip = 0;
    char problems[2048] = "";
    size_t pl = 0;
    for (int pass = 0; pass < 2; pass++) {
        uint32_t n = 0;
        const NCMember *ms = pass ? ncomp_common(comp, &n) : comp->members;
        if (!pass)
            n = comp->nmembers;
        for (uint32_t i = 0; i < n; i++) {
            const NCMember *m = &ms[i];
            const char *name = m->name ? m->name : m->basic;
            AxValue a[8], v, got;
            int na = args_of(comp, m, a), r = AX_MEMBER_OK, differs = 0;
            if (m->flags & NCM_METHOD) {
                int dialog = is(name, "Execute") && strstr(comp->name, "Dialog") && !strstr(comp->name, "Find") &&
                             !strstr(comp->name, "Replace");
                if (dialog || is(name, "Popup") || is(name, "PopupAtCursor")) {
                    inter++;
                    continue;
                }
                r = ax_member_call(c, name, a, na, &got);
            } else {
                int can_set = (m->flags & (NCM_SET | NCM_DESIGN)) != 0, can_get = (m->flags & (NCM_GET | NCM_DESIGN)) != 0;
                int have = can_set && sample(c, comp, m, &v);
                if (can_set && !have && !can_get) {
                    skip++;
                    continue;
                }
                if (have)
                    r = ax_member_set(c, name, a, na, &v);
                if (can_get) {
                    int g = ax_member_get(c, name, a, na, &got);
                    if (have && r >= 0 && g >= 0 && !same(&v, &got) &&
                        !(is(name, "Value") && (is(comp->name, "TButton") || is(comp->name, "TBitBtn"))))
                        differs = 1;
                    r = worse(r, g);
                }
                if (verbose)
                    printf("    %s.%s = %s %lld%s\n", comp->name, name, got.type == AXV_STR ? got.s : "", got.i, differs ? " (differs)" : "");
            }
            switch (r) {
            case AX_MEMBER_OK: ok++; break;
            case AX_MEMBER_KEPT: kept++; break;
            case AX_MEMBER_NONE: none++; break;
            case AX_MEMBER_BADVALUE: bad++; break;
            case AX_MEMBER_NOTNOW: inter++; continue;   /* (only in its event: a draw grid's drawing in OnDrawCell) */
            default: ro++; break;
            }
            diff += differs;
            if ((r != AX_MEMBER_OK && r != AX_MEMBER_KEPT) || differs)
                pl += (size_t)snprintf(problems + pl, sizeof(problems) - pl, " %s:%s", name, differs ? "differs" : code(r));
            else if (r == AX_MEMBER_KEPT && pl < sizeof(problems) - 64)
                pl += (size_t)snprintf(problems + pl, sizeof(problems) - pl, " %s:kept", name);
        }
    }
    int members = ok + kept + none + bad + ro + inter + skip;
    printf("%-22s %-14s %2d members: ok %d, kept %d, none %d, bad %d, readonly %d, differs %d, interactive %d, skipped %d%s%s\n",
           comp->name, ax_class_name(c), members, ok, kept, none, bad, ro, diff, inter, skip, *problems ? " --" : "", problems);
    tot_comp++, tot_mem += members, tot_ok += ok, tot_kept += kept, tot_none += none, tot_bad += bad, tot_ro += ro;
    tot_diff += diff, tot_inter += inter, tot_skip += skip;
}

#define CELL_W 148
#define CELL_H 96
#define COLS 7

static AxControl *g_made[128];
static const NComp *g_comp[128];

static void make_all(void)
{
    int cell = 0;
    for (uint32_t i = 0; i < ncomp_count(); i++) {
        const NComp *comp = ncomp_at(i);
        char name[64];
        snprintf(name, sizeof(name), "%s1", comp->name + 1);
        int visual = comp->kind < NC_KIND_MENUITEM;
        AxControl *parent = Form1;
        if (visual) {                       /* a cell of its own: its class's name above it */
            char hn[64];
            snprintf(hn, sizeof(hn), "Cell%d", cell);
            AxControl *holder = ax_create_component("TLayout", Form1, hn);
            ax_set_bounds(holder, 8 + (cell % COLS) * CELL_W, 8 + (cell / COLS) * CELL_H, CELL_W - 6, CELL_H - 6);
            AxControl *title = ax_create(AX_LABEL, holder, NULL);
            ax_set_caption(title, comp->name);
            ax_set_bounds(title, 0, 0, 0, 0);
            ax_set_align(title, 1 /* alTop: before a tool bar, a splitter's panel */);
            parent = holder;
            cell++;
            if (is(comp->name, "TSplitter")) {      /* a splitter resizes its neighbour */
                AxControl *left = ax_create(AX_PANEL, holder, "SplitLeft");
                ax_set_bounds(left, 0, 20, 60, 60);
                ax_set_align(left, 3 /* alLeft */);
            }
        }
        AxControl *c = ax_create_component(comp->name, parent, name);
        if (!c) {
            printf("%-22s cannot be made\n", comp->name);
            tot_failed++;
            continue;
        }
        if (visual && !is(comp->name, "TSplitter") && !is(comp->name, "TToolBar") && !is(comp->name, "TStatusBar")) {
            int w = ax_width(c), h = ax_height(c), top = is(comp->name, "TLabeledEdit") ? 36 : 18;
            ax_set_bounds(c, 0, top, w > CELL_W - 8 || w <= 0 ? CELL_W - 8 : w, h > CELL_H - top - 8 || h <= 0 ? CELL_H - top - 8 : h);
        }
        if (is(comp->name, "TSplitter")) {     /* after its panel: aligned ones go in the order of their places */
            ax_set_bounds(c, 70, 20, 3, 60);
            ax_set_align(c, 3);
        }
        g_made[i] = c, g_comp[i] = comp;
    }
}

/* the indexed properties programs set: a cell, a node's text, a pair's key and value; an index missing or out of range is
 * an error and changes nothing */
static void indexed(void)
{
    AxControl *g = ax_create_component("TStringGrid", Form1, "IndexedGrid");
    AxControl *t = ax_create_component("TTreeView", Form1, "IndexedTree");
    AxControl *l = ax_create_component("TValueListEditor", Form1, "IndexedList");
    AxNode kid = ax_node_add(t, ax_node_add(t, -1, "Fruit"), "Apple");
    AxValue x = S("x"), at[2] = { I(1), I(2) }, far[2] = { I(1), I(99) }, i0 = I(0), before = I(-1), past = I(99), k = I(kid);
    AxValue key = S("Name"), key2 = S("Year"), lines = S("Name=Ada"), got;
    ax_member_set(l, "Strings", NULL, 0, &lines);
    int set = !ax_member_set(g, "Cells", at, 2, &x) && !strcmp(ax_cell(g, 1, 2), "x") &&
              !ax_member_set(t, "ItemText", &k, 1, &x) && !strcmp(ax_node_text(t, kid), "x") &&
              !ax_member_set(l, "Values", &key, 1, &x) && !ax_member_set(l, "Values", &key2, 1, &x) &&
              !ax_member_set(l, "Keys", &i0, 1, &x) && !ax_member_get(l, "Strings", NULL, 0, &got) && !strcmp(got.s, "x=x\nYear=x");
    char *title = strdup(ax_cell(l, 0, 0));
    int bad = ax_member_set(g, "Cells", NULL, 0, &x) == AX_MEMBER_BADINDEX && ax_member_set(g, "Cells", at, 1, &x) == AX_MEMBER_BADINDEX &&
              ax_member_set(g, "Cells", far, 2, &x) == AX_MEMBER_BADINDEX && !*ax_cell(g, 0, 0) && !*ax_cell(g, 1, 0) &&
              ax_member_set(t, "ItemText", &past, 1, &x) == AX_MEMBER_BADINDEX && ax_member_set(l, "Keys", &before, 1, &x) == AX_MEMBER_BADINDEX &&
              ax_member_set(l, "Keys", &past, 1, &x) == AX_MEMBER_BADINDEX && !strcmp(ax_cell(l, 0, 0), title);
    printf("indexed: set %s, bad index %s\n", set ? "ok" : "FAIL", bad ? "ok" : "FAIL");
    free(title);
    ax_free(g), ax_free(t), ax_free(l);
}

static void Run(AxControl *s, void *d)
{
    (void)d;
    ax_set_enabled(s, 0);
    ax_begin_update(Form1);                 /* (a thousand changes: painted once) */
    for (uint32_t i = 0; i < ncomp_count(); i++)
        if (g_made[i])
            run_one(g_comp[i], g_made[i]);
    printf("total: %d components (%d not made), %d members: ok %d, kept %d, missing %d, bad %d, readonly %d, differs %d, "
           "interactive %d, skipped %d\n", tot_comp, tot_failed, tot_mem, tot_ok, tot_kept, tot_none, tot_bad, tot_ro,
           tot_diff, tot_inter, tot_skip);
    indexed();
    ax_end_update(Form1);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    for (int i = 1; i < argc; i++)
        if (!strcmp(argv[i], "-v"))
            verbose = 1;
    if (ax_init(argc, argv))
        return 1;
    if (!getcwd(g_dir, sizeof(g_dir)))
        strcpy(g_dir, ".");
    snprintf(g_pic, sizeof(g_pic), "%s" DIR_SEP "desc-sample.bmp", g_dir);
    write_bmp(g_pic);
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "AESXCL: every component of NappBuilder's table");
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    ax_set_client_size(Form1, 8 + COLS * CELL_W, 8 + 8 * CELL_H);     /* (50 visual components: 8 rows of 7) */
    make_all();
    Timer1 = ax_create(AX_TIMER, Form1, "RunTimer");
    ax_set_interval(Timer1, 300);
    ax_on_timer(Timer1, Run, NULL);
    ax_run();
    ax_done();
    remove(g_pic);
    return 0;
}
