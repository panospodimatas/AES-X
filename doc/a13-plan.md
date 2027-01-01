# A13: gxBasic toward VB6

Not started. Whether and when it starts is the user's call (2026-12-23). The list comes from the General session's
comparison of gxBasic with Visual Basic 6. On 2026-12-23 it was checked against the code and corrected (file:line
below). COM, OCX, `CreateObject`/`GetObject` and OLE stay out, as `lang\doc\gxbasic.md` says ("never").

## Why so many members fail: the design-time tables

gxBasic finds a control's members by name with `ncomp_member(comp, name, NCL_BASIC)` (`gx\basic\gxgui.c:626`). It
accepts only the entries of AESXCL's component tables (`aesxcl\ncomp\ncdesc.c`) that are flagged `NCM_GET`, `NCM_SET`
or `NCM_METHOD` (`ncdesc.c:810-826`). Drawn controls go to `gxdraw_invoke` first (`gx\basic\gxdraw.c:1185`). Any
other name returns 0, and `gx_ocall` raises error 438 (`lang\src\gxrt\gxobj.c:250`).

So a property the designer sets is not there at run time when its entry has no flag. Examples are Width, Height and
ToolTipText (`i_EDIT`, `ncdesc.c:98-111`), Password, Alignment and MultiSelect. AESXCL's own `ax_member_get`/`set`
(`aesxcl\ax_desc.c:3069`) already knows most of them by their Delphi names: Left, Top, Width, Height, Tag, TabOrder,
TabStop, SelStart, SelLength, SelText, MaxLength, PasswordChar, Sorted, TopIndex, Selected, Hint and Font.\*. Most
of part 1 is therefore flags and a few `NCM_METHOD` entries in `ncdesc.c`, plus a run-time path to those setters,
not new library code. The C API has them too (`aesxcl\aesxcl.h`):

- `ax_set_bounds` (187) and `ax_set_left/top/width/height`, with getters.
- `ax_set_font(c, name, size, style)` (555), `ax_set_color` (552), `ax_set_hint` (587).
- `ax_set_sel_start/_length/_text` (254-260), `ax_set_max_length` (250), `ax_set_password_char` (252).
- `ax_set_sorted` (337), `ax_items_insert` (325), `ax_set_item` (330), `ax_set_selected`/`ax_sel_count` (333-335),
  `ax_set_top_index` (338).
- `ax_set_tab_order` (214), `ax_set_tab_stop` (216), `ax_set_tag` (218), `ax_active_control` (222).
- `ax_set_key_preview` (315), `ax_on_key_down` (142; there is no `ax_on_key_up`), `ax_on_close_query` (147).
- `ax_on_mouse_down/move/up/over/wheel` (647-662), `ax_popup` (809).

## The gaps (checked 2026-12-23)

### 1. Controls and forms

- **a) Handlers dropped without a word.**
  - `i_formdef` (`lang\src\gxbasic\emit.c:5744`) wires only the 14 names of `events[]`: Click, Change, Timer,
    GotFocus, LostFocus, KeyPress, DblClick, Paint, PathChange, PatternChange, Find, Replace, Execute, DrawCell.
  - On forms it wires Form_Load, Form_Initialize, Form_Resize, Form_Unload and Form_LanguageChange. Form_Load and
    Form_Initialize count only when they have no parameters; otherwise they are skipped without a message
    (`emit.c:6026-6044`).
  - A `Sub` for any other event is not wired, and nothing is said. Examples: `Text1_KeyDown`, `List1_Scroll`,
    Form_Click, Form_KeyDown, Form_Activate, Form_QueryUnload, Form_Paint, Form_Terminate.
  - The compiler has no warnings at all. There are only two errors: an event the control lacks (`emit.c:5788`), and
    wrong parameters (`:5806`).
  - MouseDown, MouseMove and MouseUp are in the tables for PictureBox, View and Shape (`ncdesc.c:584-597`), but
    gxBasic has no handlers for them (`lang\src\gxrt\gxrt.h:427`).
  - First step: a warning for every `<control>_<event>` and `Form_<event>` Sub that is not wired.
- **b) Common members.**
  - Error 438: Left, Top, Width, Height, Tag, TabIndex, TabStop, Font, FontName, ToolTipText, MousePointer,
    Container, Parent and hWnd.
  - BackColor works only on PictureBox, Panel, Toolbar and Shape. ForeColor works on PictureBox, and can be set on
    DrawGrid. FontSize and FontBold work on PictureBox only.
  - Refresh exists on PictureBox and on the drive, folder and file lists. Move and ZOrder exist on no control.
- **c) TextBox.**
  - Missing: SelStart, SelLength, SelText, MaxLength, PasswordChar, Alignment. (Password and Alignment exist only
    at design time.)
  - Locked can be set but not read.
  - RichTextBox has SelText (set only), `Select(start, length)` and SelFontName and related members
    (`ncdesc.c:192-207`).
- **d) ListBox and ComboBox.**
  - They have AddItem with one argument, Clear, RemoveItem, ListCount, List(i) read-only, Text read-only and
    ListIndex (`ncdesc.c:124-131`).
  - Missing: assignment to List(i), ItemData, Selected, SelCount, NewIndex, TopIndex, Sorted, and AddItem with an
    index. FileListBox does have Selected(i) (`gxdraw.c:1098`).
