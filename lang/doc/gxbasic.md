# gxBasic guide

gxBasic is the BASIC side of AESBuilder: the language of Visual Basic 6,
compiled to C and then to a native Windows program by the llvm-mingw that comes
with AESBuilder. Forms are AESXCL forms (`.xfm` files, Delphi's text form
format), drawn in AESBuilder's designer. The same program builds for Linux,
FreeBSD, NetBSD, the web, GemX and Atari TOS too: the sections near the end say
what differs there.
There is no COM, now or later: no OCX controls, no `CreateObject`, no type
libraries. The classes VB6 programs used most through it, `Dictionary`,
`FileSystemObject`, `RegExp`, `DOMDocument`, `XMLHTTP` and `Winsock`, are
gxBasic's own.

It is one IDE and one bundle: the same AESBuilder folder builds C and BASIC
projects, for x64, x86 and arm64.

## A first program

**File > New BASIC project** makes a project with one form, `Form1`:

- `Form1.xfm`, the form: its controls, where they are, their properties. The
  designer edits it.
- `Form1.frm`, the form's code: its event handlers, its procedures.

**Project > Run** builds and starts it. The first form of the project starts
the program unless a module has a `Sub Main`.

A console program is a project with modules (`.bas`) and no forms. It starts at
`Sub Main`, and `Debug.Print` writes to the console:

```vb
Sub Main()
    Dim name As String
    name = "world"
    Debug.Print "Hello, "; name
End Sub
```

A project can also have class modules (`.cls`) and user controls (`.ctl`).

## The language

gxBasic compiles VB6 code as it is. Among what it has:

- **Types:** Byte, Integer, Long, LongLong, LongPtr, Single, Double, Currency,
  Date, String, `String * n`, Boolean, Variant (a Decimal in it by `CDec`, an
  error value by `CVErr`), Object, user types (`Type`),
  Enums, arrays (fixed, dynamic, `ReDim Preserve`, any lower bound).
- **Statements:** `If`, `Select Case`, `For`, `For Each`, `Do`, `While`,
  `With`, `GoTo`, `GoSub`, `On n GoTo` and `On n GoSub`, `On Error GoTo` (0
  and -1 too) / `Resume Next`, `Exit`, `End`, `Stop`, `Debug.Assert`, the Mid
  statement, `LSet` and `RSet`, `Date =` and `Time =`.
- **Procedures:** `Sub`, `Function`, `Property Get/Let/Set`, `Optional` with
  defaults, `ParamArray`, `ByVal` and `ByRef`, named arguments (`unit:="cm"`).
- **Classes:** `.cls` modules, `New`, `Set`, `Nothing`, `Is`, `TypeOf`,
  `Class_Initialize` / `Class_Terminate`, events (`Event`, `RaiseEvent`,
  `WithEvents`, `As New` too), `Implements`, the `Collection`, and `Dictionary`,
  `FileSystemObject`, `RegExp`, `JSON`, `DOMDocument`, `XMLHTTP` and `Winsock`
  (below).
- **Files:** `Open` for Input, Output, Append, Binary and Random; `Print #`,
  `Write #`, `Input #`, `Line Input #`, `Width #`, `Get` and `Put` (records of
  Types too), `Lock` and `Unlock`, `Seek`, `EOF`, `LOF`, `Dir`, `Kill`, `Name`,
  `FileCopy`, `MkDir`, `ChDrive`, `GetAttr` and `SetAttr`...
- **The library:** strings (`Left`, `Mid`, `InStr`, `Replace`, `Split`, `Join`,
  `StrConv`, `Like`, `Filter`, `LeftB`, `MidB`, `InStrB`...), numbers, dates
  (`DateAdd`, `DateDiff`...), `Format` (with the week's first day and the
  year's first week), `FormatNumber`, `FormatCurrency`, `FormatPercent`,
  `FormatDateTime`, `Partition`, `Choose`, `Switch`, `IIf`, `CallByName`,
  `Shell`, `AppActivate`, `SendKeys`, `Beep`, `Environ`, `Command`, `MsgBox`,
  `InputBox`, and VB6's constants (`vbCrLf`, `vbKeyF1`, `vbHourglass`,
  `vbButtonFace`...).
- **Money:** `Pmt`, `IPmt`, `PPmt`, `PV`, `FV`, `NPer`, `Rate`, `NPV`, `IRR`,
  `MIRR`, `SLN`, `SYD` and `DDB`.
- **Conditional compilation:** `#If`, `#ElseIf`, `#Else`, `#End If`, `#Const`.
  `Win32`, `VBA6`, `VBA7` and `gxBasic` are True; `Win64` is True when the
  project builds for x64 or arm64. For a Linux target `Linux` is True and
  `Win32` False; for the web `Web` is True and `Win32` False.
- **VB6 habits:** `DefInt A-Z` and the other `Def` statements, `[names]` in
  brackets, comments that go on after ` _`, `Attribute` lines.

**Errors.** `Err` has Number, Description, Source, HelpFile and HelpContext, to
read and to set, LastDllError, Raise and Clear. `Erl` is the last line number the
procedure passed (`10 x = 1`), 0 with none. `CVErr(n)` makes a Variant that is an
error, for a function to give back; `IsError` knows it.

**Settings** are what a program keeps from one run to the next:

```vb
SaveSetting "MyApp", "Window", "Left", 120
x = GetSetting("MyApp", "Window", "Left", 0)    ' 0 when it is not there
v = GetAllSettings("MyApp", "Window")           ' v(i, 0) the name, v(i, 1) the value
DeleteSetting "MyApp", "Window", "Left"         ' without "Left" the section, without both all
```

| On | they are in |
| --- | --- |
| Windows | the registry, where VB6 has them: `HKEY_CURRENT_USER\Software\VB and VBA Program Settings\MyApp` |
| Linux, FreeBSD, NetBSD, GemX | `~/.config/gxbasic/MyApp.ini` (`XDG_CONFIG_HOME` when it is set) |
| Atari TOS | `MYAPP.INI` beside the program |
| the web | the browser's own storage for the page's site |

**Resources.** `LoadResString` is a word of the language pack (see Languages).
`LoadResPicture(id, vbResBitmap)` and `LoadResData(id, "CUSTOM")` read files of the
folder `res` beside the program, VB6's `.res` as files: `res\101.bmp`,
`res\101.CUSTOM`. `LoadResData` gives an array of Bytes. One that is not there is
error 326. `SavePicture pic, "name.bmp"` writes a picture: a BMP, or a PNG when the
name ends in `.png`.

**SendKeys and AppActivate.** On Windows `SendKeys` types into the window that has
the keys, any program's, and `AppActivate` brings a window to the front by its
title or by what `Shell` gave. Elsewhere both know the program's own forms only.
`SendKeys keys, True` waits until the program's forms have had the keys.

**DoEvents** gives the forms their events, timers' too, and returns the number of
forms shown. A timer whose handler calls it does not start again until that handler
ends.

## Forms

The designer places controls as VB6's does (Left, Top, Width, Height, in
pixels) and keeps the form in the `.xfm`. A control array's elements are
objects `opt_0`, `opt_1` ... with `Index = 0`, `1` ... (`opt(0)` in the code).
The **Events** page of the inspector writes a handler into the `.frm`:

```vb
Private Sub cmdOK_Click()
    MsgBox "Hello, " & txtName.Text
End Sub
```

