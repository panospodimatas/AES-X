/*
 * NappBuilder
 * ncomp: the components' descriptors
 *
 * A component's members: its design properties first (NCM_DESIGN, under their
 * .nform words), then what programs reach at run time. Names are Delphi's and
 * VB6's; where the two languages do a thing differently each has its own
 * member (VB6's Value of a check box is 0, 1 or 2, Delphi's Checked a Boolean).
 * The members of every control (Name, Enabled, Visible, SetFocus) are in
 * i_COMMON, not repeated.
 */

#include "ncomp.h"
#include <string.h>

#define i_N(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))

/* A design property; flags add what programs may do with it */
#define D(word, name, basic, type, flags) {name, basic, word, type, NCM_DESIGN | (flags), NULL, NULL}
#define DE(word, name, basic, values, flags) {name, basic, word, NCT_ENUM, NCM_DESIGN | (flags), values, NULL}
/* A run-time property, a method */
#define P(name, basic, type, flags) {name, basic, NULL, type, flags, NULL, NULL}
#define M(name, basic, type, params) {name, basic, NULL, type, NCM_METHOD, NULL, params}
/* A run-time property with an index: List(i) */
#define PX(name, basic, type, flags, params) {name, basic, NULL, type, flags, NULL, params}

#define i_ALIGN "left|center|right"
#define i_SHAPES "rectangle|square|oval|circle|roundrect|roundsquare"

static const char *i_PAGES[] = {"buttons", "input", "display", "additional", "containers", "drawn", "dialogs", "system"};

/*---------------------------------------------------------------------------*/
/* Members */

static const NCMember i_COMMON[] = {
    P("Name", "Name", NCT_STR, NCM_GET),
    P("Enabled", "Enabled", NCT_BOOL, NCM_RW),
    P("Visible", "Visible", NCT_BOOL, NCM_RW),
    M("SetFocus", "SetFocus", NCT_VOID, ""),
    P(NULL, "Index", NCT_INT, NCM_GET | NCM_HIDDEN)};

static const NCMember i_MENU_COMMON[] = {
    P("Name", "Name", NCT_STR, NCM_GET),
    P("Enabled", "Enabled", NCT_BOOL, NCM_RW),
    P("Visible", "Visible", NCT_BOOL, NCM_RW),
    P(NULL, "Index", NCT_INT, NCM_GET | NCM_HIDDEN)};

static const NCMember i_TIMER_COMMON[] = {
    P("Name", "Name", NCT_STR, NCM_GET),
    P("Enabled", "Enabled", NCT_BOOL, NCM_RW)};

/* The font of labels, buttons and edits */
#define i_FONT                                                  \
    D("fontsize", "Font.Size", "FontSize", NCT_REAL, 0),        \
        D("bold", "Font.Bold", "FontBold", NCT_BOOL, 0),        \
        D("italic", "Font.Italic", "FontItalic", NCT_BOOL, 0)

#define i_DISABLED D("disabled", "Enabled", "Enabled", NCT_BOOL, NCM_INVERT)

static const NCMember i_LABEL[] = {
    D("text", "Caption", "Caption", NCT_TEXT, NCM_RW),
    D("width", "Width", "Width", NCT_REAL, 0),
    DE("align", "Alignment", "Alignment", i_ALIGN, 0),
    i_FONT,
    D("multiline", "WordWrap", "WordWrap", NCT_BOOL, 0),
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW)};

static const NCMember i_BUTTON[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    i_FONT,
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW),
    P(NULL, "Value", NCT_BOOL, NCM_RW)};

static const NCMember i_CHECK[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    i_FONT,
    D("checked", "Checked", NULL, NCT_BOOL, NCM_RW),
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW),
    P(NULL, "Value", NCT_INT, NCM_RW)};

static const NCMember i_RADIO[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    i_FONT,
    D("checked", "Checked", NULL, NCT_BOOL, NCM_RW),
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW),
    P(NULL, "Value", NCT_BOOL, NCM_RW)};