- **e) Form.**
  - `gx_form_invoke` knows Show, Hide, Controls, Caption and Visible (`gxgui.c:494-551`).
  - Missing: Left, Top, Width, Height, Move, WindowState, KeyPreview, ActiveControl, Icon, Enabled, PopupMenu,
    Refresh, SetFocus, ZOrder, Cls, PrintForm.
  - A PopupMenu component has Popup(X, Y) and PopupAtCursor (`ncdesc.c:572`). Form.PopupMenu could use them.
- **f) Controls at run time.**
  - `Load` takes only a form: "Load takes a form" (`builtin.c:1352-1356`). So `Load opt(1)` for a control array is
    refused.
  - `Me.Controls` makes a new Collection, without keys (`gxgui.c:508-524`). `Controls(1)` and `Controls("Text1")`
    give 438, because Controls takes no arguments. `Me.Controls.Item(1)`, `.Count` and `For Each` do work.
  - `Controls.Add` only adds to that temporary collection, so no control appears.
- **g) ListView and tabs.**
  - VB's ListView is gxBasic's "TableView": its ColumnHeaders and MultiSelect exist only at design time. Programs
    cannot add rows, and it has no events (`ncdesc.c:223,630`).
  - The page control, "TabStrip", has Tab and Tabs and no events (`:497,654`). TabControl does have a Change event
    (`:653`).
- **h) PictureBox.**
  - Missing: Point, PaintPicture, TextWidth, TextHeight, Scale, Image, DrawStyle, DrawMode, AutoSize, FontName,
    FontItalic, hDC.
  - It has Picture, ForeColor, BackColor, Cls, PSet, Line, Circle, Print, Refresh, FillColor, FillStyle, DrawWidth,
    CurrentX/Y, ScaleWidth/Height, AutoRedraw, FontSize, FontBold and ScaleMode (`ncdesc.c:259-279`,
    `gxdraw.c:801-866`).

### 2. Language and library

- **Statements.**
  - `On x GoTo/GoSub` stops with "comes in a later phase" (`parse.c:1822`).
  - `On Error GoTo -1` is refused: only a label or 0 is allowed (`parse.c:1487-1497`).
  - LSet, RSet, Lock, Unlock and `Width #` are not handled.
  - `Date =` and `Time =` are refused: Date and Time are read-only builtins (`builtin.c:209`).
- **Functions.**
  - On gxBasic's "later" list (`i_LATER`, `builtin.c:282-284`): CDec, Filter, MidB, CallByName, Partition,
    SendKeys, AppActivate, GetAttr, SetAttr, Erl. LeftB, RightB, AscB and ChrB are there too.
  - Not there at all: CVErr, IsError, ChDrive, InStrB, SavePicture, LoadResPicture, LoadResData.
  - Format takes at most 2 arguments (`builtin.c:229`).
  - `i_LATER` also lists CreateObject and GetObject, which the doc calls "never". The message and the doc should
    agree.
- **Settings.** GetSetting, SaveSetting, DeleteSetting and GetAllSettings are missing.
- **Financial.** All are missing: Pmt, FV, PV, NPV, NPer, Rate, IPmt, PPmt, IRR, MIRR, SLN, SYD, DDB.
- **Objects.**
  - Screen has Width, Height, TwipsPerPixelX/Y and MousePointer (`builtin.c:1518-1532`). Missing: ActiveForm,
    ActiveControl, Fonts, FontCount.
  - App.HelpFile is a read-only stub that returns "" (`:1414,1468`). App.LogEvent is missing.
  - Err has Number, Description, Source, LastDllError, Raise and Clear (`:1538-1578`). Missing: HelpFile,
    HelpContext.
  - MsgBox and InputBox take at most 3 arguments (`builtin.c:259-260`). VB6 adds helpfile and context, and
    InputBox's xpos and ypos. These are compile errors, not 438.

### 3. Classes

`New` makes only Collection and CommonDialog (`emit.c:1022-1031`). The run time's other classes are Picture,
Control and the control-array object.

Missing:

- Printer, with ShowPrinter.
- Database and Recordset (SQLite first).
- Dictionary, FileSystemObject, TextStream.
- HTTP, Socket.
- StdFont, RegExp, JSON, XML.

The General session suggested that printing, the database and the network belong to both languages: one C library,
used by gxBasic's classes and by gxPascal's units.

### 4. Later