| Control | Members | Events |
| --- | --- | --- |
| Label | Caption | |
| Button | Caption, Value | Click |
| Check box, option button | Caption, Value | Click |
| Edit box | Text, Locked, SelStart, SelLength, SelText, MaxLength, PasswordChar, Alignment, MultiLine | Change, KeyPress, KeyDown, KeyUp, GotFocus, LostFocus |
| Popup, combo, list box | AddItem, RemoveItem, Clear, List, ListCount, ListIndex, ItemData, NewIndex, TopIndex, Sorted, Style, Text; the list box Selected, SelCount, MultiSelect; the combo box SelStart, SelLength, SelText | Click, DblClick (list) |
| Table view (ListView) | ListItems, ColumnHeaders, View, SelectedItem, Sorted, SortKey, SortOrder, FindItem ... (below) | Click, ItemClick, ColumnClick |
| Page control (TabStrip) | Tabs, SelectedItem, TabCaption (below) | Click |
| Slider, progress, up-down | Value, Min, Max | Change; Scroll (slider) |
| Scroll bar | Value, Min, Max, SmallChange, LargeChange | Change, Scroll |
| Line | X1, Y1, X2, Y2, BorderColor, BorderWidth, BorderStyle | |
| Text view | Text | Change |
| Web view | Navigate | |
| Picture box | PSet, Line, Circle, Print, Cls, PaintPicture, Point, Scale and the rest of "Drawing" below; Picture, Image, AutoSize | Click, DblClick, Paint |
| Image | Picture, Stretch | Click |
| Shape | Shape, BorderColor, BorderWidth, BorderStyle, FillColor, FillStyle, BackColor, BackStyle | |
| Drive list | Drive, List, ListCount, ListIndex, Refresh | Change |
| Folder list | Path, List, ListCount, ListIndex, Refresh | Click, Change |
| File list | Path, Pattern, FileName, List, ListCount, ListIndex, Selected, Hidden, System, Refresh | Click, DblClick, PathChange, PatternChange |
| Menu item | Caption, Checked, Enabled, Visible | Click |
| Timer | Interval, Enabled | Timer |

Every control has Name, Enabled, Visible and SetFocus, and (A13) these, on
every control that is drawn:

- `Left`, `Top`, `Width`, `Height` and `Move left[, top[, width[, height]]]`,
  in pixels from its container's corner (not VB6's twips);
- `Tag` (a String; a menu item and a timer have it too), `ToolTipText`;
- `TabIndex` (its turn in its container; set, the others move over) and
  `TabStop`;
- `Font` with `Name`, `Size`, `Bold`, `Italic`, `Underline`, `Strikethrough`
  and `Weight`, or `FontName`, `FontSize`, `FontBold`, `FontItalic`,
  `FontUnderline`, `FontStrikethru`. `Set a.Font = b.Font` copies it; a font of
  the program's own is `New StdFont`;
- `ForeColor`, `BackColor` (a control the theme draws, as a button, may keep
  its ground);