static const NCMember i_EDIT[] = {
    D("text", "Text", "Text", NCT_TEXT, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    D("height", "Height", "Height", NCT_REAL, 0),
    DE("align", "Alignment", "Alignment", i_ALIGN, 0),
    D("placeholder", "TextHint", NULL, NCT_STR, 0),
    i_FONT,
    D("password", "Password", "Password", NCT_BOOL, 0),
    D("multiline", "MultiLine", "MultiLine", NCT_BOOL, 0),
    D("readonly", "ReadOnly", NULL, NCT_BOOL, NCM_RW),
    i_DISABLED,
    P(NULL, "Locked", NCT_BOOL, NCM_SET)};

/* An edit with a mask: Delphi's characters (0 9 L l A a C c, the others written as they are) */
static const NCMember i_MASKEDIT[] = {
    D("text", "Text", "Text", NCT_TEXT, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    DE("align", "Alignment", "Alignment", i_ALIGN, 0),
    i_FONT,
    D("readonly", "ReadOnly", NULL, NCT_BOOL, NCM_RW),
    i_DISABLED,
    D("mask", "EditMask", "Mask", NCT_STR, NCM_RW | NCM_EXTRA),
    P("ClipText", "ClipText", NCT_STR, NCM_GET),
    P("IsComplete", "IsComplete", NCT_BOOL, NCM_GET)};

/* What lists have at run time: VB6's AddItem and List, Delphi's Items */
#define i_LIST_RUN                                         \
    P("Items", NULL, NCT_LIST, NCM_RW),                    \
        M(NULL, "AddItem", NCT_VOID, "Item: string"),      \
        M("Clear", "Clear", NCT_VOID, ""),                 \
        M(NULL, "RemoveItem", NCT_VOID, "Index: Integer"), \
        P(NULL, "ListCount", NCT_INT, NCM_GET),            \
        PX(NULL, "List", NCT_STR, NCM_GET, "Index: Integer"),                 \
        P("Text", "Text", NCT_STR, NCM_GET)

static const NCMember i_POPUP[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("item", "Items", "List", NCT_LIST, 0),
    D("select", "ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    i_DISABLED,
    i_LIST_RUN};

static const NCMember i_COMBO[] = {
    D("text", "Text", "Text", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("item", "Items", "List", NCT_LIST, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    DE("align", "Alignment", "Alignment", i_ALIGN, 0),
    D("placeholder", "TextHint", NULL, NCT_STR, 0),
    i_DISABLED,
    P("ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    i_LIST_RUN};

static const NCMember i_LISTBOX[] = {
    D("item", "Items", "List", NCT_LIST, 0),
    D("select", "ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    D("size", "Width", "Width", NCT_SIZE, 0),
    i_DISABLED,
    D("checkbox", "CheckBoxes", "CheckBoxes", NCT_BOOL, 0),
    D("multisel", "MultiSelect", "MultiSelect", NCT_BOOL, 0),
    i_LIST_RUN};

static const NCMember i_CHECKLISTBOX[] = {
    D("item", "Items", "List", NCT_LIST, 0),
    D("select", "ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    D("size", "Width", "Width", NCT_SIZE, 0),
    i_DISABLED,
    D("multisel", "MultiSelect", "MultiSelect", NCT_BOOL, 0),
    i_LIST_RUN};

/* The range: design properties nform keeps as text, set by the run time (0 to 100 when not said) */
#define i_RANGE                                           \
    D("min", "Min", "Min", NCT_REAL, NCM_RW | NCM_EXTRA), \
        D("max", "Max", "Max", NCT_REAL, NCM_RW | NCM_EXTRA)

static const NCMember i_SLIDER[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("value", "Position", "Value", NCT_REAL, NCM_RW),
    D("steps", "Steps", "Steps", NCT_INT, 0),
    D("vertical", "Vertical", "Vertical", NCT_BOOL, 0),
    i_DISABLED,
    i_RANGE};

/* A scroll bar (VB6's HScrollBar and VScrollBar: Vertical says which): whole numbers */
static const NCMember i_SCROLLBAR[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("vertical", "Vertical", "Vertical", NCT_BOOL, 0),
    D("min", "Min", "Min", NCT_INT, NCM_RW | NCM_EXTRA),
    D("max", "Max", "Max", NCT_INT, NCM_RW | NCM_EXTRA),
    D("value", "Position", "Value", NCT_INT, NCM_RW),
    P("SmallChange", "SmallChange", NCT_INT, NCM_RW),
    P("LargeChange", "LargeChange", NCT_INT, NCM_RW),
    P("PageSize", NULL, NCT_INT, NCM_RW),
    i_DISABLED};

static const NCMember i_PROGRESS[] = {
    D("width", "Width", "Width", NCT_REAL, 0),
    D("value", "Position", "Value", NCT_REAL, NCM_RW),
    i_RANGE};

static const NCMember i_UPDOWN[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    i_DISABLED};

static const NCMember i_TEXTVIEW[] = {
    D("text", "Text", "Text", NCT_TEXT, NCM_RW),
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("readonly", "ReadOnly", NULL, NCT_BOOL, 0),
    i_DISABLED,
    D("nowrap", "WordWrap", "WordWrap", NCT_BOOL, NCM_INVERT),
    P(NULL, "Locked", NCT_BOOL, NCM_SET | NCM_HIDDEN)};

/* Text in styles: what is set (SelAttributes) is the style of what comes, SelText or Append */
static const NCMember i_RICHEDIT[] = {
    D("text", "Text", "Text", NCT_TEXT, NCM_RW),
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("readonly", "ReadOnly", NULL, NCT_BOOL, 0),
    i_DISABLED,
    D("nowrap", "WordWrap", "WordWrap", NCT_BOOL, NCM_INVERT),
    P("SelAttributes.Name", "SelFontName", NCT_STR, NCM_SET),
    P("SelAttributes.Size", "SelFontSize", NCT_REAL, NCM_SET),
    P("SelAttributes.Bold", "SelBold", NCT_BOOL, NCM_SET),
    P("SelAttributes.Italic", "SelItalic", NCT_BOOL, NCM_SET),
    P("SelAttributes.Color", "SelColor", NCT_COLOR, NCM_SET),
    P("SelText", "SelText", NCT_STR, NCM_SET),
    M("Append", "AddText", NCT_VOID, "Text: string"),
    M("Select", "Select", NCT_VOID, "Start, Length: Integer"),
    M("ApplyToSelection", "ApplyToSelection", NCT_VOID, ""),
    M("Clear", "Clear", NCT_VOID, "")};

static const NCMember i_VIEW[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("scroll", "Scrollbars", "ScrollBars", NCT_BOOL, 0)};

static const NCMember i_LINE[] = {
    D("length", "Length", "Length", NCT_REAL, 0)};

/* A line from one point to another, of what holds it (VB6's Line) */
static const NCMember i_LINE2[] = {
    P("X1", "X1", NCT_REAL, NCM_RW),
    P("Y1", "Y1", NCT_REAL, NCM_RW),
    P("X2", "X2", NCT_REAL, NCM_RW),
    P("Y2", "Y2", NCT_REAL, NCM_RW),
    D("color", "Pen.Color", "BorderColor", NCT_COLOR, NCM_RW),
    D("border", "Pen.Width", "BorderWidth", NCT_REAL, NCM_RW),
    P("BorderStyle", "BorderStyle", NCT_INT, NCM_RW)};

/* A bar of four buttons, first, previous, next and last (VB6's Data; what it shows of a database is gxBasic's run time's) */
static const NCMember i_DATABAR[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    i_FONT,
    i_DISABLED,
    P("Button", NULL, NCT_INT, NCM_GET)};

static const NCMember i_USERCTL[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("size", "Width", "Width", NCT_SIZE, 0)};

static const NCMember i_IMAGE[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("picture", "Picture", "Picture", NCT_FILE, NCM_RW),
    D("stretch", "Stretch", "Stretch", NCT_BOOL, NCM_RW)};

static const NCMember i_TABLE[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("column", "Columns", "ColumnHeaders", NCT_LIST, 0),
    D("multisel", "MultiSelect", "MultiSelect", NCT_BOOL, 0)};

static const NCMember i_WEB[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("url", "URL", "URL", NCT_STR, 0),
    M("Navigate", "Navigate", NCT_VOID, "URL: string")};

static const NCMember i_PICTURE[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("picture", "Picture", "Picture", NCT_FILE, NCM_RW),
    D("color", "Font.Color", "ForeColor", NCT_COLOR, NCM_RW),
    D("back", "Color", "BackColor", NCT_COLOR, NCM_RW),
    M(NULL, "Cls", NCT_VOID, ""),
    M(NULL, "PSet", NCT_VOID, "X, Y: Single; Color: Integer = -1"),
    M(NULL, "Line", NCT_VOID, "X1, Y1, X2, Y2: Single; Color: Integer = -1"),
    M(NULL, "Circle", NCT_VOID, "X, Y, Radius: Single; Color: Integer = -1"),
    M(NULL, "Print", NCT_VOID, "Text: string"),
    M("Refresh", "Refresh", NCT_VOID, ""),
    P(NULL, "FillColor", NCT_COLOR, NCM_RW),
    P(NULL, "FillStyle", NCT_INT, NCM_RW),
    P(NULL, "DrawWidth", NCT_INT, NCM_RW),
    P(NULL, "CurrentX", NCT_REAL, NCM_RW),
    P(NULL, "CurrentY", NCT_REAL, NCM_RW),
    P(NULL, "ScaleWidth", NCT_REAL, NCM_GET),
    P(NULL, "ScaleHeight", NCT_REAL, NCM_GET),
    P(NULL, "AutoRedraw", NCT_BOOL, NCM_RW),
    P(NULL, "FontSize", NCT_REAL, NCM_RW),
    P(NULL, "FontBold", NCT_BOOL, NCM_RW)};

static const NCMember i_SHAPE[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    DE("shape", "Shape", "Shape", i_SHAPES, NCM_RW),
    D("color", "Pen.Color", "BorderColor", NCT_COLOR, NCM_RW),
    D("fill", "Brush.Color", "FillColor", NCT_COLOR, NCM_RW),
    D("border", "Pen.Width", "BorderWidth", NCT_REAL, NCM_RW),
    P(NULL, "FillStyle", NCT_INT, NCM_RW),
    P(NULL, "BackColor", NCT_COLOR, NCM_RW),
    P(NULL, "BackStyle", NCT_INT, NCM_RW)};

#define i_FS_RUN                                  \
    PX(NULL, "List", NCT_STR, NCM_GET, "Index: Integer"),            \
        P(NULL, "ListCount", NCT_INT, NCM_GET),   \
        P("ItemIndex", "ListIndex", NCT_INT, NCM_RW), \
        M("Refresh", "Refresh", NCT_VOID, "")

static const NCMember i_DRIVE[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    i_DISABLED,
    P("Drive", "Drive", NCT_STR, NCM_RW),
    i_FS_RUN};

static const NCMember i_DIR[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    i_DISABLED,
    P("Directory", "Path", NCT_STR, NCM_RW),
    i_FS_RUN};

static const NCMember i_FILE[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("pattern", "Mask", "Pattern", NCT_STR, NCM_RW),
    i_DISABLED,
    D("multisel", "MultiSelect", "MultiSelect", NCT_BOOL, 0),
    P("Directory", "Path", NCT_STR, NCM_RW),
    P("FileName", "FileName", NCT_STR, NCM_RW),
    P(NULL, "Selected", NCT_BOOL, NCM_RW),
    P(NULL, "Hidden", NCT_BOOL, NCM_RW),
    P(NULL, "System", NCT_BOOL, NCM_RW),
    i_FS_RUN};

/* Drawn by the run time on a view (ncdraw.c) */
static const NCMember i_BEVEL[] = {
    DE("bevel", "Shape", "Shape", "box|frame|topline|bottomline|leftline|rightline|spacer", NCM_RW | NCM_EXTRA),
    DE("style", "Style", "Style", "lowered|raised", NCM_RW | NCM_EXTRA),
    D("size", "Width", "Width", NCT_SIZE, 0)};

static const NCMember i_HEADER[] = {
    D("section", "Sections", "Sections", NCT_LIST, NCM_EXTRA),
    D("size", "Width", "Width", NCT_SIZE, 0),
    P("SectionCount", "SectionCount", NCT_INT, NCM_GET),
    PX("SectionText", "SectionText", NCT_STR, NCM_GET, "Index: Integer"),
    P("ClickedSection", "ClickedSection", NCT_INT, NCM_GET),
    M("AddSection", "AddSection", NCT_VOID, "Text: string"),
    M("ClearSections", "ClearSections", NCT_VOID, "")};

/* Grids: cells of text; a value list's Key=Value rows */
#define i_GRID_RUN                                                              \
    P("Col", "Col", NCT_INT, NCM_RW),                                           \
        P("Row", "Row", NCT_INT, NCM_RW),                                       \
        D("colwidth", "DefaultColWidth", "DefaultColWidth", NCT_REAL, NCM_RW | NCM_EXTRA), \
        D("rowheight", "DefaultRowHeight", "DefaultRowHeight", NCT_REAL, NCM_RW | NCM_EXTRA)

static const NCMember i_STRINGGRID[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("colcount", "ColCount", "Cols", NCT_INT, NCM_RW | NCM_EXTRA),
    D("rowcount", "RowCount", "Rows", NCT_INT, NCM_RW | NCM_EXTRA),
    D("fixedcols", "FixedCols", "FixedCols", NCT_INT, NCM_RW | NCM_EXTRA),
    D("fixedrows", "FixedRows", "FixedRows", NCT_INT, NCM_RW | NCM_EXTRA),
    i_GRID_RUN,
    PX("Cells", "Cell", NCT_STR, NCM_RW, "ACol, ARow: Integer"),
    M("SetCell", "SetCell", NCT_VOID, "ACol, ARow: Integer; Value: string")};

/* A grid the program draws: in OnDrawCell, DrawCol and DrawRow tell which cell, and the drawing
 * members draw in it (its own coordinates, from its top left) */
static const NCMember i_DRAWGRID[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("colcount", "ColCount", "Cols", NCT_INT, NCM_RW | NCM_EXTRA),
    D("rowcount", "RowCount", "Rows", NCT_INT, NCM_RW | NCM_EXTRA),
    D("fixedcols", "FixedCols", "FixedCols", NCT_INT, NCM_RW | NCM_EXTRA),
    D("fixedrows", "FixedRows", "FixedRows", NCT_INT, NCM_RW | NCM_EXTRA),
    i_GRID_RUN,
    P("DrawCol", "DrawCol", NCT_INT, NCM_GET),
    P("DrawRow", "DrawRow", NCT_INT, NCM_GET),
    P("CellWidth", "CellWidth", NCT_REAL, NCM_GET),
    P("CellHeight", "CellHeight", NCT_REAL, NCM_GET),
    P("Canvas.Font.Color", "ForeColor", NCT_COLOR, NCM_SET),
    M("FillCell", "FillCell", NCT_VOID, "Color: TColor"),
    M("TextOut", "TextOut", NCT_VOID, "X, Y: Single; Text: string"),
    M("Line", "DrawLine", NCT_VOID, "X1, Y1, X2, Y2: Single; Color: TColor")};

/* A tree: nodes under nodes ("node \"Fruit/Apple\"": Apple under Fruit), each by index */
static const NCMember i_TREEVIEW[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("node", "Items", "Nodes", NCT_LIST, NCM_EXTRA),
    P("Count", "Count", NCT_INT, NCM_GET),
    PX("ItemText", "NodeText", NCT_STR, NCM_RW, "Index: Integer"),
    PX("ParentIndex", "Parent", NCT_INT, NCM_GET, "Index: Integer"),
    P("Selected", "SelectedIndex", NCT_INT, NCM_RW),
    P("SelectedPath", "SelectedPath", NCT_STR, NCM_GET),
    M("AddChild", "Add", NCT_INT, "Parent: Integer; Text: string"),
    M("Expand", "Expand", NCT_VOID, "Index: Integer"),
    M("Collapse", "Collapse", NCT_VOID, "Index: Integer"),
    M("Clear", "Clear", NCT_VOID, "")};

static const NCMember i_VALUELIST[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("pair", "Strings", "Pairs", NCT_LIST, NCM_EXTRA),
    i_GRID_RUN,
    P("Count", "Count", NCT_INT, NCM_GET),
    PX("Keys", "Key", NCT_STR, NCM_RW, "Index: Integer"),
    PX("Values", "Value", NCT_STR, NCM_RW, "Key: string"),
    M("SetValue", "SetValue", NCT_VOID, "Key, Value: string"),
    M("InsertRow", "InsertRow", NCT_VOID, "Key, Value: string")};

/* Dates: "YYYY-MM-DD" (none: today), its parts as numbers (VB6's MonthView and DTPicker) */
#define i_DATE_PARTS                               \
    P("Year", "Year", NCT_INT, NCM_RW),            \
        P("Month", "Month", NCT_INT, NCM_RW),      \
        P("Day", "Day", NCT_INT, NCM_RW),          \
        P("DayOfWeek", "DayOfWeek", NCT_INT, NCM_GET)

static const NCMember i_MONTHCAL[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("date", "Date", "Value", NCT_STR, NCM_RW | NCM_EXTRA),
    DE("weekstart", "FirstDayOfWeek", "StartOfWeek", "monday|tuesday|wednesday|thursday|friday|saturday|sunday", NCM_RW | NCM_EXTRA),
    i_DATE_PARTS};

static const NCMember i_DATETIME[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    D("date", "Date", "Value", NCT_STR, NCM_RW | NCM_EXTRA),
    D("time", "Time", "Time", NCT_STR, NCM_RW | NCM_EXTRA),
    DE("kind", "Kind", "Kind", "date|time", NCM_RW | NCM_EXTRA),
    i_DATE_PARTS,
    P("Hour", "Hour", NCT_INT, NCM_RW),
    P("Minute", "Minute", NCT_INT, NCM_RW),
    P("Second", "Second", NCT_INT, NCM_RW)};

/* A colour box: TColor values (0x00BBGGRR), Delphi's colours by its style, others added */
static const NCMember i_COLORBOX[] = {
    D("size", "Width", "Width", NCT_SIZE, 0),
    DE("style", "Style", "Style", "standard|extended", NCM_RW | NCM_EXTRA),
    D("custom", "CustomColors", "CustomColors", NCT_LIST, NCM_EXTRA),
    D("selected", "Selected", "Selected", NCT_COLOR, NCM_RW | NCM_EXTRA),
    P("ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    P("Count", "ListCount", NCT_INT, NCM_GET),
    PX("Colors", "Colors", NCT_COLOR, NCM_GET, "Index: Integer"),
    PX("ColorNames", "List", NCT_STR, NCM_GET, "Index: Integer"),
    M("AddColor", "AddColor", NCT_VOID, "Color: TColor; Name: string")};

/* Buttons with a picture; a flat one (a tool bar's) */
static const NCMember i_BITBTN[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    D("picture", "Glyph", "Picture", NCT_FILE, 0),
    i_FONT,
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW),
    P(NULL, "Value", NCT_BOOL, NCM_RW)};

static const NCMember i_SPEEDBTN[] = {
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("picture", "Glyph", "Picture", NCT_FILE, 0),
    i_DISABLED,
    P(NULL, "Value", NCT_BOOL, NCM_RW)};

/* An edit with its caption beside it */
static const NCMember i_LABELEDIT[] = {
    D("text", "Text", "Text", NCT_TEXT, NCM_RW),
    D("label", "EditLabel.Caption", "LabelCaption", NCT_STR, NCM_RW | NCM_EXTRA),
    D("tooltip", "Hint", "ToolTipText", NCT_STR, 0),
    D("width", "Width", "Width", NCT_REAL, 0),
    D("placeholder", "TextHint", NULL, NCT_STR, 0),
    D("password", "Password", "Password", NCT_BOOL, 0),
    D("readonly", "ReadOnly", NULL, NCT_BOOL, NCM_RW),
    i_DISABLED,
    P(NULL, "Locked", NCT_BOOL, NCM_SET)};

/* A label in a frame; a status bar's text */
static const NCMember i_STATICTEXT[] = {
    D("text", "Caption", "Caption", NCT_TEXT, NCM_RW),
    D("width", "Width", "Width", NCT_REAL, 0),
    DE("align", "Alignment", "Alignment", i_ALIGN, 0),
    i_FONT,
    i_DISABLED,
    P(NULL, "Text", NCT_STR, NCM_RW)};

static const NCMember i_STATUSBAR[] = {
    D("text", "SimpleText", "SimpleText", NCT_STR, NCM_RW)};

/* Containers: a layout cell's components, their own layout inside (Name, Enabled, Visible besides) */
static const NCMember i_PANEL[] = {
    D("back", "Color", "BackColor", NCT_COLOR, NCM_RW)};

static const NCMember i_GROUPBOX[] = {
    D("group", "Caption", "Caption", NCT_STR, NCM_RW)};

static const NCMember i_TOOLBAR[] = {
    D("back", "Color", "BackColor", NCT_COLOR, NCM_RW)};

/* Radio buttons from items, in a titled frame */
static const NCMember i_RADIOGROUP[] = {
    D("text", "Caption", "Caption", NCT_STR, NCM_RW),
    D("item", "Items", "List", NCT_LIST, 0),
    D("select", "ItemIndex", "ListIndex", NCT_INT, NCM_RW),
    i_DISABLED,
    P(NULL, "ListCount", NCT_INT, NCM_GET),
    PX(NULL, "List", NCT_STR, NCM_GET, "Index: Integer")};

/* Pages under tabs: each column of its layout is a page */
static const NCMember i_PAGECONTROL[] = {
    D("page", "Pages", "TabCaptions", NCT_LIST, NCM_EXTRA),
    P("ActivePageIndex", "Tab", NCT_INT, NCM_RW),
    P("PageCount", "Tabs", NCT_INT, NCM_GET)};

/* Tabs over one layout: the program changes what it shows (OnChange) */
static const NCMember i_TABCONTROL[] = {
    D("tab", "Tabs", "Tabs", NCT_LIST, NCM_EXTRA),
    P("TabIndex", "SelectedTab", NCT_INT, NCM_RW),
    P("TabCount", "TabCount", NCT_INT, NCM_GET),
    PX("TabText", "TabText", NCT_STR, NCM_GET, "Index: Integer")};

/* Two halves of its layout (2 x 1: left and right; 1 x 2: top and bottom), a bar between them */
static const NCMember i_SPLITTER[] = {
    D("position", "Position", "Position", NCT_INT, NCM_EXTRA | NCM_RW)};

static const NCMember i_SCROLLBOX[] = {
    D("size", "Width", "Width", NCT_SIZE, 0)};

static const NCMember i_MENUITEM[] = {
    P("Caption", "Caption", NCT_STR, NCM_RW),
    P("Checked", "Checked", NCT_BOOL, NCM_RW)};

static const NCMember i_TIMER[] = {
    P("Interval", "Interval", NCT_INT, NCM_RW)};

/* Not in a cell (NC_KIND_NONVISUAL, ncnonvis.c): the system's dialogs (ncdialog.h), Execute True when chosen */
#define i_FILEDLG                                                          \
    D("title", "Title", "DialogTitle", NCT_STR, NCM_RW | NCM_EXTRA),       \
        D("filter", "Filter", "Filter", NCT_STR, NCM_RW | NCM_EXTRA),      \
        D("filterindex", "FilterIndex", "FilterIndex", NCT_INT, NCM_RW | NCM_EXTRA), \
        D("initialdir", "InitialDir", "InitDir", NCT_STR, NCM_RW | NCM_EXTRA), \
        D("defaultext", "DefaultExt", "DefaultExt", NCT_STR, NCM_RW | NCM_EXTRA), \
        D("filename", "FileName", "FileName", NCT_STR, NCM_RW | NCM_EXTRA), \
        P("FileTitle", "FileTitle", NCT_STR, NCM_GET),                     \
        M("Execute", "Execute", NCT_BOOL, "")

static const NCMember i_FILEDLG_M[] = {i_FILEDLG};

static const NCMember i_FOLDERDLG[] = {
    D("title", "Title", "DialogTitle", NCT_STR, NCM_RW | NCM_EXTRA),
    D("initialdir", "InitialDir", "InitDir", NCT_STR, NCM_RW | NCM_EXTRA),
    D("filename", "FileName", "FileName", NCT_STR, NCM_RW | NCM_EXTRA),
    M("Execute", "Execute", NCT_BOOL, "")};

static const NCMember i_COLORDLG[] = {
    D("selected", "Color", "Color", NCT_COLOR, NCM_RW | NCM_EXTRA),
    M("Execute", "Execute", NCT_BOOL, "")};

static const NCMember i_FONTDLG[] = {
    D("fontname", "Font.Name", "FontName", NCT_STR, NCM_RW | NCM_EXTRA),
    D("points", "Font.Size", "FontSize", NCT_REAL, NCM_RW | NCM_EXTRA),
    D("fontbold", "Font.Bold", "FontBold", NCT_BOOL, NCM_RW | NCM_EXTRA),
    D("fontitalic", "Font.Italic", "FontItalic", NCT_BOOL, NCM_RW | NCM_EXTRA),
    P("Font.Underline", "FontUnderline", NCT_BOOL, NCM_RW),
    P("Font.StrikeOut", "FontStrikethru", NCT_BOOL, NCM_RW),
    P("Font.Color", "Color", NCT_COLOR, NCM_RW),
    M("Execute", "Execute", NCT_BOOL, "")};

/* Find and replace: a window of the program's own, which stays while the program searches (OnFind, OnReplace) */
#define i_FINDDLG                                                          \
    D("findtext", "FindText", "FindText", NCT_STR, NCM_RW | NCM_EXTRA),    \
        D("matchcase", "MatchCase", "MatchCase", NCT_BOOL, NCM_RW | NCM_EXTRA), \
        D("wholeword", "WholeWord", "WholeWord", NCT_BOOL, NCM_RW | NCM_EXTRA), \
        D("up", "Up", "Up", NCT_BOOL, NCM_RW | NCM_EXTRA),                 \
        M("Execute", "Execute", NCT_BOOL, ""),                             \
        M("CloseDialog", "CloseDialog", NCT_VOID, "")

static const NCMember i_FINDDLG_M[] = {i_FINDDLG};

static const NCMember i_REPLACEDLG[] = {
    i_FINDDLG,
    D("replacetext", "ReplaceText", "ReplaceText", NCT_STR, NCM_RW | NCM_EXTRA),
    P("ReplaceAll", "ReplaceAll", NCT_BOOL, NCM_GET)};

/* Pictures from files, by index; the files are found from the program's folder */
static const NCMember i_IMAGELIST[] = {
    D("image", "Images", "ListImages", NCT_LIST, NCM_EXTRA),
    P("Count", "Count", NCT_INT, NCM_GET),
    PX("FileNames", "FileName", NCT_STR, NCM_GET, "Index: Integer"),
    M("Add", "Add", NCT_INT, "FileName: string"),
    M("Delete", "Remove", NCT_VOID, "Index: Integer"),
    M("Clear", "Clear", NCT_VOID, "")};

/* Actions by name: Execute runs OnExecute (ActionName tells which) when the action is enabled */
static const NCMember i_ACTIONLIST[] = {
    D("action", "Actions", "Actions", NCT_LIST, NCM_EXTRA),
    P("Count", "Count", NCT_INT, NCM_GET),
    PX("ActionNames", "Action", NCT_STR, NCM_GET, "Index: Integer"),
    P("ActionName", "ActionName", NCT_STR, NCM_GET),
    M("Execute", "Execute", NCT_BOOL, "Name: string"),
    M("SetEnabled", "SetEnabled", NCT_VOID, "Name: string; Value: Boolean"),
    M("IsEnabled", "IsEnabled", NCT_BOOL, "Name: string"),
    M("Add", "Add", NCT_VOID, "Name: string")};

/* Its items are menu items of the form's (the .nform's item, menu and separator in its braces) */
static const NCMember i_POPUPMENU[] = {
    P("Count", "Count", NCT_INT, NCM_GET),
    M("Popup", "Popup", NCT_VOID, "X: Integer; Y: Integer"),
    M("PopupAtCursor", "PopupAtCursor", NCT_VOID, "")};

/*---------------------------------------------------------------------------*/
/* Events */

#define E_CLICK {"OnClick", "Click", NC_EV_CLICK, "Sender: TObject"}
#define E_CHANGE {"OnChange", "Change", NC_EV_CHANGE, "Sender: TObject"}
#define E_ENTER {"OnEnter", "GotFocus", NC_EV_GOTFOCUS, "Sender: TObject"}
#define E_EXIT {"OnExit", "LostFocus", NC_EV_LOSTFOCUS, "Sender: TObject"}
#define E_KEYPRESS {"OnKeyPress", "KeyPress", NC_EV_KEYPRESS, "Sender: TObject; var Key: Char"}
#define E_DBLCLICK {"OnDblClick", "DblClick", NC_EV_DBLCLICK, "Sender: TObject"}
#define E_MOUSEDOWN {"OnMouseDown", "MouseDown", NC_EV_MOUSEDOWN, "Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer"}
#define E_MOUSEMOVE {"OnMouseMove", "MouseMove", NC_EV_MOUSEMOVE, "Sender: TObject; Shift: TShiftState; X, Y: Integer"}
#define E_MOUSEUP {"OnMouseUp", "MouseUp", NC_EV_MOUSEUP, "Sender: TObject; Button: TMouseButton; Shift: TShiftState; X, Y: Integer"}

static const NCEvent i_EV_CLICK[] = {E_CLICK};
static const NCEvent i_EV_CHANGE[] = {E_CHANGE};
static const NCEvent i_EV_EDIT[] = {E_CHANGE, E_ENTER, E_EXIT, E_KEYPRESS};
static const NCEvent i_EV_COMBO[] = {E_CLICK, E_CHANGE, E_ENTER, E_EXIT, E_KEYPRESS};
static const NCEvent i_EV_LIST[] = {E_CLICK, E_DBLCLICK};
static const NCEvent i_EV_PICTURE[] = {E_CLICK, E_DBLCLICK, {"OnPaint", "Paint", NC_EV_PAINT, "Sender: TObject"}, E_MOUSEDOWN, E_MOUSEMOVE, E_MOUSEUP};
static const NCEvent i_EV_PAINTBOX[] = {E_CLICK, E_MOUSEDOWN, E_MOUSEMOVE, E_MOUSEUP};
static const NCEvent i_EV_MOUSE[] = {E_MOUSEDOWN, E_MOUSEMOVE, E_MOUSEUP};
static const NCEvent i_EV_DIR[] = {E_CLICK, E_CHANGE};
static const NCEvent i_EV_FILE[] = {E_CLICK, E_DBLCLICK, {"OnPathChange", "PathChange", NC_EV_PATHCHANGE, "Sender: TObject"}, {"OnPatternChange", "PatternChange", NC_EV_PATTERNCHANGE, "Sender: TObject"}};
static const NCEvent i_EV_DRAWCELL[] = {E_CLICK, {"OnDrawCell", "DrawCell", NC_EV_DRAWCELL, "Sender: TObject"}};
static const NCEvent i_EV_TIMER[] = {{"OnTimer", "Timer", NC_EV_TIMER, "Sender: TObject"}};
static const NCEvent i_EV_FIND[] = {{"OnFind", "Find", NC_EV_FIND, "Sender: TObject"}};
static const NCEvent i_EV_REPLACE[] = {{"OnFind", "Find", NC_EV_FIND, "Sender: TObject"}, {"OnReplace", "Replace", NC_EV_REPLACE, "Sender: TObject"}};
static const NCEvent i_EV_EXECUTE[] = {{"OnExecute", "Execute", NC_EV_EXECUTE, "Sender: TObject"}};

/*---------------------------------------------------------------------------*/
/* The components, the base one of each kind first */

#define C(m) m, i_N(m)
#define NOEV NULL, 0
#define i_VIEWEV "click down up drag move enter exit wheel keydown keyup draw overlay size scroll focus resignfocus acceptfocus"

static const NComp i_COMPS[] = {
    {"TLabel", "Label", "label", "Label", "StdCtrls", "display", NC_KIND_LABEL, "Label", NULL, "click", C(i_LABEL), C(i_EV_CLICK), "Text the user does not edit", NULL},
    {"TButton", "CommandButton", "button", "Button", "StdCtrls", "buttons", NC_KIND_BUTTON, "Button", NULL, "click", C(i_BUTTON), C(i_EV_CLICK), "A push button", NULL},
    {"TCheckBox", "CheckBox", "check", "Check box", "StdCtrls", "buttons", NC_KIND_CHECK, "Button", NULL, "click", C(i_CHECK), C(i_EV_CLICK), "On or off", NULL},
    {"TCheckBox3", "CheckBox", "check3", "Three-state check box", "StdCtrls", "buttons", NC_KIND_CHECK3, "Button", NULL, "click", C(i_CHECK), C(i_EV_CLICK), "On, off or mixed (Delphi's TCheckBox with AllowGrayed)", NULL},
    {"TRadioButton", "OptionButton", "radio", "Radio button", "StdCtrls", "buttons", NC_KIND_RADIO, "Button", NULL, "click", C(i_RADIO), C(i_EV_CLICK), "One of a group: the radio buttons of one layout", NULL},
    {"TEdit", "TextBox", "edit", "Edit", "StdCtrls", "input", NC_KIND_EDIT, "Edit", NULL, "change filter focus", C(i_EDIT), C(i_EV_EDIT), "A line of text the user edits (or several, multiline)", NULL},
    {"TMaskEdit", "MaskEdBox", "maskedit", "Mask edit", "Mask", "additional", NC_KIND_EDIT, "Edit", NULL, "focus", C(i_MASKEDIT), C(i_EV_CHANGE), "An edit that takes only what its mask lets in (EditMask: 0 digit, L letter, A either, C any; lower case: may be left out)", NULL},
    {"TComboBox", "ComboBox", "combo", "Combo box", "StdCtrls", "input", NC_KIND_COMBO, "Combo", NULL, "change filter focus select", C(i_COMBO), C(i_EV_COMBO), "An edit with a list to choose from", NULL},
    {"TDropDownList", "ComboBox", "popup", "Pop-up list", "StdCtrls", "input", NC_KIND_POPUP, "PopUp", NULL, "select", C(i_POPUP), C(i_EV_CLICK), "A list that drops down, one element chosen (Delphi's TComboBox with csDropDownList)", NULL},
    {"TListBox", "ListBox", "listbox", "List box", "StdCtrls", "input", NC_KIND_LISTBOX, "ListBox", NULL, "down select", C(i_LISTBOX), C(i_EV_LIST), "A list of elements", NULL},
    {"TCheckListBox", "ListBox", "checklistbox", "Check list box", "CheckLst", "additional", NC_KIND_LISTBOX, "ListBox", "checkbox", "down select", C(i_CHECKLISTBOX), C(i_EV_LIST), "A list of elements, each with a check box", NULL},
    {"TDriveComboBox", "DriveListBox", "drivelist", "Drive list", "FileCtrl", "input", NC_KIND_DRIVELIST, "PopUp", NULL, "select", C(i_DRIVE), C(i_EV_CHANGE), "The drives, to choose one", NULL},
    {"TDirectoryListBox", "DirListBox", "dirlist", "Folder list", "FileCtrl", "input", NC_KIND_DIRLIST, "ListBox", NULL, "down select", C(i_DIR), C(i_EV_DIR), "The folders down to one, and its folders", NULL},
    {"TFileListBox", "FileListBox", "filelist", "File list", "FileCtrl", "input", NC_KIND_FILELIST, "ListBox", NULL, "down select", C(i_FILE), C(i_EV_FILE), "A folder's files", NULL},
    {"TTrackBar", "Slider", "slider", "Slider", "ComCtrls", "input", NC_KIND_SLIDER, "Slider", NULL, "moved", C(i_SLIDER), C(i_EV_CHANGE), "A value the user drags", NULL},
    {"TScrollBar", "HScrollBar", "scrollbar", "Scroll bar", "StdCtrls", "input", NC_KIND_SLIDER, "Slider", NULL, "moved", C(i_SCROLLBAR), C(i_EV_CHANGE), "A scroll bar, across or upright (Vertical)", NULL},
    {"TUpDown", "UpDown", "updown", "Up-down", "ComCtrls", "input", NC_KIND_UPDOWN, "UpDown", NULL, "click", C(i_UPDOWN), C(i_EV_CHANGE), "Two arrows, up and down", NULL},
    {"TRichEdit", "RichTextBox", "richedit", "Rich edit", "ComCtrls", "additional", NC_KIND_TEXTVIEW, "TextView", NULL, "filter focus", C(i_RICHEDIT), C(i_EV_EDIT), "Text of many lines in fonts, sizes and colours", NULL},
    {"TMemo", "TextView", "textview", "Text view", "StdCtrls", "input", NC_KIND_TEXTVIEW, "TextView", NULL, "filter focus", C(i_TEXTVIEW), C(i_EV_EDIT), "Text of many lines", NULL},
    {"TProgressBar", "ProgressBar", "progress", "Progress bar", "ComCtrls", "display", NC_KIND_PROGRESS, "Progress", NULL, NULL, C(i_PROGRESS), NOEV, "How far something has got", NULL},
    {"TImage", "Image", "imageview", "Image", "ExtCtrls", "display", NC_KIND_IMAGEVIEW, "ImageView", NULL, "click overdraw", C(i_IMAGE), C(i_EV_CLICK), "A picture", NULL},
    {"TPictureBox", "PictureBox", "picture", "Picture box", "ExtCtrls", "display", NC_KIND_PICTURE, "View", NULL, i_VIEWEV, C(i_PICTURE), C(i_EV_PICTURE), "A picture, a colour, and what the program draws", NULL},
    {"TShape", "Shape", "shape", "Shape", "ExtCtrls", "display", NC_KIND_SHAPE, "View", NULL, NULL, C(i_SHAPE), C(i_EV_MOUSE), "A rectangle, a square, an oval or a circle", NULL},
    {"TListView", "TableView", "tableview", "Table view", "ComCtrls", "display", NC_KIND_TABLEVIEW, "TableView", NULL, "data select rowclick headerclick", C(i_TABLE), NOEV, "Rows and columns", NULL},
    {"TWebBrowser", "WebBrowser", "webview", "Web view", "WebView", "display", NC_KIND_WEBVIEW, "WebView", NULL, "focus", C(i_WEB), NOEV, "A web page", NULL},
    {"TPaintBox", "View", "view", "View", "ExtCtrls", "display", NC_KIND_VIEW, "View", NULL, i_VIEWEV, C(i_VIEW), C(i_EV_PAINTBOX), "A surface the program draws (its OnDraw)", NULL},
    {"THLine", "Line", "hline", "Horizontal line", "ExtCtrls", "display", NC_KIND_HLINE, "Line", NULL, NULL, C(i_LINE), NOEV, "A horizontal line", NULL},
    {"TVLine", "Line", "vline", "Vertical line", "ExtCtrls", "display", NC_KIND_VLINE, "Line", NULL, NULL, C(i_LINE), NOEV, "A vertical line", NULL},
    {"TLine", "Line", "line", "Line", "ExtCtrls", "display", NC_KIND_HLINE, "Line", NULL, NULL, C(i_LINE2), NOEV, "A line from X1, Y1 to X2, Y2", NULL},
    {"TDataControl", "Data", "data", "Data control", "ExtCtrls", "input", NC_KIND_VIEW, "View", NULL, NULL, C(i_DATABAR), C(i_EV_CLICK), "Four buttons that go through records: first, previous, next, last", NULL},
    {"TUserControl", "UserControl", "usercontrol", "User control", NULL, NULL, NC_KIND_VIEW, "View", NULL, NULL, C(i_USERCTL), NOEV, "A control of the program's own (gxBasic's .ctl)", NULL},
    {"TLayout", "Layout", "layout", "Layout", "Forms", NULL, NC_KIND_LAYOUT, "Layout", NULL, NULL, NULL, 0, NOEV, "A grid of cells", NULL},
    {"TMenuItem", "Menu", "item", "Menu item", "Menus", NULL, NC_KIND_MENUITEM, "MenuItem", NULL, "click", C(i_MENUITEM), C(i_EV_CLICK), "A menu of the menu bar, or an item of one", NULL},
    {"TTimer", "Timer", "timer", "Timer", "ExtCtrls", NULL, NC_KIND_TIMER, NULL, NULL, NULL, C(i_TIMER), C(i_EV_TIMER), "Calls its OnTimer every Interval milliseconds", NULL},
    {"TOpenDialog", "OpenDialog", "opendialog", "Open dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_FILEDLG_M), NOEV, "The system's dialog to choose a file to open", NULL},
    {"TSaveDialog", "SaveDialog", "savedialog", "Save dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_FILEDLG_M), NOEV, "The system's dialog to choose where to save a file", NULL},
    {"TSelectDirectoryDialog", "FolderDialog", "folderdialog", "Folder dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_FOLDERDLG), NOEV, "The system's dialog to choose a folder", NULL},
    {"TColorDialog", "ColorDialog", "colordialog", "Colour dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_COLORDLG), NOEV, "The system's dialog to choose a colour", NULL},
    {"TFontDialog", "FontDialog", "fontdialog", "Font dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_FONTDLG), NOEV, "The system's dialog to choose a font", NULL},
    {"TFindDialog", "FindDialog", "finddialog", "Find dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_FINDDLG_M), C(i_EV_FIND), "Asks what to find; OnFind as the user asks for the next one", NULL},
    {"TReplaceDialog", "ReplaceDialog", "replacedialog", "Replace dialog", "Dialogs", "dialogs", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_REPLACEDLG), C(i_EV_REPLACE), "Asks what to find and what to put instead; OnFind, OnReplace", NULL},
    {"TImageList", "ImageList", "imagelist", "Image list", "Controls", "system", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_IMAGELIST), NOEV, "Pictures by index", NULL},
    {"TActionList", "ActionList", "actionlist", "Action list", "ActnList", "system", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_ACTIONLIST), C(i_EV_EXECUTE), "Named actions, each enabled or not; OnExecute runs them", NULL},
    {"TPopupMenu", "PopupMenu", "popupmenu", "Popup menu", "Menus", "system", NC_KIND_NONVISUAL, NULL, NULL, NULL, C(i_POPUPMENU), NOEV, "A menu of its own items, shown where the program says (Popup); each item's Click as for the menu bar's", NULL},
    {"TPanel", "Panel", "panel", "Panel", "ExtCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_PANEL), NOEV, "A framed area with its own layout", NULL},
    {"TGroupBox", "Frame", "groupbox", "Group box", "StdCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_GROUPBOX), NOEV, "A titled frame around its own layout (VB6's Frame)", NULL},
    {"TScrollBox", "ScrollBox", "scrollbox", "Scroll box", "Forms", "containers", NC_KIND_LAYOUT, "Panel", NULL, NULL, C(i_SCROLLBOX), NOEV, "Its own layout, larger than its place, scrolled", NULL},
    {"TToolBar", "Toolbar", "toolbar", "Tool bar", "ComCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_TOOLBAR), NOEV, "A row of tool buttons (speed buttons) in its own layout", NULL},
    {"TRadioGroup", "RadioGroup", "radiogroup", "Radio group", "ExtCtrls", "containers", NC_KIND_POPUP, "Layout", NULL, NULL, C(i_RADIOGROUP), C(i_EV_CLICK), "Radio buttons from its items, in a titled frame", NULL},
    {"TTabControl", "TabControl", "tabcontrol", "Tab control", "ComCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_TABCONTROL), C(i_EV_CHANGE), "Tabs over one layout; OnChange as the user picks one", NULL},
    {"TPageControl", "TabStrip", "pagecontrol", "Page control", "ComCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_PAGECONTROL), NOEV, "Pages under tabs: each column of its layout is a page", NULL},
    {"TSplitter", "Splitter", "splitter", "Splitter", "ExtCtrls", "containers", NC_KIND_LAYOUT, "Layout", NULL, NULL, C(i_SPLITTER), NOEV, "Its layout's two cells (two columns or two rows) with a bar between them the user drags; Position: the first one's size", NULL},
    {"TBevel", "Bevel", "bevel", "Bevel", "ExtCtrls", "drawn", NC_KIND_VIEW, "View", NULL, NULL, C(i_BEVEL), NOEV, "A sunken or raised line or box", NULL},
    {"THeaderControl", "HeaderControl", "headercontrol", "Header", "ComCtrls", "drawn", NC_KIND_VIEW, "View", NULL, NULL, C(i_HEADER), C(i_EV_CLICK), "Column titles in sections; OnClick tells which (ClickedSection)", NULL},
    {"TStringGrid", "StringGrid", "stringgrid", "String grid", "Grids", "drawn", NC_KIND_VIEW, "View", "scroll", NULL, C(i_STRINGGRID), C(i_EV_CLICK), "Rows and columns of text; a click or an arrow key chooses a cell", NULL},
    {"TDrawGrid", "DrawGrid", "drawgrid", "Draw grid", "Grids", "drawn", NC_KIND_VIEW, "View", "scroll", NULL, C(i_DRAWGRID), C(i_EV_DRAWCELL), "Rows and columns the program draws, a cell at a time (OnDrawCell)", NULL},
    {"TTreeView", "TreeView", "treeview", "Tree view", "ComCtrls", "drawn", NC_KIND_VIEW, "View", "scroll", NULL, C(i_TREEVIEW), C(i_EV_CLICK), "Nodes under nodes, opened and closed; a click or an arrow key chooses one", NULL},
    {"TValueListEditor", "ValueList", "valuelisteditor", "Value list", "ValEdit", "drawn", NC_KIND_VIEW, "View", "scroll", NULL, C(i_VALUELIST), C(i_EV_CLICK), "Keys and their values, a row each", NULL},
    {"TMonthCalendar", "MonthView", "monthcalendar", "Month calendar", "ComCtrls", "drawn", NC_KIND_VIEW, "View", NULL, NULL, C(i_MONTHCAL), C(i_EV_CLICK), "A month's days; a click or an arrow key chooses one", NULL},
    {"TColorBox", "ColorBox", "colorbox", "Colour box", "ExtCtrls", "drawn", NC_KIND_VIEW, "View", NULL, NULL, C(i_COLORBOX), C(i_EV_CHANGE), "A colour chosen from a list that drops down, each with its swatch", NULL},
    {"TDateTimePicker", "DTPicker", "datetimepicker", "Date and time picker", "ComCtrls", "drawn", NC_KIND_VIEW, "View", NULL, NULL, C(i_DATETIME), C(i_EV_CHANGE), "A date (or a time) whose parts the arrow keys change; a calendar drops down", NULL},
    {"TBitBtn", "BitButton", "bitbtn", "Button with picture", "Buttons", "additional", NC_KIND_BUTTON, "Button", NULL, "click", C(i_BITBTN), C(i_EV_CLICK), "A push button with a picture beside its caption", NULL},
    {"TSpeedButton", "SpeedButton", "speedbutton", "Speed button", "Buttons", "additional", NC_KIND_BUTTON, "Button", NULL, "click", C(i_SPEEDBTN), C(i_EV_CLICK), "A flat button with a picture, as tool bars have", NULL},
    {"TLabeledEdit", "LabeledEdit", "labelededit", "Labeled edit", "ExtCtrls", "additional", NC_KIND_EDIT, "Edit", NULL, "change filter focus", C(i_LABELEDIT), C(i_EV_EDIT), "An edit with its caption beside it", "label"},
    {"TStaticText", "StaticText", "statictext", "Static text", "StdCtrls", "additional", NC_KIND_LABEL, "Label", NULL, "click", C(i_STATICTEXT), C(i_EV_CLICK), "A label in a frame", "frame"},
    {"TStatusBar", "StatusBar", "statusbar", "Status bar", "ComCtrls", "containers", NC_KIND_LABEL, "Label", NULL, NULL, C(i_STATUSBAR), NOEV, "A bar with a line of text, for a form's bottom", "bar"}};

/*---------------------------------------------------------------------------*/

static int i_ieq(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return 0;
    while (*a != '\0' && *b != '\0')
    {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a;
        char y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
        ++a;
        ++b;
    }
    return *a == *b;
}

/*---------------------------------------------------------------------------*/

/* Is word one of the words of list, ' ' or '|' between them? */
static int i_in_words(const char *list, const char *word, const char sep)
{
    size_t n = word != NULL ? strlen(word) : 0;
    int index = 0;
    if (list == NULL || n == 0)
        return -1;
    while (*list != '\0')
    {
        const char *end = strchr(list, sep);
        size_t len = end != NULL ? (size_t)(end - list) : strlen(list);
        if (len == n && strncmp(list, word, n) == 0)
            return index;
        if (end == NULL)
            break;
        list = end + 1;
        ++index;
    }
    return -1;
}

/*---------------------------------------------------------------------------*/

uint32_t ncomp_count(void)
{
    return i_N(i_COMPS);
}

/*---------------------------------------------------------------------------*/

const NComp *ncomp_at(const uint32_t i)
{
    return i < i_N(i_COMPS) ? &i_COMPS[i] : NULL;
}

/*---------------------------------------------------------------------------*/

uint32_t ncomp_index(const NComp *comp)
{
    return (uint32_t)(comp - i_COMPS);
}

/*---------------------------------------------------------------------------*/

const NComp *ncomp_find(const char *name)
{
    uint32_t i;
    if (name == NULL)
        return NULL;
    for (i = 0; i < i_N(i_COMPS); ++i)
    {
        if (strcmp(i_COMPS[i].nform, name) == 0)
            return &i_COMPS[i];
    }
    for (i = 0; i < i_N(i_COMPS); ++i)
    {
        if (i_ieq(i_COMPS[i].name, name))
            return &i_COMPS[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

const NComp *ncomp_vb6(const char *name)
{
    static const struct { const char *name, *cls; } t[] = {
        {"Label", "TLabel"}, {"CommandButton", "TButton"}, {"TextBox", "TEdit"}, {"CheckBox", "TCheckBox"},
        {"OptionButton", "TRadioButton"}, {"ComboBox", "TComboBox"}, {"ListBox", "TListBox"}, {"DirListBox", "TDirectoryListBox"},
        {"FileListBox", "TFileListBox"}, {"DriveListBox", "TDriveComboBox"}, {"HScrollBar", "TScrollBar"}, {"VScrollBar", "TScrollBar"},
        {"Frame", "TGroupBox"}, {"PictureBox", "TPictureBox"}, {"Image", "TImage"}, {"Shape", "TShape"}, {"Line", "TLine"},
        {"Timer", "TTimer"}, {"ListViewCtrl", "TListView"}, {"ListView", "TListView"}, {"TreeCtrl", "TTreeView"},
        {"TreeView", "TTreeView"}, {"ProgCtrl", "TProgressBar"}, {"ProgressBar", "TProgressBar"}, {"Slider", "TTrackBar"},
        {"TabStrip", "TPageControl"}, {"SBarCtrl", "TStatusBar"}, {"StatusBar", "TStatusBar"}, {"RichtextCtrl", "TRichEdit"},
        {"RichTextBox", "TRichEdit"}, {"MaskEdBox", "TMaskEdit"}, {"MonthView", "TMonthCalendar"}, {"DTPicker", "TDateTimePicker"},
        {"UpDown", "TUpDown"}, {"Data", "TDataControl"}};
    static const char *libs[] = {"VB", "MSComctlLib", "ComctlLib", "MSComCtl2", "ComCtl2", "RICHTEXT", "RichTextLib", "MSMask"};
    const NComp *comp;
    const char *dot;
    char b[64];
    uint32_t i;
    size_t n;
    if (name == NULL)
        return NULL;
    dot = strchr(name, '.');
    if (dot != NULL)
    {
        for (i = 0; i < i_N(libs); ++i)
        {
            n = strlen(libs[i]);
            if (n == (size_t)(dot - name))
            {
                memcpy(b, name, n);
                b[n] = '\0';
                if (i_ieq(b, libs[i]))
                    break;
            }
        }
        if (i == i_N(libs))
            return NULL;
        ++dot;
    }
    /* without its version (.2) */
    n = strcspn(dot != NULL ? dot : name, ".");
    if (n >= sizeof(b))
        return NULL;
    memcpy(b, dot != NULL ? dot : name, n);
    b[n] = '\0';
    for (i = 0; i < i_N(t); ++i)
    {
        if (i_ieq(t[i].name, b))
            return ncomp_find(t[i].cls);
    }
    if (dot != NULL)
        return NULL;
    comp = ncomp_find(b);
    for (i = 0; comp == NULL && i < i_N(i_COMPS); ++i)
    {
        if (i_ieq(i_COMPS[i].basic, b))
            comp = &i_COMPS[i];
    }
    return comp != NULL && (comp->kind == NC_KIND_MENUITEM || comp == ncomp_of_kind(NC_KIND_LAYOUT)) ? NULL : comp;
}

/*---------------------------------------------------------------------------*/

const NComp *ncomp_of_kind(const uint32_t kind)
{
    uint32_t i;
    for (i = 0; i < i_N(i_COMPS); ++i)
    {
        if (i_COMPS[i].kind == kind)
            return &i_COMPS[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

const NCMember *ncomp_common(const NComp *comp, uint32_t *count)
{
    if (comp->kind == NC_KIND_LAYOUT)
    {
        /* A plain layout is not a control; a container is: Name, Enabled, Visible */
        *count = comp == ncomp_of_kind(NC_KIND_LAYOUT) ? 0 : 3;
        return *count > 0 ? i_COMMON : NULL;
    }
    if (comp->kind == NC_KIND_MENUITEM)
    {
        *count = i_N(i_MENU_COMMON);
        return i_MENU_COMMON;
    }
    if (comp->kind == NC_KIND_TIMER)
    {
        *count = i_N(i_TIMER_COMMON);
        return i_TIMER_COMMON;
    }
    if (comp->kind == NC_KIND_NONVISUAL)
    {
        /* Name only */
        *count = 1;
        return i_COMMON;
    }
    /* A shape takes no focus, nor a line, nor a data bar */
    *count = comp->kind == NC_KIND_SHAPE || comp->members == i_LINE2 || comp->members == i_DATABAR ? 3 : i_N(i_COMMON);
    return i_COMMON;
}

/*---------------------------------------------------------------------------*/

const char *ncmember_name(const NCMember *m, const nclang_t lang)
{
    return lang == NCL_BASIC ? m->basic : m->name;
}

/*---------------------------------------------------------------------------*/

const NCMember *ncomp_member(const NComp *comp, const char *name, const nclang_t lang)
{
    uint32_t i, n = 0;
    const NCMember *common = ncomp_common(comp, &n);
    /* A design property programs do not reach is no member */
    for (i = 0; i < comp->nmembers; ++i)
    {
        const NCMember *m = &comp->members[i];
        if ((m->flags & (NCM_GET | NCM_SET | NCM_METHOD)) != 0 && i_ieq(ncmember_name(m, lang), name))
            return m;
    }
    for (i = 0; i < n; ++i)
    {
        if (i_ieq(ncmember_name(&common[i], lang), name))
            return &common[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

const NCMember *ncomp_design(const NComp *comp, const char *word)
{
    uint32_t i;
    for (i = 0; i < comp->nmembers; ++i)
    {
        const NCMember *m = &comp->members[i];
        if ((m->flags & NCM_DESIGN) != 0 && strcmp(m->nform, word) == 0)
            return m;
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

int ncomp_preset(const NComp *comp, const char *word)
{
    return i_in_words(comp->preset, word, ' ') >= 0;
}

/*---------------------------------------------------------------------------*/

int ncomp_cevent(const NComp *comp, const char *word)
{
    return i_in_words(comp->cevents, word, ' ') >= 0;
}

/*---------------------------------------------------------------------------*/

uint32_t ncomp_events(const NComp *comp)
{
    uint32_t i, bits = 0;
    for (i = 0; i < comp->nevents; ++i)
        bits |= 1u << comp->events[i].id;
    return bits;
}

/*---------------------------------------------------------------------------*/

const NCEvent *ncomp_event(const NComp *comp, const uint32_t id)
{
    uint32_t i;
    for (i = 0; i < comp->nevents; ++i)
    {
        if (comp->events[i].id == id)
            return &comp->events[i];
    }
    return NULL;
}

/*---------------------------------------------------------------------------*/

uint32_t ncomp_npages(void)
{
    return i_N(i_PAGES);
}

/*---------------------------------------------------------------------------*/

const char *ncomp_page(const uint32_t i)
{
    return i < i_N(i_PAGES) ? i_PAGES[i] : NULL;
}

/*---------------------------------------------------------------------------*/

int ncomp_enum_index(const char *values, const char *word)
{
    return i_in_words(values, word, '|');
}

/*---------------------------------------------------------------------------*/

static nctype_t i_ptype(const char *t, size_t n)
{
    char w[16];
    size_t i;
    if (n >= sizeof(w))
        return NCT_STR;
    for (i = 0; i < n; ++i)
        w[i] = t[i] >= 'A' && t[i] <= 'Z' ? (char)(t[i] + 32) : t[i];
    w[n] = '\0';
    if (strcmp(w, "integer") == 0 || strcmp(w, "longint") == 0 || strcmp(w, "cardinal") == 0)
        return NCT_INT;
    if (strcmp(w, "single") == 0 || strcmp(w, "double") == 0 || strcmp(w, "real") == 0)
        return NCT_REAL;
    if (strcmp(w, "boolean") == 0)
        return NCT_BOOL;
    if (strcmp(w, "tcolor") == 0)
        return NCT_COLOR;
    return NCT_STR;
}

/*---------------------------------------------------------------------------*/

/* "X, Y: Single; Color: Integer = -1": X, Y and Color, two of them required */
uint32_t ncomp_params(const NCMember *m, nctype_t *types, const uint32_t max, uint32_t *required)
{
    const char *p = m != NULL ? m->params : NULL;
    uint32_t n = 0, req = 0;
    while (p != NULL && *p != '\0')
    {
        const char *end = strchr(p, ';'), *colon = NULL, *q = NULL;
        size_t len = end != NULL ? (size_t)(end - p) : strlen(p);
        uint32_t names = 1, i;
        nctype_t type = NCT_STR;
        int def = 0;
        for (q = p; q < p + len; ++q)
        {
            if (*q == ':' && colon == NULL)
                colon = q;
            else if (*q == ',' && colon == NULL)
                names += 1;
            else if (*q == '=')
                def = 1;
        }
        if (colon != NULL)
        {
            const char *t = colon + 1;
            size_t tn = 0;
            while (*t == ' ')
                ++t;
            while (t + tn < p + len && t[tn] != ' ' && t[tn] != '=')
                ++tn;
            type = i_ptype(t, tn);
        }
        for (i = 0; i < names; ++i)
        {
            if (n < max && types != NULL)
                types[n] = type;
            n += 1;
            if (def == 0)
                req = n;
        }
        if (end == NULL)
            break;
        p = end + 1;
    }
    if (required != NULL)
        *required = req;
    return n;
}

/*---------------------------------------------------------------------------*/

uint32_t ncomp_wrap_col(const NComp *comp)
{
    if (comp == NULL || comp->wrap == NULL)
        return UINT32_MAX;
    return strcmp(comp->wrap, "label") == 0 ? 1 : 0;
}

/*---------------------------------------------------------------------------*/

int ncomp_drawn(const NComp *comp)
{
    return comp != NULL && comp->kind == NC_KIND_VIEW && comp != ncomp_of_kind(NC_KIND_VIEW);
}