UserControl, data-bound controls, a real scroll bar, diagonal lines (VB's Line control), ScaleMode beyond
PictureBox's, MDI.

### 5. The documentation

Parts of `lang\doc\gxbasic.md` describe the NappBuilder days:

- Line 285, "**Forms are layouts:** no Left/Top/Width/Height", contradicts line 72 (controls placed by Left, Top,
  Width and Height, in pixels).
- Line 290: "ShowPrinter is not there; programs print with NAppGUI."
- Lines 295, 313 and 317 give Linux "with GTK 3" and the dialogs, Clipboard and Screen as GTK's. They are
  AESXCL's now (`ax_message_dlg`, `ax_clipboard_*`, `gxgui.c:760, 806-835`).
- Lines 368-369 say GemX's forms are NAppGUI's. Line 394 says timers tick in NAppGUI's loop.
- Lines 5-8 name the web and GemX as "NappBuilder's targets".
- Lines 103-105 do not say that other Form_ handlers are ignored.

## Steps (a proposal; each one ends in tests under `lang\tests\basic`)

| Step | What |
|------|------|
| V1 | **Handlers.** Warn about every unwired `<control>_<event>` and `Form_<event>` Sub. Wire KeyDown, KeyUp, MouseDown, MouseMove, MouseUp and Scroll on controls. On forms, wire Click, DblClick, KeyDown, KeyUp, KeyPress, the mouse events, Activate, Deactivate, QueryUnload, Paint and Terminate. Wire ListView's Click and ItemClick and TabStrip's Click. |
| V2 | **Common members at run time.** Flag the designer's entries, and add a run-time path to `ax_member_get`/`set` for Left, Top, Width, Height, Move, Tag, TabIndex, TabStop, ToolTipText, Font and Font\*, BackColor, ForeColor, MousePointer, Parent, Container, hWnd, ZOrder and Refresh on every control. |
| V3 | **Each control's members.** TextBox (1c), the lists (1d), the Form (1e), ListView rows (ListItems.Add, SubItems), TabStrip, PictureBox (1h). |
| V4 | **Controls at run time.** `Load ctl(i)` and `Unload ctl(i)` for control arrays; `Controls(i)` and `Controls("name")`; `Controls.Add`. |
| V5 | **The language.** The statements, functions, settings (an INI file per program off Windows, the registry on Windows, as VB's), the financial functions, and Screen, App and Err (part 2). Fix `gxbasic.md` (part 5). |
| V6 | **Classes.** First the ones that are run time only: Dictionary, FileSystemObject with TextStream, StdFont, RegExp. Then Printer, Database and Recordset on SQLite, HTTP and Socket, JSON and XML, shared with gxPascal where it fits. |
| V7 | **Later** (part 4), each its own decision. |

**Status.** V1 done 2026-12-23: the handlers above wired (AESXCL's OnKeyUp, OnActivate, OnDeactivate and the
mouse's order, gxBasic's run time and compiler), a warning for each handler gxBasic never calls, and an error for a
handler whose parameters don't fit. Tests: `gui\handlerstest` (no window), `gui\handlersinput` (AES-X's test
script as the user, Windows), `errors\handlerwarn`, `errors\handlersig`, `errors\formload`. Found on the way and
fixed in AESXCL: a picture box's and a shape's mouse events came twice, a KeyPress handler's changed character was
not what the edit typed, Activate came after Paint and a closing form had Deactivate (VB6: only as another of the
program's forms comes to the top); in gx, a form unloaded by Sub Main kept a reference until Sub Main ended (its
Terminate late). Not as VB6 (unchanged, as before A13): gxBasic loads a form as its object is made, VB6 as its
controls or own properties are first used; Unload keeps the object, and `x.Visible` after it doesn't load it again.

V2 done 2026-12-28: every member in V2's row, on every control that is drawn (Tag and Parent on menu items and timers
too), by a common part of gxBasic's run time (`i_common` in `gx\basic\gxgui.c`) after the control's own members; the
designer's tables are as they were. `Font` is an object (`gx_font_class`, `gxobj.c`), and `New StdFont` came with it
(from V6). AESXCL got `ax_set_cursor` (the VCL's Cursor, by name too) and `ax_bring_to_front`, `ax_send_to_back` for
controls. The importer keeps Tag and TabIndex. Tests: `gui\memberstest`, `gui\membersinput` (Windows: the order and
the pointer, by the test script), `fontobject`, gxlsp's. Found on the way and fixed: `TypeOf c Is Timer` (any of
VB6's own kinds) crashed the compiler, and now works, as `TypeName` does; `opt(1).Move x, y`, a call without
parentheses after an index, did not compile; a label with `AutoSize = False` in its form's file was 0 wide.
1b above is closed.

V3 done 2026-12-28: 1c, 1d, 1e, 1g and 1h, but hDC and PrintForm (with V6's Printer). `gx\basic\gxitems.c` (new) has the
text box's selection, the lists' items and the objects of a list view's rows and columns and of a tab strip's tabs;
`gxdraw.c` a picture box's and a form's drawing in one, with their scale; `gxgui.c` the form's own members and its
`Controls` (`Controls(i)` and `Controls("name")`, from V4). The compiler gives a form's code its members without `Me`,
the graphics methods and `Print` without an object or after a With's dot, `Scale (..)-(..)`, VB6's names for the list
view's objects as types and the constants. AESXCL got a form's drawing under its controls, DrawStyle, DrawMode, Point,
PaintPicture and a picture of it all, `ax_set_window_state`, `ax_popup_form`, item data, `ax_sorted`, a list view's
styles and columns while the program runs, a selection kept until the form is open, and `WF_BOTTOM`. The importer keeps
more (the guide lists it). Tests: `gui\ownstest`, `gui\boardtest`, `gui\clicksinput` (Windows, by the test script),
gxlsp's. Found on the way and fixed: `Set Form1 = Nothing` did not compile; a picture box never had the right mouse
button; setting `Sorted` lost which item was which; a class's `Public x As New C` was not made when another module
used it first (error 91); on the Atari a procedure with On Error over 32 KB did not build. `gx\basic.ps1` now asks for
what a program leaves unreleased, as the other platforms' runs did. Not as VB6: the mouse events' X and Y are
pixels whatever the ScaleMode; `Tabs.Add` is not there (a page is a container of the designer's).

V4 done 2026-12-28. `Load ctl(i)` and `Unload ctl(i)`, menu items' too, `Controls.Add` and `Controls.Remove`, and (needed
for their events, not in the table above) `WithEvents x As CommandButton` and VB6's other kinds of control, in forms and
classes. AESXCL makes the copy (`ax_copy_component`: the .xfm writer and loader on one control) and places menu items
(`ax_set_menu_index`, the VCL's MenuIndex). An unloaded control is freed between two rounds of the program's loop, so one
may unload itself in its own Click. The compiler writes one handler per array and event, its Index an argument
(`GxEvtDef`). VB6's names of controls and their ProgIDs are the descriptors' (`ncomp_vb6`), for the compiler and the run
time. Fixed on the way: a class's `Public WithEvents` variable could not be set from outside it, and a handler that set
its variable to Nothing left `RaiseEvent` reading freed memory. Tests: `gui\loadstest`, `gui\loadsinput` (Windows, by the
test script), four in `errors`.

V5 done 2026-12-28: all of part 2, and part 5's corrections in the guide. CreateObject and GetObject are "never" in the
message too. New in the run time: `gxdec.c` (Decimal, 96 bits and a scale in the Variant's own room, checked against
Python's exact arithmetic), `gxfin.c` (the financial functions) and `gxlang.c` (settings, resources, the log, SendKeys,
byte strings and the rest). `App.StartLogging`, LogMode and LogPath came with LogEvent, `LoadResString`'s two companions
read files (`res\ID.EXT`), as gxBasic has no `.res`. AESXCL got `ax_process_waiting` (the program's loop once, for
DoEvents), `ax_send_key`, `ax_active_form`, `ax_input_query_at`, `ax_font_count` and `ax_font_family`. DoEvents works
with forms now (it did nothing), and the editor completes App's, Screen's and Clipboard's members. Fixed on the
way: `DatePart` and `Format` ignored the year's first week. Tests: `decimal`, `finance`, `language`, `settings`,
`files2`, `gui\screentest`, `gui\keysinput` (Windows, by the test script), nine in `errors`, gxlsp's.

V6's first half done 2026-12-29: Dictionary, FileSystemObject (with TextStream, File, Folder, Drive and their
collections) and RegExp (MatchCollection, Match, SubMatches), run time only: `gxdict.c`, `gxfso.c`, `gxregex.c`; StdFont
came with V2. The compiler knows their names, `Scripting.Dictionary`'s way too, their constants, `d!key`, and
`d(key) = x` through any object, Variant or property. CreateObject's message names them; the importer passes over their
References. They were compared with Windows' own classes (cscript): the tests' shared parts line for line, and some
5,000 random patterns, where three of VBScript's own faults are not copied. Fixed on the way: arrays of Variants never
released what they held, `Get` and `Put` of an array of Variants wrote pointers, and an error inside a call on what an
index gives kept its object. Tests: `dictionary`, `regexp`, `filesystem`, `arrays`, four in `errors`, gxlsp's.

Order of evaluation, 2026-12-29: C leaves the order of a call's arguments open, and Atari's GCC took them from the
right, so `F() & G()` called G first there (gxPascal's `P(F, G)` too). Both compilers now give such arguments names,
one after the other (`ncomp\corder.inl`, on the C they write), and an element gets its value after the value is known,
on every system. `Join` takes an array of Variants (`Join(d.Keys, ",")`). Tests: `order` in both.

V6's second part done 2026-12-29: `JSON` (`gxjson.c`), `DOMDocument` with its nodes and XPath 1.0 (`gxxml.c`,
`gxxpath.c`, `gxcharset.c`), `XMLHTTP`, `ServerXMLHTTP` and `WinHttpRequest` (`gxhttp.c`), `Winsock` or `Socket`
(`gxwinsock.c`). The sockets and TLS are gxPascal's, moved to gxrt (`gxsock.c`, `gxtls.c`, `gxnet.h`): both languages
use one. The XML was compared with MSXML 6 line for line, on the tests and on some 4,000 texts with faults put in, the
requests with ServerXMLHTTP. Some of MSXML's own ways are not copied: a colon at the end of a name is refused, XPath
writes a number's digits in full. A Winsock's events come by a timer of a form that is never shown, or by `DoEvents`.
The importer makes a form's Winsock `Private WithEvents Winsock1 As New Winsock`. Fixed on the way: a variable of any
type goes to a ByRef Variant parameter and gets back what the procedure leaves there, as in VB6 (it was an error);
`WithEvents x As New C` never called its handlers. Tests: `json`, `xml`, `xpath`, `xmlfile`, `http` (its server is
the program itself, a Winsock's), `winsock`, `byrefvar`, `vb6\chat`, gxlsp's.

V6's third part done 2026-12-29: DAO's `DBEngine`, `Workspace`, `Database`, `Recordset`, `Field`, `TableDef`, `Index`,
`QueryDef` and `Parameter` over SQLite, which is gxrt's now and gxPascal's units use from there (`gxsqlite.c`).
`gxdb.c` has the database, `gxdbrs.c` the Recordset (its rows are read when it is opened, kept packed), `gxdbsql.c` Jet's
SQL as SQLite's: a small parser of the expressions gives the operators Jet's meaning and precedence, the functions are
SQL functions. Compared with Windows' own DAO 3.6 line for line: some 400 lines of moves, edits, types, errors and
queries; what differs is in `gxbasic.md`. In the compiler `rs!name` is the field's value but the Field itself where an
object is meant (`Set f = rs!name`, `rs!name.Size`). Tests: `dbrecord`, `dbtables`, `dbquery`, `database`, gxlsp's.

V6's last part done 2026-12-29: `Printer`, `Printers`, `PrintForm` and `ShowPrinter`. Printing is AESXCL's
(`ax_print.h`, `ax_print.c`): a page is a control drawn on as a form is, in the printer's pixels, and a job takes the
pages. `ax_print_win.c` has Windows's printers and dialog, `ax_print_gemx.c` CUPS's (Linux, the BSDs), the browser's
(the web) and GemX's VDI; "PDF file" is the last printer of every system, its writer AESXCL's own (lines, fills and
pictures as they are, text as masks at 600 dpi: any font, any script, not searchable). `gx\basic\gxprint.c` is VB6's
object on it, `gxprinter.c` in gxrt what a program without forms sees of it. gxPascal's `Printers` unit
is on the same functions (2026-12-30, below). Tests: `gui\printtest`, `gui\printinput` (Windows), `demo\print.c` in every kit's
tests, gxlsp's. Not tried: a real printer, and GemX's.

V7 begun 2026-12-29 (each part its own decision). First part done: `HScrollBar` and `VScrollBar` are AESXCL's
`TScrollBar`, now in the component table (gxPascal's and C++'s class from it too), with VB6's ways of it
(`ax_set_sb_vb`: Scroll while the thumb is dragged and Change after, Min above Max, the thumb by LargeChange);
`Line` is a new `TLine` (X1, Y1, X2, Y2, its pen, BorderStyle), which takes no mouse: what is under its box does. The
VB6 importer makes both. Forms made before keep their slider (TypeName "Slider" now) and THLine, TVLine. Tests:
`gui\scrollstest`, `gui\scrollsinput` (Windows), gxPascal's `gui\scrollbars`, the importer's `vb6\paint`.

V7's part A done 2026-12-29: gxPascal's controls made while the program runs (`doc/sdk.md`, "Basic and Pascal"). TForm is
a TWinControl; AESXCL is the only record of what is on what, and the classes ask it (`npg_ctl_*` in `gxpgui.c`). AESXCL
got `ax_place` (Align and Anchors now, not as the form is drawn). Tests: `gui\runtime`; `gui\runtimeuser`
(`pascal.ps1 -User`: the test script as the user). Found on the way and fixed: a Linux or BSD program with zlib in it
let the system's libpng find half of it, and crashed as cairo wrote a picture (now hidden, SQLite too; `linux\gxtest.py`
looks at every program); the tests with a user passed on a 100 % screen only.

V7's part B done 2026-12-29: VB6's `Data` control and what is bound to it. AESXCL has the bar (`TDataControl`:
`ax_data_button`, four buttons and a caption) and keeps the names of the database, the table and the fields;
`gx\basic\gxdata.c` has all the rest, on V6's `gxdb.c`. The Recordset tells who shows it (`GxRsWatch` in `gxrt.h`), so
that the program's `MoveNext` saves and shows as the button does. SQLite is linked only into a program whose forms have
one (`gx_data_init`, called by what the compiler writes). Found on the way and fixed: a Yes/No field left alone by
`AddNew` was Null, `DTPicker1.Value = Date` was refused, the importer left `Visible = 0` out, a grid whose FixedCols
went to 0 began at its second column, and Windows's native parts were drawn past a grid's edge. Tests: `gui\boundtest`,
`gui\boundinput` (Windows), the importer's `vb6\stock`, gxlsp's. Not there: DBGrid, DBList and DBCombo (OCX controls).

V7's part C done 2026-12-29: MDI. It is AESXCL's (`aesxcl\ax_mdi.c`, FormStyle and WindowMenu of a form): the AES knows
nothing of it, a child is a window drawn and moved inside the MDI form's, and the rest of AESXCL asks for a child's
window as for any other (`axw_*`). gxBasic has VB6's MDIForm on it, gxPascal and C++ have Delphi's (FormStyle,
MDIChildren, ActiveMDIChild, Tile, Cascade, ArrangeIcons, Next, Previous, WindowMenu; WindowState too). Found on the way
and fixed: `Forms(i)` counted from 1, `Form1` in Form1's own Form_Load made a second one, the controls of a form known
only as the program runs were not found (`ActiveForm.Text1`), and an event's error that went on to its caller kept the
form for ever (`gx\basic.ps1` did not look at what is left; now it does). Tests: `gui\mditest`, `gui\mdiinput` (Windows),
the importer's `vb6\notes`, gxPascal's `gui\mditest`, gxlsp's.
V7's part D done 2026-12-29: UserControl. A `.ctl` (with its `.xfm`) is a class with a form's own ground, and each of its
controls on a form is an AESXCL container of its own (`TUserControl`: `ControlClass` names it, `Props` is what a VB6 form's
file has of its properties, which the PropertyBag of `ReadProperties` gives). The compiler knows a control's members and
its Events' handlers; `gx\basic\gxgui.c` puts VB6's Extender, UserControl and Ambient over them. Found on the way and
fixed: a PictureBox's Paint that drew with Line or Print asked for the next Paint without an end (what Paint draws is
now drawn once and kept nowhere), and an object of a class did not go to a `ByVal ... As Object` parameter. Tests:
`gui\uctest`, `gui\ucerror`, `gui\ucinput` (Windows), `errors\uc*`, the importer's `vb6\gauge` (a control as VB6's wizard writes one),
gxlsp's, `gx\sdktest.ps1`.
V7's last part done 2026-12-30: ScaleMode. A form's, a user control's and a picture box's scale is that of the controls on
it (Left ... Height, Move, a Line's ends) and of its mouse events, as VB6's (`i_scaled` in `gxgui.c`); a mouse event's X and
Y come as Singles too (`gx_evt_xy`). They start in pixels as before, a frame's are pixels always. The importer read a
Line's ends as twips: VB6 keeps those in the container's units, places and sizes in twips (seen in published forms).
With it, two faults: what `Form_Paint` drew was added to itself at each painting (a form has it in a layer of its own now,
`ax_form_onpaint`, and Refresh calls Paint), and an error that left procedures without a handler lost their locals, so an
object's Class_Terminate never came (`gx_enter`, `gx_leaves`: what a procedure releases, known to the run time; no
slower that can be measured). Tests: `gui\scalestest`, `gui\scalesinput`, `gui\repaintinput`, `errorleaves`, `vb6\about`.
V7 is complete.