- `MousePointer` (`vbHourglass`, `vbCrosshair` ... while the mouse is over it;
  off Windows GEM's nearest form);
- `Parent` (its form; a menu item and a timer too), `Container` (the control
  or form it is in; it can be `Set` to another of the same form);
- `ZOrder [0|1]` to the front or the back of its container (a control with an
  Align keeps its place), `Refresh`;
- `hWnd`: its form's window, as AESXCL draws the controls in it (0 while the
  form isn't shown). Elsewhere than on Windows it is the AES's window number.

`TypeOf c Is TextBox` and `TypeName(c)` give VB6's name of a control's kind
(`Label`, `CommandButton`, `OptionButton`, `Frame`, `Timer` ...).

**The lists (A13).** `AddItem text[, index]`; `List(i)` can be set; `ItemData(i)`
is a Long that goes with its item when the list is sorted or an item removed;
`NewIndex` is where the last AddItem put it. `Sorted`, `Style`, `MultiSelect` and
a text box's `MultiLine` are the designer's: setting one while the program runs is
error 383, as in VB6.

**The table view (VB6's ListView)** has VB6's objects:

```vb
Dim it As ListItem
lv.ColumnHeaders.Add , "size", "Size", 60, lvwColumnRight
Set it = lv.ListItems.Add(, "k1", "pear")
it.SubItems(1) = "3"
Set lv.SelectedItem = lv.ListItems("k1")
```

- `ListItems` and `ColumnHeaders`: Add, Item (by number from 1 or by key), Count,
  Remove, Clear, `For Each`. A `ListItem` has Text, SubItems(i), ListSubItems,
  Key, Tag, Index, Selected, Checked, ForeColor, EnsureVisible (no Bold); a
  `ColumnHeader` Text, Width, Alignment, Key, Tag, Index, SubItemIndex.
- `View` (`lvwReport` ...), `Sorted`, `SortKey`, `SortOrder`, `MultiSelect`,
  `Checkboxes`, `FullRowSelect`, `GridLines`, `HitTest`, `GetFirstVisible`,
  `FindItem`. `Icons` and `SmallIcons` are kept and not drawn.
- `lv_ItemClick(ByVal Item As ListItem)` and
  `lv_ColumnClick(ByVal ColumnHeader As ColumnHeader)`; with `As Long` they get
  its number.
- `SelectedItem` is Nothing until a row is chosen.

**The page control (VB6's TabStrip)**: `Tabs(i)` or `Tabs("key")` with Caption,
Key, Tag, Index and Selected, `Tabs.Count`, `For Each`, and `SelectedItem`. The
pages are the designer's: no Tabs.Add.

**A form's own members (A13).** In the form's code they need no `Me`, as in VB6
(`Caption = "x"`, `Move 0, 0`, `Print "Hello"`); a name the program declares goes
before them.

- `Left`, `Top`, `Width`, `Height` and `Move`: the whole window's, in pixels
  (set before it shows, it opens there; on Linux and the BSDs without the window
  manager's frame); `ScaleWidth`, `ScaleHeight` its inside;
- `WindowState` (`vbNormal`, `vbMinimized`, `vbMaximized`; minimized only where
  the system's windows can be: Windows, X11), `KeyPreview`, `Enabled`, `Tag`,
  `Name`, `hWnd`, `MousePointer`, `ActiveControl` (Nothing when none has it);
- `Font` and the Font members: what is drawn on the form, not its controls';
- `Controls(i)` from 0, `Controls("name")` (a control array's name: the array),
  `Controls.Count`, `For Each`, `Controls.Add` and `Controls.Remove` (below);
- a form's controls by name where only the running program knows the form:
  `Screen.ActiveForm.txtName.Text`, `Forms(i).cmd(2).Caption`;
- `PopupMenu menu[, flags[, x[, y]]]`: a menu of its menu bar, one hidden with
  `Visible = False` too, where the mouse is or at x, y; the chosen item's Click
  comes before the next line. The flags do nothing;
- `SetFocus`, `ZOrder`, `Refresh`; `Icon` is kept and not shown;
- `PrintForm`: the form as it is on the screen, on a page of its own (Printing).

**Drawing (A13), on a form and on a picture box:**

- `PSet`, `Line`, `Circle`, `Print`, `Cls`, with `ForeColor`, `BackColor`,
  `FillColor`, `FillStyle`, `DrawWidth`, `DrawStyle`, `DrawMode` (`vbInvert`,
  `vbXorPen` ...), `CurrentX`, `CurrentY` and the Font. In a With they start with
  the point: `.Line (0, 0)-(9, 9), vbRed, BF`.
- `Point(x, y)`: the colour there, -1 outside. `TextWidth`, `TextHeight`.
- `PaintPicture picture, x, y[, width, height[, x2, y2[, width2, height2[,
  opcode]]]]`: a picture or a part of it, stretched, or turned over by a negative
  size; opcode `vbSrcCopy`, `vbSrcInvert` ...
- `Image`: a Picture of what is there now. `Picture`: what is under the drawing.
- `ScaleMode` starts as `vbPixels`; the others (twips, points, characters,
  inches ...) count 96 pixels an inch everywhere. `Scale (x1, y1)-(x2, y2)`, or
  `ScaleLeft`, `ScaleTop`, `ScaleWidth`, `ScaleHeight`, make coordinates of the
  program's own; `Scale` alone goes back to pixels. `ScaleX` and `ScaleY` turn
  a size from one unit into another.
- As in VB6, the controls on it are placed and sized in the same coordinates
  (`Left`, `Top`, `Width`, `Height`, `Move`, a Line's `X1` to `Y2`), and its
  mouse events' X and Y are in them; a `UserControl`'s too. Those of controls in
  a frame, and of the mouse on a control without a ScaleMode, are pixels.
- What `Form_Paint` and `Picture1_Paint` draw is replaced the next time they
  draw; what is drawn elsewhere stays. `Refresh` calls Paint.

A form also has Caption, Show and Hide, and the events `Form_Load`, `Form_Initialize`,
`Form_Resize`, `Form_Unload(Cancel)` and `Form_LanguageChange`. `Unload Me`
closes it. Unlike VB6, a form is loaded (`Form_Load`) as its object is made,
not when its controls or its own properties are first used, and `Unload`
keeps the object: using it afterwards doesn't load it again. `Form_Terminate`
comes as the last reference to the unloaded form goes, as VB6's.

**The keys and the mouse (A13):** as VB6's, with VB6's parameters:

- `KeyDown(KeyCode, Shift)` and `KeyUp(KeyCode, Shift)` on every control that
  takes the focus (buttons, check and option buttons, edit boxes, lists,
  sliders, up-downs, text views, picture boxes, the table view, the drive,
  folder and file lists). KeyCode is VB6's (`vbKeyA` 65, `vbKeyF2` 113,
  `vbKeyLeft` 37 ...); set to 0 in KeyDown, the key goes no further (no
  KeyPress). Shift: 1 Shift, 2 Ctrl, 4 Alt. GEM has no key-release event:
  KeyUp comes once the key is done with.
- `MouseDown`, `MouseMove`, `MouseUp(Button, Shift, X, Y)` on every control
  that is drawn (not menu items, timers, lines or the web view), in pixels from
  the control's corner. Button: 1 left, 2 right, 4 middle; MouseMove's 0 when
  no button is held. VB6's order: MouseDown, MouseUp, then Click.
- A scroll bar's `Scroll` as its thumb is dragged, then one `Change` when it is
  let go; its arrows, its track, the keys and `Value =` make a `Change` alone, as
  in VB6. `Min` above `Max` turns it round (an upright bar whose top is 100),
  the thumb is as long as `LargeChange` is to the range, and a `Value` outside
  Min and Max is error 380. A slider's `Scroll` comes with each `Change` of a drag. The table view's (VB6's ListView's)
  `ItemClick(Item)`, then Click, and `ColumnClick(ColumnHeader)`; the page control's
  (VB6's TabStrip's) `Click` as another page is chosen.
- The form's own: `Form_Click`, `Form_DblClick`, `Form_KeyDown`, `Form_KeyUp`,
  `Form_KeyPress(KeyAscii)` (with `KeyPreview = True`, before
  the control that has the focus; without it, when no control has it), the
  mouse events where it has no control, `Form_Activate` and
  `Form_Deactivate` as it comes to the top or leaves it, `Form_Paint`,
  `Form_QueryUnload(Cancel, UnloadMode)` before `Form_Unload` (UnloadMode 0
  closed by the user, 1 `Unload` in the code; Cancel not 0 keeps it), and
  `Form_Terminate` as its object goes.

A handler's parameters are the event's (Integer, Long, Single or Double each,
ByRef or ByVal; a control array's Index first), or it is an error. A Sub
named as a VB6 event that nothing calls -- `Text1_Validate`, a label's
`KeyDown` -- is warned about (`warning:` beside the errors); the program is
still made.

**Languages (A6d):** a program's words by id, from a pack folder as GemX's
apps keep theirs: `strings.msg` the English (`TXT_OPEN_DOTS  Open...` a
line), `po\el.po` each language's (gettext's `.po`, msgid the id).
`App.LoadLanguagePack(App.Path & "\lang")` reads it; `LoadResString(id)`
gives a word in the language (an id is a name or a number, as VB6's
`LoadResString(101)`; none: the id itself). `App.Language` is the language
(`"en"`, `"el"`; the system's at first: LANG, else Windows's); set while the
program runs, every form's `.xfm` words (their ids `Form1.Command1.Caption`,
in the same `.po` files) are translated again, then each form's
`Form_LanguageChange` sets what the program made in code.

**Control arrays:** controls of one name with an `index` share a handler that
gets the index, as in VB6. `opt(2).Caption`, `opt.Count`, `opt.UBound` and
`For Each b In opt` work on the array. Menu items can be arrays too.

**Controls made while the program runs (A13):**

```vb
Private WithEvents cmdExtra As CommandButton

Private Sub Form_Load()
    Load mnuRecent(1)                       ' a new element of a control array
    mnuRecent(1).Caption = "letter.txt"
    mnuRecent(1).Visible = True
    Set cmdExtra = Controls.Add("VB.CommandButton", "cmdExtra")
    cmdExtra.Move 10, 10, 80, 25
    cmdExtra.Visible = True
End Sub

Private Sub cmdExtra_Click()
    Unload mnuRecent(1)
End Sub
```

- `Load ctl(i)` adds an element to a control array: a copy of the one with the
  lowest index, with the properties it has at that moment, in the same
  container, but not `Visible`. A list gets the rows of the form's file, not
  those added since; an option button is not chosen; what a frame holds is not
  copied. The array's handlers are its too, with its `Index`. A menu item comes
  after the element before it.
- `Unload ctl(i)` takes away one that `Load` made, also in its own event. One of
  the form's file can't be (error 362); hide it.
- `Controls.Add(ProgID, name[, container])` makes any control:
  `"VB.CommandButton"`, `"VB.Timer"` and VB6's others, `"MSComctlLib.ListViewCtrl"`,
  `"MSComctlLib.TreeCtrl"` ..., or a component's own name without a library
  (`"StringGrid"`). It is not `Visible` at first, and a timer's `Interval` is 0. A
  menu item can't be made so: `Load` one. `Controls.Remove` takes its name, its
  place or the control.
- `WithEvents x As CommandButton` (or another kind of control) at the top of a
  form or a class: `Set x =` a control, and `x_Click` and the others are called for
  it, after the form's own handlers; for a control of the form's file too. A class
  with `Public WithEvents txt As TextBox` can so serve many text boxes.
- Errors: 340 no such element, 341 the index is negative, 343 not an array, 360
  loaded already, 361 not a form or a control, 362 made in the designer, 364 it was
  unloaded, 711 no such class, 727 the name is taken, 730 no such name.

**MDI: a window with windows in it (A13 V7).** A form whose `FormStyle` is
`fsMDIForm` is VB6's MDIForm, the program's one; the forms with `fsMDIChild` are
its children (`MDIChild` is True) and open inside it. `Dim f As New frmDoc:
f.Show` makes one more. The MDI form shows by itself with its first child.

- The MDI form's events are `MDIForm_Load`, `MDIForm_Resize`,
  `MDIForm_QueryUnload` ... (`Form_Load` ... do too). Its controls are strips:
  `Align` them (a panel at the top with buttons, one at the bottom); what they
  leave is the children's.
- `ActiveForm`: the child on top, Nothing when there is none.
  `ActiveForm.txtNote.Text` reaches its controls.
- `Arrange vbCascade`, `vbTileHorizontal`, `vbTileVertical`, `vbArrangeIcons`.
- `Load` shows a child, unless `AutoShowChildren` is False.
- The form's `WindowMenu` (VB6's `WindowList`) is the menu that ends with the
  list of the children, the active one checked. A child with a menu bar of its
  own shows it in place of the MDI form's.
- A child is moved by its title and sized by its edges, minimized to a title at
  the bottom, maximized to all of the room; scroll bars come when one is past
  the edge. Ctrl+F6 or Ctrl+Tab goes to the next one, Ctrl+F4 closes it. A child
  whose `Position` is `poDefault` gets its place and size from the MDI form.
- When the MDI form closes, its `QueryUnload` comes first, then each child's
  (UnloadMode `vbFormMDIForm`), then each child's `Unload`, then its own; one
  that cancels keeps all of them.
- Errors: 366 no MDI form in the program, 403 an MDI form shown modally, 404 a
  child shown modally. Not there: a Picture behind the children, and a maximized
  child keeps its own title (VB6 puts it into the MDI form's).

**User controls: controls of your own (A13 V7).** `Meter.ctl` is a user control's
code, `Meter.xfm` beside it what is on it (a form's file, its `ClientWidth` and
`ClientHeight` the control's first size). Its `Public` properties, methods and
`Event`s are what a form sees:

```vb
' Meter.ctl
Public Event Changed(ByVal Was As Integer)
Private mValue As Integer

Public Property Get Value() As Integer
    Value = mValue
End Property
Public Property Let Value(ByVal v As Integer)
    Dim was As Integer
    was = mValue
    mValue = v
    lblText.Caption = v & " %"
    PropertyChanged "Value"
    RaiseEvent Changed(was)
End Property

Private Sub UserControl_ReadProperties(PropBag As PropertyBag)
    mValue = PropBag.ReadProperty("Value", 0)
End Sub
```

On a form it is a `TUserControl` whose `ControlClass` is `Meter`; its `Props` are
the first values of its properties, a line each (`Value=40`, `Caption="Load"`),
which `ReadProperties` reads (a `.ctl` with none has the properties of those
names set):

```
  object Meter1: TUserControl
    Left = 8
    Top = 8
    Width = 160
    Height = 24
    ControlClass = 'Meter'
    Props.Strings = (
      'Value=40')
  end
```

The form then has `Meter1.Value = 50` and `Private Sub Meter1_Changed(ByVal Was As
Integer)`; a control array's handler gets `Index` first, as any.

- A form gives it what it gives every control: Name, Index, Left, Top, Width,
  Height, Move, Visible, Enabled, Tag, TabIndex, TabStop, ToolTipText, ZOrder,
  SetFocus, Container, Parent, and the GotFocus and LostFocus events. A member of
  that name in the `.ctl` comes first.
- In the `.ctl`, `UserControl` is the control itself (BackColor, ScaleWidth, Line,
  Print, Controls, Size ...; a form's names, also without `UserControl.`), `Me` its
  object, `Ambient` what its form is like (DisplayName, UserMode, BackColor,
  ForeColor, Font), `Extender` what the form gives it, `Parent` the form.
- Its events: `UserControl_Initialize`, then `InitProperties` (one made by
  `Controls.Add`) or `ReadProperties`, `Resize`, `Show`, then `Paint`, `Click`,
  `DblClick`, the mouse's and the keys', `EnterFocus` and `ExitFocus` (the focus
  comes into it, goes out of it), `GotFocus` and `LostFocus` (it has it itself:
  `TabStop`, and nothing on it that takes the focus), `Hide`, `Terminate`
  (when its form's object goes, `Set f = Nothing`, not at its `Unload` already).
  `WriteProperties` is the designer's in VB6: nothing calls it here.
- `Dim m As Meter`, `Set m = Meter1`, `TypeOf c Is Meter`, `Private WithEvents m As
  Meter`, and `Controls.Add("Project1.Meter", "Meter2")` work; `New Meter` does
  not (VB6's own rule). One user control can have others on it, not itself.
- `PropertyBag` is a class for the program too: `WriteProperty`, `ReadProperty`,
  `Contents` (bytes, to be kept in a file).
- Not there: property pages, `AsyncRead`, a mask picture and transparent ones,
  `DataBindings`, and `.ocx` files: a user control is part of its program.

**Menus and timers** are in the palette's last group, "Menus and timers": a
click adds a menu to the menu bar, an item to the selected menu, or a timer.

**VB6's objects:**

- `App`: Path, EXEName, Title, hInstance, ThreadID, PrevInstance, HelpFile;
  Language and LoadLanguagePack (A6d, above). `App.LogEvent "text", type` writes
  to the program's log: `App.StartLogging "my.log", vbLogToFile` chooses a file
  (`vbLogOverwrite` begins it again, `vbLogOff` stops); with none it is Windows'
  event log, and the system's log on Linux, the BSDs and GemX. LogMode and
  LogPath say which.
- `Screen`: Width, Height (twips), TwipsPerPixelX/Y, MousePointer, ActiveForm
  and ActiveControl (Nothing when there is none), FontCount and Fonts(i).
- `Clipboard`: GetText, SetText, Clear, GetFormat (text).
- `Forms`: the forms shown: `Count`, `Forms(0)` to `Forms(Count - 1)`, `For Each`.
- `CommonDialog`: Windows' Open, Save As, Color and Font dialogs. It is an
  object, not a control:

```vb
Private dlg As New CommonDialog

Private Sub mnuOpen_Click()
    dlg.Filter = "Text files (*.txt)|*.txt|All files|*.*"
    dlg.CancelError = True
    On Error GoTo cancelled
    dlg.ShowOpen
    txtFile.Text = dlg.FileName
cancelled:
End Sub
```

## Drawing

A **picture box** keeps what the program draws on it and draws it again
whenever Windows asks, as VB6 does with `AutoRedraw = True`; `Cls` clears it.
The graphics methods have VB6's syntax:

```vb
Private Sub Form_Load()
    Picture1.Line (10, 10)-(60, 40), vbRed, BF       ' a filled box
    Picture1.Line -(120, 20)                          ' on from where the last one ended
    Picture1.FillStyle = 0                            ' solid: circles and B boxes are filled
    Picture1.FillColor = RGB(135, 206, 250)
    Picture1.Circle (100, 60), 25, vbBlue
    Picture1.Circle Step(0, 0), 40, , 0, 3.14159, 0.5 ' half an ellipse, from the same centre
    Picture1.PSet (5, 5), QBColor(12)
    Picture1.CurrentX = 10: Picture1.CurrentY = 80
    Picture1.Print "Total:"; 42
End Sub

Private Sub Picture1_Paint()
    ' runs each time the box is drawn; what it draws is not kept
    Picture1.Line (0, 0)-(Picture1.ScaleWidth - 1, Picture1.ScaleHeight - 1), vbBlack, B
End Sub
```

Coordinates are pixels (VB6's `ScaleMode = vbPixels`). A picture box's and
an image's `Picture` is a file the designer puts into the program, or one
loaded while it runs:

```vb
Set Image1.Picture = LoadPicture(App.Path & "\logo.png")   ' PNG, JPEG, GIF, BMP
Set Picture1.Picture = Image1.Picture
Image1.Picture = LoadPicture()                              ' none
Image1.Stretch = True                                       ' fill the image's size
```

A **shape** is a rectangle, square, oval, circle or rounded one (`Shape` 0 to
5) with VB6's border and fill properties. A **drive list** lists the drives as
`c: [SYSTEM]`; `Drive` is the chosen one's text, and setting it (`Drive1.Drive
= "d"`) chooses another and calls `Drive1_Change`.

## Folders and files

The **folder list** (VB6's DirListBox) shows the drive, the folders down to
its `Path`, then `Path`'s folders; a double click opens one and calls
`Dir1_Change`. `List(-1)` is `Path`, `List(-2)` the folder above it, and
`List(0)` to `List(ListCount - 1)` its folders, all full paths. The **file
list** (FileListBox) shows `Path`'s files that match `Pattern`
(`"*.bas;*.frm"`); `FileName` is the chosen one. VB6's three lines wire them:

```vb
Private Sub Drive1_Change()
    Dir1.Path = Drive1.Drive          ' "c: [SYSTEM]": that drive's current folder
End Sub

Private Sub Dir1_Change()
    File1.Path = Dir1.Path
End Sub

Private Sub File1_DblClick()
    MsgBox File1.Path & "\" & File1.FileName
End Sub
```

Hidden and system files are left out unless `Hidden` or `System` is True. A
`Path` that is not there is error 76.

## Dictionary, FileSystemObject and RegExp

VB6 programs took these from Windows' own libraries (Microsoft Scripting Runtime
and VBScript Regular Expressions 5.5). In gxBasic they are part of the language,
on every system, with the same members, results and error numbers. `New` makes
one; there is nothing to refer to. `As Scripting.Dictionary` and
`New Scripting.FileSystemObject` work too, and `CreateObject("Scripting.Dictionary")`
is an error that says to write `New Dictionary`.

```vb
Dim ages As New Dictionary, who As Variant
ages.CompareMode = TextCompare          ' "ann" is "Ann"; before anything is added
ages("Ann") = 31
ages.Add "Bo", 27                       ' error 457 when it is there
If ages.Exists("ann") Then ages("ann") = ages("ann") + 1
For Each who In ages                    ' the keys, in the order they were added
    Debug.Print who & ": " & ages(who)
Next
```

- **`Dictionary`:** `Add`, `Item`, `Exists`, `Remove`, `RemoveAll`, `Count`,
  `Key` (renames one), `Keys` and `Items` (arrays from 0), `CompareMode`. A key
  is any value but an array; `1` and `"1"` are two. Reading a key that is not
  there adds it, empty, as VB6's did. `ages!Ann` is `ages("Ann")`.

```vb
Dim fs As New FileSystemObject, ts As TextStream, f As File
Set ts = fs.CreateTextFile("list.txt", True)
For Each f In fs.GetFolder(".").Files
    ts.WriteLine f.Name & vbTab & f.Size
Next
ts.Close
Set ts = fs.OpenTextFile("list.txt", ForReading)
Do Until ts.AtEndOfStream
    Debug.Print ts.ReadLine
Loop
ts.Close
```

- **`FileSystemObject`:** the names (`BuildPath`, `GetFileName`, `GetBaseName`,
  `GetExtensionName`, `GetParentFolderName`, `GetAbsolutePathName`,
  `GetTempName`...), `FileExists`, `FolderExists`, copying, moving and deleting
  (with `*` and `?`), `CreateFolder`, `GetFile`, `GetFolder`, `GetDrive`,
  `Drives`, `GetSpecialFolder`, `CreateTextFile`, `OpenTextFile` and
  `GetStandardStream`; and the `File`, `Folder`, `Drive` and `TextStream` they
  give, with VB6's members.
- Text files are UTF-8 (VB6's were ANSI), with or without a mark at the start;
  Unicode ones (`TristateTrue`) are UTF-16 as VB6's.
- `File`, `Match` and the others have no default property: write `f.Path` and
  `m.Value`. A collection's or a Dictionary's item, `files("a.txt")`, is there.
- Off Windows a path's `\` is a `/` too, as in the file statements; the one
  drive is the system's, and a file that is not there to be written is read-only.

```vb
Dim re As New RegExp, m As Match
re.Pattern = "(\w+)@(\w+)\.org"
re.Global = True
For Each m In re.Execute("ann@example.org, bo@test.org")
    Debug.Print m.FirstIndex; m.Value; " is "; m.SubMatches(0)
Next
Debug.Print re.Replace("ann@example.org", "$2: $1")
```

- **`RegExp`:** `Pattern`, `Global`, `IgnoreCase`, `MultiLine`, `Test`,
  `Execute` and `Replace` (`$1` to `$99`, `$&`, `` $` ``, `$'`, `$$`), with
  VBScript's patterns: groups, `(?:`, `(?=`, `(?!`, `\1`, lazy counts, `\b`,
  `\d`, `\w`, `\s`, `\xHH`, `\uHHHH`. A pattern that is wrong is its error 5017
  to 5021. As there, a repeat inside a repeat (`(a+)+$`) can take very long on a
  text that does not match.

## JSON, XML, the web and sockets

VB6 programs took these from MSXML, WinHTTP and the Winsock control. In gxBasic
they are part of the language, on every system, and need nothing installed.

```vb
Dim o As Dictionary, item As Variant
Set o = JSON.Parse("{""name"": ""Ann"", ""tags"": [1, 2.5, null]}")
Debug.Print o("name")
For Each item In o("tags")
    Debug.Print TypeName(item)
Next
o("age") = 31
Debug.Print JSON.Stringify(o, 2)        ' indented by 2; without it, on one line
```

- **`JSON`** (VB6 had none): `Parse` gives a `Dictionary` for `{}` (its keys in
  their order), a `Collection` for `[]`, a String, a Long, LongLong or Double,
  a Boolean or Null. `Stringify` takes those, arrays and dates. A text that is wrong is an error that says where.

```vb
Dim doc As New DOMDocument, e As IXMLDOMElement
If Not doc.loadXML("<shop><item price='3'>tea</item></shop>") Then Debug.Print doc.parseError.reason
For Each e In doc.selectNodes("//item[@price < 5]")
    Debug.Print e.Text & ": " & e.getAttribute("price")
Next
Set e = doc.createElement("item")
e.setAttribute "price", 4
e.Text = "coffee"
doc.documentElement.appendChild e
doc.Save "shop.xml"
```

- **`DOMDocument`** (`DOMDocument60` and MSXML's other names too) and its nodes,
  `IXMLDOMNode`, `IXMLDOMElement`, `IXMLDOMNodeList` and the rest, with MSXML 6's
  members, results and error texts: `loadXML`, `Load` (a file, an http or https
  address, bytes), `Save`, `xml`, `create...`, `appendChild`, `insertBefore`,
  `selectNodes` and `selectSingleNode` with all of XPath 1.0 (`SelectionNamespaces`
  by `setProperty`), `parseError`. Files in UTF-8, UTF-16, the Windows, ISO and
  KOI8 sets are read and written.
- There are no DTDs (MSXML 6 refuses them as well: `ProhibitDTD`), schemas or
  XSLT, and a document is read at once: `async` is there, its events are not.

```vb
Dim http As New XMLHTTP
http.Open "GET", "https://example.org/data.json", False
http.setRequestHeader "Accept", "application/json"
http.send
If http.Status = 200 Then Set o = JSON.Parse(http.responseText)
```

- **`XMLHTTP`, `ServerXMLHTTP` and `WinHttpRequest`** are one class, with the
  members of all three. A request is made as `send` is called, and `send` ends
  with the answer: an `Open` for later (`True`) waits too, and there is no
  `onreadystatechange`. It follows redirects (never from https to http), keeps
  the cookies a server gives this object, and takes a user and password, or
  `SetCredentials`. `responseBody` is a Byte array, `responseXML` a
  `DOMDocument`. `SetTimeouts` is in milliseconds.
- For https a server's certificate is always checked, by Windows, and elsewhere
  by the system's OpenSSL with its certificates: there is no way to turn that
  off, and `Option(4)` is refused.

```vb
Private WithEvents ws As New Winsock

Private Sub Form_Load()
    ws.Connect "example.org", 7
End Sub

Private Sub ws_Connect()
    ws.SendData "hello"
End Sub

Private Sub ws_DataArrival(ByVal bytesTotal As Long)
    Dim s As String
    ws.GetData s                ' a String, a Byte array or a number: what the variable is
    Debug.Print s
End Sub
```

- **`Winsock`** (`Socket` is another name) is the control's object without a
  control: `WithEvents ws As New Winsock` in a form or a class, with `Connect`,
  `Listen`, `Accept`, `Bind`, `Close`, `SendData`, `GetData`, `PeekData`, `State`
  and the rest, TCP and UDP, and its events. They come while the window waits,
  and in a program without one as it calls `DoEvents`. There are no control
  arrays of them: a server keeps a class with a `WithEvents` each, in a
  Collection.
- `Listen` answers on every network the computer has, and Windows' firewall asks
  about it; after `ws.Bind 1001, "127.0.0.1"` only this computer can connect.
- **Text goes and comes as UTF-8** (VB6's as ANSI); a character that arrives in
  two halves waits for its other half. Send a Byte array for anything else.
- On the web, requests go the browser's way (the other site must allow the page's,
  by CORS), and there are no sockets. An Atari has no network here: both are an
  error that says so.

## Databases

VB6's `Database` and `Recordset` (DAO) are part of the language, on every system
but the Atari, and need nothing installed. What they open are **SQLite** files.

```vb
Dim db As Database, rs As Recordset
Set db = OpenDatabase("shop.db")            ' or CreateDatabase("shop.db", dbLangGeneral)
db.Execute "CREATE TABLE goods (id COUNTER PRIMARY KEY, name TEXT(40), price CURRENCY, since DATETIME)", dbFailOnError

Set rs = db.OpenRecordset("goods")
rs.AddNew
rs!name = "tea": rs!price = 3.5: rs!since = Date
rs.Update
rs.Close

Set rs = db.OpenRecordset("SELECT name, price FROM goods WHERE since > #1/1/2026# AND name LIKE 't*' ORDER BY price")
Do Until rs.EOF
    Debug.Print rs!name, rs!price
    rs.MoveNext
Loop
```

- **`DBEngine`**, **`Workspace`**, **`Database`**: `OpenDatabase`, `CreateDatabase`,
  `BeginTrans`, `CommitTrans`, `Rollback` (with or without `DBEngine.` in front),
  `Execute` with `RecordsAffected`, `OpenRecordset`, `TableDefs`, `QueryDefs`,
  `DBEngine.Errors`. `":memory:"` is a database that is in no file.
- **`Recordset`**: the moves, `BOF`, `EOF`, `RecordCount`, `AddNew`, `Edit`, `Update`,
  `CancelUpdate`, `Delete`, `FindFirst` and the other finds with `NoMatch`, `Seek`
  on a table's `Index`, `Bookmark`, `LastModified`, `Filter`, `Sort`, `Clone`,
  `GetRows`. `dbOpenTable`, `dbOpenDynaset`, `dbOpenSnapshot` and
  `dbOpenForwardOnly` are DAO's.
- **`Field`**: `rs!name`, `rs("name")` and `rs(0)` are its value; `Type`, `Size`,
  `Required`, `AppendChunk`, `GetChunk`. A picture or a file is a Byte array.
- **`TableDef`**, **`Index`**: tables made, changed and listed without SQL.
- **`QueryDef`**: a query with `Parameters`, which is the safe way for what a user
  types: `qd.Parameters("who") = Text1.Text`. One with a name is stored in the
  file, if it is a SELECT without parameters.
- **SQL is SQLite's, and Jet's ways work:** `#12/31/2026#`, `True` and `Yes`,
  `LIKE 'A*'` with `*`, `?`, `#` and `[a-z]`, `&`, `\`, `Mod`, `^`, `7 / 2` is 3.5, a
  date `+ 30`, `SELECT TOP 5`, `SELECT ... INTO`, `DELETE *`, `COUNTER`, `YESNO`,
  `CURRENCY`, `MEMO`, and the functions `IIf`, `Nz`, `Format`, `DateAdd`, `DateDiff`,
  `Year`, `Left`, `Mid`, `First`, `Last` and others. Texts compare without regard to
  case, as Jet's.
- **Errors** have DAO's numbers: 3022 the same key twice, 3021 no current record,
  3078 no such table, 3061 a parameter without a value...

What is different: an Access file (`.mdb`, `.accdb`) is not opened (error 3343):
export its tables, for example as CSV, and read them into a new one. A Recordset
of several tables is read only: change them with `Execute`. The rows are read
when it is opened (`Requery` reads them again). A sum of a CURRENCY column is a
Double. There is no ADO (`ADODB`).

### The Data control

A `Data` control shows a table's or a query's records in the form's other
controls, one record at a time. Its four buttons go to the first, the previous,
the next and the last.

1. Put a Data control on the form. Set its `DatabaseName` (a SQLite file) and its
   `RecordSource` (a table's name, or a `SELECT`).
2. Give each control that shows a field its `DataSource` (the Data control's name)
   and its `DataField` (the field's).

It opens as the form shows. What is changed in the controls is saved as the user
or the program goes to another record, and as the form closes.

```vb
Private Sub Form_Load()
    Data1.DatabaseName = App.Path & "/shop.db"
    Data1.RecordSource = "SELECT * FROM goods ORDER BY name"
    Data1.Refresh                       ' opens it now
End Sub

Private Sub cmdNew_Click()
    Data1.Recordset.AddNew              ' the controls are empty: the user fills them in
End Sub

Private Sub Data1_Validate(Action As Integer, Save As Integer)
    If txtName.DataChanged And txtName.Text = "" Then
        MsgBox "A name, please"
        Action = vbDataActionCancel     ' stay here
    End If
End Sub

Private Sub Data1_Reposition()
    Data1.Caption = "Record " & (Data1.Recordset.AbsolutePosition + 1)
End Sub
```

- **What can be bound:** Label, TextBox (one line, multiline, masked, rich text),
  CheckBox (a Null is grey), ComboBox and ListBox (the item with the field's
  text), DTPicker, PictureBox and Image (a picture file's bytes; one the program
  sets is saved as a BMP), and a string grid, which needs no `DataField` and
  shows all the records, read only.
- **`Recordset`** is the DAO one: move with it, find with it, `AddNew`, `Delete`, or
  give it another with `Set Data1.Recordset = rs`. The controls follow. `Database`,
  `EditMode`, `RecordsetType` (`vbRSTypeDynaset` ...), `ReadOnly`, `Options`,
  `BOFAction` and `EOFAction` (`vbAddNew`: Next after the last record begins a new
  one) are VB6's.
- **`UpdateRecord`** saves what the controls have, without `Validate`;
  **`UpdateControls`** puts the record's values back. A control's `DataChanged` says
  whether the user changed it.
- **Events:** `Validate` before the record is left, saved or deleted (`Action` says
  what is to be done, `Save = False` drops the changes), `Reposition` after it,
  `Error` when something the user did fails (`Response = vbDataErrContinue`: no
  message). What the program does wrong is an ordinary error.
- In VB6 a new Data control's `Recordset` is there once the form is loaded; here
  once it is shown, or after `Refresh`.
- `Exclusive`, `Connect`, `DefaultType` and `DefaultCursorType` are kept and do
  nothing. An empty text goes to a number's or a date's field as Null. There is
  no Data control on the Atari, which has no databases, and `Controls.Add` makes
  one only in a program where a form has one already.

## Printing

`Printer` is a page to draw on, as in VB6, with the form's drawing methods. A
program with a form has it (in one without, it is error 482):

```vb
Private Sub Command1_Click()
    Printer.FontName = "Arial"
    Printer.FontSize = 24
    Printer.Print "Invoice"
    Printer.FontSize = 11
    Printer.Line (1440, 1200)-(9000, 1200)         ' twips: 1440 an inch
    Printer.CurrentY = 1500
    Printer.Print "Coffee", Format$(12.5, "Currency")
    Printer.PaintPicture Image1.Picture, 7000, 200
    Printer.NewPage
    Printer.Print "Page"; Printer.Page
    Printer.EndDoc                                  ' now it is printed
End Sub
```

- `Print`, `Line`, `Circle`, `PSet`, `PaintPicture`, `CurrentX`, `CurrentY`, `TextWidth`,
  `TextHeight`, the fonts, colours, styles and scales are a form's; `ScaleMode` starts
  as `vbTwips`. A `Print` that does not fit under the last line begins a new page.
- `NewPage`, `EndDoc`, `KillDoc`, `Page`. What was not ended is printed as the program
  ends.
- `Orientation`, `PaperSize`, `Width`, `Height`, `Copies`, `ColorMode`, `Duplex`, `PaperBin`,
  `PrintQuality`, with VB6's constants (`vbPRORLandscape`, `vbPRPSA4` ...). They are set
  before the page is drawn on (error 396 after); one the printer has not is error 483.
- `Printers` has the system's printers: `For Each p In Printers`, `Printers(i)`,
  `Printers.Count`; `Set Printer = Printers(1)` chooses one. `DeviceName`, `DriverName`,
  `Port`.
- **PDF:** the last of the printers is `PDF file`, on every system. `Printer.FileName`
  (gxBasic's own) is where the file goes, with any other printer too; without it the
  user is asked.
- **The print dialog** is CommonDialog's `ShowPrinter`: `Copies`, `FromPage`, `ToPage`,
  `Min`, `Max`, `Orientation` and the `cdlPD` flags. What the user chooses is `Printer`'s
  from then on, unless `PrinterDefault` is False. On Windows it is Windows's own,
  elsewhere AESXCL's.
- `PrintForm` prints a form as the screen shows it. On the Atari there is none (error
  482), and its only printer is `PDF file`.

On Linux and the BSDs the printers are CUPS's (`lpstat` and `lp` are used).

## VB6's toolbox in gxBasic

The 20 controls of VB6's toolbox, and what gxBasic has for each (its own members;
Left, Move, Font, Tag, ToolTipText and the others above are every control's):

| VB6 control | gxBasic | What there is |
| --- | --- | --- |
| PictureBox | Picture box | All of "Drawing" above, Picture, Image, AutoSize, Paint, Click, DblClick, MouseDown/Move/Up, KeyDown/Up. Holding other controls: a panel (the importer makes one). No hDC |
| Label | Label | Caption, Click |
| TextBox | Edit box (one line or multiline) | Text, Locked, SelStart, SelLength, SelText, MaxLength, PasswordChar, Alignment, Change, KeyPress, GotFocus, LostFocus |
| Frame | Group box | Caption; holds controls |
| CommandButton | Button | Caption, Value, Click |
| CheckBox | Check box, three-state check box | Caption, Value, Click |
| OptionButton | Radio button | Caption, Value, Click |
| ComboBox | Combo box; popup for Style 2 | AddItem, RemoveItem, Clear, List, ListCount, ListIndex, ItemData, NewIndex, Sorted, Text, SelStart, SelLength, SelText, Click, Change |
| ListBox | List box (check boxes, multiple selection) | The same, Selected, SelCount, TopIndex, MultiSelect, and DblClick |
| HScrollBar, VScrollBar | Scroll bar | Value, Min, Max, SmallChange, LargeChange, Change, Scroll |
| Timer | Timer | Interval, Enabled, Timer |
| DriveListBox | Drive list | Drive, List, ListCount, ListIndex, Refresh, Change |
| DirListBox | Folder list | Path, List (full paths, -1 and below the folders up), ListCount, ListIndex, Refresh, Click, Change |
| FileListBox | File list | Path, Pattern, FileName, List, ListCount, ListIndex, Selected, Hidden, System, Refresh, Click, DblClick, PathChange, PatternChange; no Archive, Normal or ReadOnly filters |
| Shape | Shape | Shape, BorderColor, BorderWidth, BorderStyle, FillColor, FillStyle, BackColor, BackStyle (the patterns are solid) |
| Line | Line | X1, Y1, X2, Y2, BorderColor, BorderWidth, BorderStyle; no DrawMode. Drawn over the controls before it, buttons too (VB6 keeps it behind them) |
| Image | Image | Picture, Stretch, Click |
| Data | Data control | "The Data control" above: DatabaseName, RecordSource, Recordset, Refresh, UpdateRecord, UpdateControls, Validate, Reposition, Error; DataSource, DataField and DataChanged of the controls bound to it |
| UserControl (`.ctl`) | User control | "User controls" above: ControlClass, Props, and what its `.ctl` makes public |
| OLE | (none) | COM, never |

What gxBasic has beyond VB6's toolbox: the up-down, progress bar and slider
(VB6 had them as OCX controls), the text view, the web view (VB6's WebBrowser
control: `Navigate`), the menu bar in the designer, and `CommonDialog` as an
object; the table view and the page control, VB6's ListView and TabStrip (also
OCX controls), with the members above.

## Calling DLLs

`Declare` works as in VB6, `PtrSafe` and `LongPtr` included:

```vb
Private Declare PtrSafe Function GetTickCount Lib "kernel32" () As Long
Private Declare Sub CopyMemory Lib "kernel32" Alias "RtlMoveMemory" (dst As Any, src As Any, ByVal n As LongPtr)
```

- A `ByVal String` goes as ANSI bytes and comes back changed, as in VB6.
- `As Any` takes a variable's address, or its value with `ByVal` in the call.
  A String goes to `As Any` with `ByVal`. `ByVal 0&` sends NULL.
- Types go as C lays them out: a `String * n` member as n ANSI bytes, a String
  member as ANSI bytes' address, fixed arrays inside the record, LongPtr
  pointer-sized. They come back after the call. `LenB(t)` is the size the DLL
  sees, the right value for `cbSize` fields.
- `AddressOf Proc` gives a procedure of a module to a DLL that calls back
  (EnumWindows, SetTimer, window procedures). Keep the address in a LongPtr.
- `Err.LastDllError` has the DLL's error.
- For a Linux target `Lib` names a shared library: `Lib "libc.so.6"`, or a name
  without `.so`, which gets it. Strings go as their UTF-8 bytes (Linux's code
  page), and `Err.LastDllError` is `errno`. Use `#If Linux` around such
  declarations when the program builds for Windows too.

## Where gxBasic differs from VB6

- **Strings are UTF-8**, and files are UTF-8. `StrPtr` is not there (there is
  no UTF-16 to point at). `StrConv(bytes, vbUnicode)` turns ANSI bytes into a
  String and `StrConv(s, vbFromUnicode)` a String into them; the other
  conversions change case. `LenB` of a String is still twice its length, and
  `LeftB`, `MidB`, `AscB`, `InStrB` and the others count bytes as VB6's strings
  have them, two to a character. Bytes that make half a character are kept as
  `ChrB` gives them.
- **No COM:** no OCX controls, `CreateObject`, `GetObject` or type libraries.
  The importer leaves them out and says so (`Dictionary`, `FileSystemObject`,
  `RegExp`, `DOMDocument`, `XMLHTTP`, `Winsock` and DAO's `Database` need none of
  it: write `New` for `CreateObject`). `CallByName` calls the program's own
  classes, forms and controls.
- **Decimal** (`CDec`) adds, subtracts, multiplies, divides and compares with
  VB6's 28 digits; `Format`, `Round`, `Int` and the other functions of numbers
  take it as a Double.
- **`InputBox`'s place** (xpos, ypos) is in pixels. The help file and context of
  `MsgBox` and `InputBox` are taken and not used: there is no Help button.
- **`Date =` and `Time =`** set the system's clock, which needs the right to:
  error 70 without it (Windows asks for an administrator).
- **The locale:** gxBasic follows the system's locale, as VB6 did (CStr,
  Format, CDbl, CDate...); `Str`, `Val` and the file statements do not.
- **`Len` of a Type** is the size of its record in a file (no padding, a
  String member 4); `LenB` is the size a DLL gets.
- **`String * n` in a file** is n bytes of its UTF-8, cut at a character or
  filled with spaces.
- **Places and sizes are in pixels**, not twips (but Screen's `TwipsPerPixelX`
  and `TwipsPerPixelY`): a VB6 program that moves its controls divides by them,
  or says `ScaleMode = vbTwips` in `Form_Load`, for what is on the form (the
  form's own place and size are pixels always).
- **Drawing is in pixels and always kept:** a form's and a picture box's
  `ScaleMode` starts as vbPixels, not vbTwips, what is drawn stays whatever
  `AutoRedraw` says (Paint's drawing is what is not kept), and a Picture's
  `Width` and `Height` are pixels, not HiMetric. Setting `BackColor` does not
  wipe what was drawn: `Cls` does.
- **A printed text** in a PDF is drawn, not written: it cannot be searched or copied.
  `Printer.hDC` and `Zoom` other than 100 are not there.

## On Linux

A project whose target is Linux (x64, x86, ARM64, ARM or RISC-V 64-bit) builds
the same program for Linux, its windows on X11 (Wayland desktops run it through
XWayland): Debian 12, Ubuntu 24.04, Raspberry Pi OS 12 or newer; for RISC-V
Debian 13 or newer. FreeBSD and NetBSD are the same, with `#If FreeBSD`,
`#If NetBSD` and `#If Unix`. Run (F9) and Debug take it to the Linux machine you choose in
Project > Linux machine (ssh with a key): it is copied there, its windows
show on that machine's screen, what it prints comes to Messages, and
breakpoints, stepping and locals work as on Windows. What it does there,
where Windows and Linux differ:

- **`#If Linux`** is True and `Win32` False, for what only one of them has.
- **Paths:** a `\` in a file path is `/`, so `Environ("TEMP") & "\data.txt"`
  works on both; paths the program gets back (`CurDir`, `Dir1.Path`,
  `App.Path`) have `/`. `Environ` gives Linux's own for Windows' names:
  `TEMP` and `TMP` (TMPDIR or `/tmp`), `USERPROFILE` (HOME), `USERNAME`,
  `COMPUTERNAME`, `APPDATA` (`~/.config`), `LOCALAPPDATA` (`~/.local/share`).
- **Files and folders:** a hidden file is one whose name starts with `.`; there
  are no system files. `Dir("*.*")` lists every file. A drive list lists `/`
  and the file systems mounted under `/media`, `/run/media` and `/mnt`; a
  folder list starts at `/`.
- **Dialogs:** `MsgBox` and `InputBox` are AESXCL's own windows. The
  CommonDialog's `ShowOpen` and `ShowSave` are the desktop's file chooser when it
  has one for all programs (xdg-desktop-portal: GNOME, KDE...), else the AES's
  file selector; `ShowColor` and `ShowFont` are the AES's. In a program without
  forms `MsgBox` writes to the console.
- **App, Clipboard, Screen:** `App.Path` and `App.EXEName` come from the
  program's file (no extension), `App.PrevInstance` from a lock in
  XDG_RUNTIME_DIR. The Clipboard and the Screen are the desktop's (X11's); a
  program with no forms has neither.
- **`Shell(command)`** runs the command with `/bin/sh`; the window style is
  the window manager's to choose.
- **`Declare`** loads a shared library: `Lib "libc.so.6"`, or a name without
  `.so`, which gets it. Strings go as their UTF-8 bytes, `Err.LastDllError` is
  `errno`, and every function is called the C library's way (Linux has no
  stdcall; `CDecl` changes nothing).
- **The locale** is glibc's (LANG): its separators, currency and date and time
  formats, which can differ from Windows' for the same language (el_GR writes
  `05/01/2026` and `1.234,50€`).
- **System colours** (`vbButtonFace` ...) are a light theme's.

## On the web

A project whose target is Web (WebAssembly) builds the program as a web page:
`build\web-<config>\<name>.html` with its `.js` and `.wasm`. Run (F9) serves
it on this computer and opens it in your browser; what it prints comes to
Messages, and the run ends when the program does (or with Stop). The first
form fills the page; other forms float over it. A program without forms gets
a page that shows what it prints, like a console. To put the program on a web
server, copy the three files: the server must send the headers
`Cross-Origin-Opener-Policy: same-origin` and
`Cross-Origin-Embedder-Policy: require-corp` (the page uses threads), and the
page cannot be opened as a file. Debugging is the browser's (F12 there). What
the program does there, where it differs:

- **`#If Web`** is True and `Win32` False.
- **Files:** the program's files are the browser's, in memory, and go when the
  page does. `App.Path` is `/`; `/tmp` is there for `Environ("TEMP")`. Paths
  have `/`, as on Linux; a drive list lists `/` alone.
- **Dialogs:** `MsgBox` is a window with VB6's buttons; over another modal
  window it is the browser's own question. `InputBox` is a window too. In a
  program without forms they are the browser's `alert`, `confirm` and
  `prompt`. The CommonDialog's `ShowOpen`, `ShowSave`, `ShowColor` and
  `ShowFont` are cancelled: a page cannot browse the computer's files.
- **Printing:** `Printers` has "Browser", which opens the browser's own print
  window with the finished pages, and "PDF file", a file in memory.
- **One modal window at a time:** a modal form, `MsgBox` or `InputBox` opened
  from another waits in the browser's way (the second `MsgBox` becomes the
  browser's question; a second modal form shows without waiting).
- **App, Clipboard, Screen:** `App.EXEName` is the page's name. The Clipboard
  is the page's own; `SetText` also gives the text to the system's clipboard
  when the browser allows it. The Screen is the browser's.
- **`Shell`** has no programs to run (error 53), and **`Declare`** finds no
  library. `Beep` is a short tone.
- **The locale** is the browser's language: its separators, its region's
  currency, its date and time formats and month names (Greek writes the time
  `2:30:15 μ.μ.`).

## On GemX

A project whose target is GemX (PC, x86-64) builds the program for GemX on a
PC: `build\gemx-x64-<config>\<name>`, a GEM program whose forms are AESXCL's,
drawn by GEM's AES. Run (F9) takes it to the GemX
machine you choose in Project > GemX machine: GemX's SSH server, with your key
in the person's `~/.ssh/authorized_keys`. The program is copied there with
scp, to a folder below the person's home, and its windows show on GEM's
screen; what it prints comes to Messages, and Stop ends it. For GemX in QEMU
on this PC (GemX.bat), the host is 127.0.0.1, the port 2240 and the person
`gate`. Debugging there is not available yet: Debug runs the program without
the debugger. What it does there, where it differs from Windows:

- **`#If GemX`** is True, and `#If Linux` too; `Win32` is False.
- **Paths** are Linux's (VB6's `\` is taken as `/`), and so is `Environ`
  (`TEMP` is `/tmp`, `USERPROFILE` the home ...). GemX's file names are
  case-insensitive: `Dir` matches them in any case. A drive list lists the
  mounted file systems.
- **Dialogs:** `MsgBox` and `InputBox` are windows with VB6's buttons; in a
  program without forms `MsgBox` writes to the console. The CommonDialog's
  `ShowOpen` and `ShowSave` are GEM's file selector (one file, the filter's
  first pattern), `ShowColor` its colour selector and `ShowFont` its font
  selector.
- **Printing:** the printers are those of GemX's VDI.
- **App, Clipboard, Screen:** `App.Path` and `App.EXEName` come from the
  program's file. The Clipboard is GEM's scrap, `SCRAP.TXT` in the AES's
  scrap folder (`~/.local/share/gemx/clipboard`). The Screen is the AES's
  desktop. `MousePointer` takes GEM's nearest mouse form.
- **`Shell(command)`** runs the command with `/bin/sh`. `Beep` is the Atari's
  bell.
- **`Declare`** loads libraries as on Linux, but GemX's C library is musl's
  (`libc.so`, not glibc's `libc.so.6`); it has not been tried on GemX yet.
- **The locale** is LANG's, as the Desktop's Settings set it: the region's
  separators and currency as Settings lists them, the date's order and the 12
  or 24 hours as GemX keeps them (Greek writes `31/10/2026 14:30:15`), and
  the month and day names in English or Greek.

## Importing a VB6 project

**File > Import VB6 project** (or `vbimport` from the command line) reads a
`.vbp` and writes a gxBasic project next to it, in a `gxbasic` folder:

- each `.frm` becomes a `.xfm` (its controls where VB6 had them, twips as
  pixels) and a `.frm` with its code;
- modules and classes are copied as they are;
- menus, timers, control arrays, CommonDialogs and Winsocks (as objects of the
  form's code) come over, and PictureBoxes,
  Images, Shapes, DriveListBoxes, DirListBoxes and FileListBoxes with their
  colours, Shape, Stretch and Pattern (a PictureBox that holds controls becomes
  a layout);
- an MDI form and its children stay that, with the PictureBoxes along its edges
  and the menu with the list of the children;
- a user control's `.ctl` becomes a `.ctl` with its code and a `.xfm`, and its
  controls on the forms keep the properties VB6 wrote (but a font or a picture);
- a form's BorderStyle, StartUpPosition, WindowState, KeyPreview and BackColor,
  a list's Sorted, a text box's MaxLength and PasswordChar, and hidden menus
  (for PopupMenu) stay as they were;
- what cannot (OCX controls, `.frx` lists and pictures, references) is left
  out with a note: give a picture again in the designer (the Picture row's
  "..." button).

```
vbimport -o converted MyApp.vbp
```

## The command line

```
gxbasic.cmd [options] *.bas *.frm *.cls *.ctl   a program (the SDK's bin\; doc\sdk.md)
gxbasic -o out *.bas *.frm *.cls *.ctl    only its C (the compiler itself)
vbimport -o dir project.vbp               a VB6 project to a gxBasic one
```

## Debugging

**Debug > Toggle breakpoint** on a line of BASIC, then **Project > Run**: the
program stops there and the Locals show the procedure's variables by their
BASIC names and types: `name As String = "Ann"`, `ok As Boolean = True`,
`price As Currency = 12.5`, `when As Date = #11/1/2026 1:05:00 PM#`. Members of
Types, objects and arrays open under them. Step over, step in and continue are
on the Debug menu.
