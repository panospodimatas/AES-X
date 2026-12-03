# A3: NappBuilder's descriptors on AESXCL (2026-12-03)

A3's last "done when" was "`ncdesc.c`'s whole table runs". The table is NappBuilder's one description of the
components: their Delphi, VB6 and `.nform` names, design properties, run-time members, methods and events. It is
now in this repository (`aesxcl/ncomp/ncdesc.c`, `ncomp.h`, unchanged) and AESXCL runs it:

```c
AxControl *ax_create_component(const char *class_name, AxControl *parent, const char *name);
const char *ax_class_name(const AxControl *c);
int ax_member_get(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out);
int ax_member_set(AxControl *c, const char *name, const AxValue *args, int nargs, const AxValue *value);
int ax_member_call(AxControl *c, const char *name, const AxValue *args, int nargs, AxValue *out);
```

A class is named the Delphi way (`TButton`), the VB6 way (`CommandButton`) or by its `.nform` word (`button`). A
member is named either way (`ItemIndex` or `ListIndex`; `Cells(c, r)` or `Cell(c, r)`); with arguments, the one
that takes them (VB6's `List` is the items, `List(i)` one of them). Values are `AxValue`s: text, Boolean,
integer, real. Colours are TColor integers (`0x00BBGGRR`, as Delphi and VB6 have them) or `"#RRGGBB"`; lists
are lines; an enumeration is its index or a word (the table's, or Delphi's: `taCenter`, `stCircle`).

This is what gxPascal and gxBasic (NappPascal and NappBasic carried over) will call in A5, in place of
NAppGUI's `nctl_get`/`nctl_set`/`nctl_call`.

## The classes AESXCL did not have

Built from AESXCL's own components (`AxControl.variant`, in `ax_desc.c`):

| Class | Made of |
|-------|---------|
| `TDropDownList` | a combo box, `csDropDownList` |
| `TCheckBox3` | a check box with `AllowGrayed` |
| `TMaskEdit` | an edit field; `EditMask` sets its length, `ClipText` and `IsComplete` read it (typing is not filtered by the mask yet) |
| `TRichEdit` | a memo: `SelText`, `Append`, `Select` work; its styles (`SelAttributes`) are kept for A6 |
| `TStaticText` | a sunken panel, its caption on the left |
| `THLine`, `TVLine` | a bevel's line; `Length` is its width or height |
| `TWebBrowser` | a sunken panel naming its URL (a web view is A6) |
| `TLayout`, `TScrollBox` | panels |
| `TPictureBox` | a paint box that keeps what is drawn on it: VB6's `Cls`, `PSet`, `Line`, `Circle`, `Print`, `CurrentX`/`Y`, `FillColor`/`FillStyle`, `DrawWidth`, its picture and back colour; then its `OnPaint` |
| `TShape` | a new self-drawn kind, `AX_SHAPE`: rectangle, square, oval, circle and the round ones; pen, brush, back colour |
| `TRadioGroup` | a group box and a radio button for each item; `ItemIndex`, its `OnClick` |
| `TLabeledEdit` | an edit field and its label above it (`EditLabel.Caption`), moved and freed with it |
| `TValueListEditor` | a two-column string grid (Key, Value) that edits: `Strings`, `Keys(i)`, `Values(key)`, `SetValue`, `InsertRow` |
| `TDriveComboBox`, `TDirectoryListBox`, `TFileListBox` | a combo box and list boxes filled from the file system (`ax_fs.c`: Windows's wide calls, POSIX elsewhere); a folder list opens a folder on a double click |
| `TSelectDirectoryDialog` | an open dialog choosing a folder: Windows's own (`IFileOpenDialog`, `FOS_PICKFOLDERS`) |

A `TMenuItem` made on a form goes to the form's menu bar (a `TMainMenu` is made for it when there is none), as a
`.nform`'s items do.

## Kept members

A member the table has that nothing shows yet is kept: set, it is stored; read, it comes back as set; the calls
return `AX_MEMBER_KEPT` so a program, and the report below, can tell. They are A6's: hints (`Hint`,
`ToolTipText`), fonts (`Font.Size`, `Font.Bold`, `Font.Italic`), a panel's or tool bar's `Color`, an edit's
`TextHint`, `Alignment` and `MultiLine`, `WordWrap`, a rich edit's styles, a draw grid's `OnDrawCell` canvas
(`DrawCol`, `FillCell`, `TextOut`...), a colour box's `Style`, a web browser's page.

## The runner and its report

`aesxcl/demo/desc.c` makes every component of the table on one form by its class name, sets each member to a
sample value and reads it back, reads the read-only ones and calls each method, then prints a line per component
and the totals. The test `descriptors` (in `spike/test.ps1`) checks the totals:

```
total: 62 components (0 not made), 675 members: ok 592, kept 76, missing 0, bad 0, readonly 0, differs 0,
interactive 7, skipped 0
```

- **ok 592**: done, and what was set reads back the same.
- **kept 76**: as above.
- **interactive 7**: `Execute` of the open, save, folder, colour and font dialogs and a pop-up menu's `Popup` and
  `PopupAtCursor` wait for the user, so the runner does not call them (the `dates-dialogs` test runs the dialogs).
- **missing 0, bad 0, readonly 0, differs 0.**

## Made along the way

- **`ax_begin_update`, `ax_end_update`** (public): a form's painting held while a program changes many things,
  and done once at the end (the VCL's `WM_SETREDRAW`). AESXCL paints changes at once, so the runner's thousand
  changes took 38 seconds; held, 5.
- **A memo's selection**: `ax_set_sel_start`, `ax_sel_text`, `ax_set_sel_text` and the clipboard calls work on a
  memo as on an edit field.
- **An image list remembers each picture's file** (`FileNames`).
- **Internal accessors** for the member layer: a grid's fixed cells and default sizes, a header's sections cleared,
  a status bar's simple text, the control a splitter resizes.
- `-lshell32` joins the SDK's link line (`aesxcl-cc.cmd`) for the folder dialog.

## Not yet

- A mask edit does not filter typing by its mask.
- `TFileListBox` has no `OnPathChange` of AESXCL's own; `TDirectoryListBox` fires `OnChange`.
- The folder dialog is built but only the runner's members test it, not a user's choice.
- Fixed after this step: a container did not clip its children (AESBuilder's designer met the same). Now an
  object's children are drawn within its box and a self-drawn control within its own. A month calendar too small
  for its rows still lays them over each other, inside its box.