gxPascal's `Printers` done 2026-12-30: Delphi's `Printer` with its `Canvas`, `AssignPrn`, and `Dialogs`' `TPrintDialog` and
`TPrinterSetupDialog`. A page has a canvas now (`ax_page_canvas`): every `ax_cv_` call drawn on it becomes a step of the
page, with polygons and clipping as new steps of the PDF writer, Windows's printers and GemX's; C and C++ programs have it
too. `gx\pascal\gxpprint.c` is the printer, `lang\rtl\printers.pas` the unit. Tests: `gui\prntest`, `demo\print.c`; the
same pages looked at through Windows's own PDF driver.

gxPascal's lists and trees done 2026-12-30: `ComCtrls`' `TTreeNodes`/`TTreeNode`, `TListItems`/`TListItem`,
`TListColumns`/`TListColumn` and `TStatusPanels`/`TStatusPanel` as Delphi's objects, tied to AESXCL's nodes and rows, with their
events (`lang\rtl\comctrlsx.inc`). `TTreeView.Selected` is a `TTreeNode` now (it was a number). A form file may name every
event the component's class has. Also: a form's collection (`Items = <...>`) no longer stops at a caption with "end" or "item" in it.
Tests: `gui\lists`, `gui\listsinput`.

gxPascal's data controls done 2026-12-30: `DBCtrls` and `DBGrids`. Each control is the plain one with a `TFieldDataLink`
(`TDBEdit` is a `TEdit`), so a program's own can be written the same way. `TDBGrid` is a `TStringGrid` whose rows are the
dataset's buffers: the grid asks before it moves (`ax_on_grid_query`), the dataset moves, the grid follows; its bar is the
dataset's (`ax_set_grid_scroll`). `TDBNavigator` is VB6's Data control with more buttons (`ax_set_data_buttons`). With them:
Delphi's `TStringGrid` and `TDrawGrid` in full (`grids.pas`), `TEdit`'s and `TMemo`'s SelStart, SelText, MaxLength and
Modified, `TRadioGroup.Items`, `LoadFromStream`/`SaveToStream` of pictures, `ActiveControl`, and components that hear of
each other's end as Delphi's do (`FreeNotification` both ways, `Notification` to all of an owner's). A form file may have
any class of the units now, or of the program (`forms.c`): one that comes from a component's class is that component with
the properties and collections it adds; another is a component without a picture. The Delphi importer keeps the data
controls and `TDataSource`. Tests: `gui\datactls`, `gui\dataform`, `gui\edits`, `gui\dbgridinput`, `gui\stringgrid`,
`delphi\orders`.

gxPascal's Screen, frames, data modules and actions done 2026-12-30. `Forms`: `TFrame` (its `.xfm` made in the frame's own
control, `ax_xfm_into`; a form's `inline` frame with what is different there), `Screen` (forms, data modules, the active form
and control, the work area, fonts, `Cursor`), `Application`'s `OnIdle`, `OnHint`, `OnActivate`, `OnMinimize` ...,
`ProcessMessages`; `Classes`: `TDataModule` (its components on a form never shown). `AppEvnts`: `TApplicationEvents`.
`ActnList`: `TAction` as Delphi's object, linked to buttons, check boxes, tool buttons and menu items by their `Action`: a
property the program or the form's file sets of its own stays (`ax_link_action`). `StdActns`: the edit, window and file
actions. `Menus`: `TMainMenu`, `Items` as a tree the program can make and change, `ShortCut` as Delphi's number,
`TPopupMenu.OnPopup`. A form's main menu and its named separators are components now, as Delphi's. What changed for a program:
`TActionList.OnExecute` has Delphi's parameters (Action, Handled); gxPascal's own with a Sender is `OnNotify`, and a form
file's `OnExecute` takes either. Not in it: visual form inheritance, `OnMessage`. The Delphi importer keeps
frames, data modules, actions, main menus and application events. Tests: `gui\actions`, `gui\actionsinput`, `gui\frames`,
`delphi\shop`.

gxPascal's small missing controls done 2026-12-30. `Spin`: `TSpinEdit`. `ExtCtrls`: `TButtonedEdit` (its two buttons'
pictures from `Images`, a menu under one), `TLinkLabel` (`<a href="...">` and `<a id="...">` in its Caption; the keyboard goes
through its links), `TTrayIcon` (icon, hint, menu, balloon, its pictures in turn; while it is shown the program goes on
without a form). `WinXCtrls`: `TSearchBox`. `ExtDlgs`: `TOpenPictureDialog`, `TSavePictureDialog`. `Graphics`: `TIcon` (reads
.ico files, the largest picture; writes none). `TEdit.TextHint`. In AESXCL: `ax_set_edit_button` ..., `ax_set_spin` ...,
`ax_link_label`, `ax_tray_new` ..., `AX_OFPREVIEW`. Windows alone has the tray icon (elsewhere there is none, and nothing goes
wrong) and the picture shown in the dialog. Tests: `gui\smallctls`, `gui\smallinput`, `gui\trayinput`, `delphi\finder`. Not
yet: `TNumberBox`, `TSpinButton`.

gxPascal's everyday properties done 2026-12-30: 231 members of some 40 classes that Delphi programs use and gxPascal's code
could not (many a form's file could set). Labels, buttons, edits, memos, list and combo boxes, bars, pages, tool bars, dates,
scroll boxes, shapes, splitters; for every control `Constraints`, `Margins`, `ShowHint`, drag and drop (`DragMode`,
`BeginDrag`, `OnDragOver` ...), the wheel, `OnMouseEnter`, `OnMouseLeave`, `OnContextPopup`, `OnCanResize`; for a form
`BorderIcons`, its scroll bars, `OnShortCut`, `OnActivate`; the dialogs' `Options`, `Files`, `CustomColors`. A form with
controls has its own mouse events, `KeyPreview` works, and with an `OnPaint` it draws under its controls. A form file's tool
buttons and tab sheets are the program's objects now, with their events. In AESXCL: `ax_more.c` (what a control has by name
alone), `ax_scroll.c`, `ax_on_constrain`, `ax_on_context_popup`, `ax_on_short_cut`, `ax_on_drag`, `ax_set_hints`.
What changed for a program: a date is a `TDateTime`, no string; `TShape.Shape`, `TBevel.Shape` and `Style`, `TColorBox.Style`
are Delphi's types, no words; `TShape` has `Pen` and `Brush`; an up-down's `OnClick` is the mouse's alone; the wheel goes on
to a control's parents when its handler does not take it. Ours, not Delphi's: a hint shows unless `ShowHint` is False; hints
wait 600 ms and stay 5 s; a splitter moves what is beside it at once (`rsUpdate`).
Kept, with no effect: `AlphaBlend`, `TransparentColor`, `Scaled`, `DoubleBuffered`, `BiDiMode`, `HelpContext`, a form's
`Icon`, `TToolButton.Marked`, `Indeterminate` and `Wrap`, `TEdit.AutoSize`, `TImageList.Masked`, `ColorDepth` and `BkColor`,
`HintColor`, a file dialog's `OnSelectionChange` and its other options. Windows alone chooses several files, has a colour
dialog's own colours and a font dialog's limits. Tests: `gui\moreprops`,
`gui\listprops`, `gui\propsinput`, `gui\barprops`, `gui\barinput`, `gui\commonprops`, `gui\draginput`, `gui\membersfile`.

gxPascal's inherited forms, its program's end and own mouse pointers done 2026-12-31. A form file may start with `inherited`
(or its class come from one that has a form): the ancestors' files are read first, its own changes over them, new controls at
their place (`inherited OK: TButton [2]`), `OnX = nil` takes a handler away; frames too; the Delphi importer keeps them so.
`Application.Run` returns when the program ends, and what is written after it comes then (it returned at once before);
a hidden main form no longer ends the program; `HandleMessage` waits for an event; `Synchronize` works while a modal form is
shown. `Screen.Cursors` and Graphics' `TCursorImage` (.cur files with their hot spot, any small picture); in AESXCL
`ax_cursor_new`, `ax_set_cursor_shape`. On GEM such a pointer has 16 x 16 pixels, black and white. A `.res` file's pointers
are not linked: Windows' own (`LoadCursor`) or a file. Tests: `gui\inherit`, `gui\errinherit`, `delphi\family`, `gui\cursors`.

Undo in edit fields done 2026-12-31, in AESXCL itself (`ax_undo.c`: `ax_undo`, `ax_can_undo`, `ax_clear_undo`), so C, gxBasic
and gxPascal have it: Ctrl+Z in an edit, a memo and a combo box, as in Windows' own: the user's last change, letters typed (or
deleted) one after the other as one; once more, and it is back. Text the program sets leaves nothing to undo. gxPascal:
`Undo`, `CanUndo`, `ClearUndo` of `TEdit`, `TMemo` and `TRichEdit`, and the `TEditUndo` action. A grid's own cell editor has
none (Escape brings its text back). Test: `gui\undoinput`.

Large lists and gxPascal's data grid done 2026-12-31. A list view may leave its items to the program
(`ax_set_owner_data`, `ax_set_items_count`, `ax_on_items_query`): only the rows drawn are asked for. gxPascal:
`TListView.OwnerData`, `OnData`, `OnDataHint`, `OnDataFind`, `OnDataStateChange`, a writable `Items.Count`, `UpdateItems`. A
status bar's panel drawn by the program: `psOwnerDraw`, `OnDrawPanel`, `TStatusBar.Canvas`. Grids: rows drawn as chosen
besides the current one (`ax_set_grid_row_selected`), columns dragged by their fixed cells (`goColMoving`, `OnColumnMoved`,
`ax_grid_move_col`), and a list or a "..." button in a cell's editor (`AX_GQBUTTON`, `ax_set_grid_pick`; Alt+Down or F4 opens
the list, Ctrl+Return the button). `TDBGrid`: `dgMultiSelect` with `SelectedRows` (`TBookmarkList`), chosen with Ctrl or Shift and
the mouse or Shift and the arrows; columns moved with the mouse (`dgColumnResize`); a column's `PickList`, a lookup field's
values, `cbsEllipsis` with `OnEditButtonClick`. A `TBufDataset`'s `BookmarkValid` says no for a deleted record. Tests:
`gui\bigdata`, `gui\bigdatainput`, `gui\dbgridmore`, `gui\dbgridpick`, `gui\dbgridlist`.

`TCodeEdit` done 2027-01-01, in its unit `CodeEdit`: the code editor of AESBuilder (Scintilla) with its languages, colour
schemes, font, marks, `Find`, `ReplaceAll`, `Undo` and `Redo`, its files, events `OnChange` and `OnStatusChange`. Tests: `gui\codeedits`, `gui\codeinput`.

Windows's own controls done 2027-01-01 (`sdk.md`). Found on the way, on every system: `TPageControl.OnChange` came never;
`TCheckBox.AllowGrayed` did nothing, and a click's order of states is now Delphi's (off, grayed, on; `TCheckListBox`'s
too), while gxBasic's CheckBox is never greyed by a click, as VB6's. `TImageList` takes bitmaps: `Add`, `AddMasked`,
`AddIcon`, `AddImages`, `Insert`, `InsertMasked`, `Replace`, `ReplaceMasked`, `Move`, `GetBitmap`, `Draw`. Tests:
`gui\natedits`, `gui\natlists`, `gui\natviews`, `gui\natdates`, `gui\natbars`, `gui\natbtns`, `gui\winmenus`.

Items edited in their place, and drawn by the program, done 2027-01-01, in AESXCL (`ax_itemx.c`: `ax_on_item_edit`,
`ax_set_items_editable`, `ax_item_edit`, `ax_item_place`, `ax_on_item_draw`), on Windows over its own list view and tree view
too (`NM_CUSTOMDRAW`). gxPascal's `TListView` and `TTreeView`: a click on the row, the node already selected edits its text
(not with `ReadOnly`; Return, or the focus gone, keeps it, Escape does not), `OnEditing`, `OnEdited`, `OnCancelEdit`,
`IsEditing`, `TListItem.EditCaption` and `CancelEdit`, `TTreeNode.EditText` and `EndEdit`, both's `DisplayRect`; `Canvas` with
`OnCustomDraw`, `OnCustomDrawItem`, `OnCustomDrawSubItem`, `OnAdvancedCustomDraw`, `OnAdvancedCustomDrawItem` (before and after
it is drawn; its `PaintImages` is not looked at) and, with `OwnerDraw`, `OnDrawItem`: what such a handler changes of the
Canvas's `Font.Color`, `Font.Style` and `Brush.Color` is the item's look. Tests: `gui\viewitems`, `gui\viewedit`, `gui\viewdraw`.

Layout and small controls, done 2027-01-01, in AESXCL (`ax_flow.c`: `ax_set_flow`, `ax_set_grid_panel`, `ax_grid_panel_line`,
`ax_grid_panel_put`, `ax_grid_panel_cell`, `ax_set_child_index`; `ax_hotkey.c`: `ax_hot_key_field`, `ax_hot_key`,
`ax_set_hot_key_rules`, Windows's own hot key control there; `ax_set_section_limits`, `ax_set_section_click`,
`ax_set_section_image`). gxPascal, ExtCtrls: `TFlowPanel` (`FlowStyle`, `AutoWrap`, `GetControlIndex`, `SetControlIndex`,
`AlignWithMargins` looked at) and `TGridPanel` (`ColumnCollection`, `RowCollection` with `ssAbsolute`, `ssPercent` and `ssAuto`,
`ControlCollection` with spans, `ExpandStyle`, `CellRect`). ComCtrls: `THeaderControl.Sections` (`MinWidth`, `MaxWidth`,
`AllowClick`, `ImageIndex`), `Images`, `OnSectionClick`, `OnSectionResize`; `THotKey`; `TComboBoxEx` with `ItemsEx` and `Images`.
A list view's columns keep to their `MinWidth` and `MaxWidth`. Not there: a panel's `AutoSize`, `OnSectionTrack`, a section the
program draws, the picture in the field of a `csExDropDown` the user types in. Tests: `gui\panels`, `gui\smallform`,
`gui\smallwin`.

**gxPascal: resources, readers and writers, the registry.** `{$R x.res}` and `{$R x.rc}` put a file's resources in the program
on every system: gxpascal reads the compiled file or the script itself (`res.c`: RCDATA, BITMAP, ICON, CURSOR, a type of one's
own, STRINGTABLE, `#define` with sums, `#include`), makes tables of them in the unit's C, and nprt's `npres.c` finds them by
name or number; the `.rc` reader's bytes are the same as llvm-rc's. `{$R *.res}` of a program that has none is silent. SysUtils:
`FindResource`, `LoadResource`, `SizeofResource`, `LockResource`, `LoadStr`, `FmtLoadStr` (the Windows unit's go the same way,
then to the `.exe` itself); Types: `RT_RCDATA` and the others; Classes: `TCustomMemoryStream`, `TResourceStream`; Graphics:
`LoadFromResourceName` and `LoadFromResourceID` of a bitmap, an icon, a pointer, a picture. Classes: `TStreamReader`,
`TStreamWriter`, `TStringReader`, `TStringWriter`, `TBinaryReader`, `TBinaryWriter` (a PC's order of bytes everywhere). IniFiles:
dates, times, `ReadBinaryStream`, its methods virtual. `Registry`: `TRegistry`, `TRegIniFile`, `TRegistryIniFile`; Windows's
registry there, elsewhere `~/.config/gxpascal/PROGRAM.reg` (on an Atari `PROGRAM.REG` beside the program). Not there: the
resources are not in the Windows `.exe` as Windows's own, so its icon and version are still the linker's; menus, dialogs and
versions of a `.rc` are passed over with a warning; a `Char` read is a byte of UTF-8. Tests: `resources`, `readwrite`,
`regsettings`, `gui\respics`.

Done when, for each step: what it adds behaves as VB6's documentation says, in tests with a `.out`; the existing
`lang\tests` (Basic and Pascal), `gx\sdktest.ps1` and the VB6 importer's tests still pass; and `gxbasic.md` says what
changed.
