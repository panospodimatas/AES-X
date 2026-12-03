# A4: the C++ layer (2026-12-03)

A C++Builder project builds and runs on AESXCL as it is, through the SDK's `aesxcl-c++`. The demo is
`aesxcl/demo/cpp`: `Project1.cpp`, and `Unit1.cpp`, `Unit1.h` and `Unit1.dfm`, written as C++Builder writes them. It
uses:
- a main menu and a page control with a memo, a radio group and an up-down tied to an edit;
- a list box, a combo box, a panel and a status bar with panels;
- handlers bound from the form file;
- a component made in code with a lambda for its click.

## What it is made of

| Part | What |
|------|------|
| `aesxcl/aesxcl.hpp` | The base, written by hand. `String` (UTF-8, C++Builder's calls, indexed from 1), `Set<>`, the VCL's enums and colours, `TObject`, `TComponent`, `TControl`, `TWinControl`, `TGraphicControl`, `TForm`, `TStrings`, part objects (`Font`, `Pen`, `Brush`...), `TApplication`/`Application`, `ShowMessage`, `MessageDlg`, `InputQuery` |
| `aesxcl/aesxcl_comp.hpp` | One class per component of NappBuilder's table (62), written at each build by `aesxcl/tools/axgen.c` from the descriptors (C++Builder's `ncompgen -cpp`). Each member is a property (`__declspec(property)`), an indexed property (`Cells[c][r]`), a part (`Pen->Color`), a list (`Items->Add`) or a method, reached through `ax_member_get`/`set`/`call`. The table's enumerations become C++Builder's (`stCircle`, `dowMonday`, `dtkTime`), and the common VCL members the table leaves out are added (`Lines`, `MaxLength`, `ModalResult`, `State`...). It ends with the factory that makes each loaded control's object |
| `aesxcl/cpp/ax_vcl.cpp` | The run time: each control's object (a registry, told by the core when a control is freed: `ax_on_free`), members by name, event trampolines, `TStrings` on the list calls, form loading, the application |
| `aesxcl/vcl.h` | C++Builder's include: `windows.h`, `aesxcl.hpp`, `USEFORM` |
| `aesxcl/ax_xfm.c` | Forms from Delphi's text form format (AESBuilder's `.xfm`, Delphi's and C++Builder's `.dfm`) at run time, for C too: `ax_form_load_xfm`, `ax_form_load_xfm_table` (handlers from a table), `ax_on_event` |
| `aesxcl/form/xfm.c` | AESBuilder's parser (from its main, 953b6c5) |

## The form file at run time

`TForm::LoadForm(this, "Unit1.dfm")` does the following:
1. Reads the file.
2. Makes each object by its class name.
3. Sets each property by its name: lists such as `Items.Strings` first, then the rest, then references to other components (`Menu`, `FocusControl`, `Associate`, `PopupMenu`, `Images`, `Action`, `ActivePage`) once all of them exist.
4. Reads collections item by item: a status bar's `Panels`, a list view's `Columns`, a header's `Sections`.
5. Makes each control's C++ object of its class.
6. Sets the form's fields by name and binds each `OnClick = Button1Click` to the form's member function of that name.
7. Fires `OnCreate`.

The form class says what C++Builder's RTTI would say, in one line that AESBuilder writes:

```cpp
AX_PUBLISHED(TForm1, AX_FIELD(Button1) AX_FIELD(Edit1) AX_HANDLER(Button1Click) AX_HANDLER(FormClose))
```

A handler's signature picks its event kind: `TNotifyEvent`, `TKeyPressEvent`, `TKeyEvent`, `TMouseEvent`,
`TCloseEvent` or `TCloseQueryEvent`. Designer-only properties are ignored (`PixelsPerInch`, `TextHeight`, the
`Explicit*` ones, a non-visual component's `Left`/`Top`). Anything the loader cannot set is listed by
`ax_xfm_skipped`. In the demo that is only the image's `Picture.Data` (binary picture data: A6).

## The common VCL members, by name

A form file sets more than the descriptor table describes, so the member layer (`ax_desc.c`) now also has these:
- `Align` and `Anchors`;
- `Default`, `Cancel` and `ModalResult`;
- a form's `Position`, `BorderStyle`, `KeyPreview`, `ClientWidth` and `ClientHeight`;
- `BevelOuter`, `ScrollBars`, `Style`, `Sorted`, `ItemHeight`, `Kind`, `State`, `AllowGrayed`, `Orientation`;
- the range members, the tool and speed buttons' members, the list view's style members;
- `ShortCut` (Delphi's number or text), `PasswordChar`, `MaxLength`, a grid's `Options` and a memo's `Lines`.

An enumeration takes C++Builder's word as well as its own: `alClient`, `csDropDownList`, `poScreenCenter`. Gaining
these is also what gxPascal and gxBasic needed.

## In the core

- `ax_set_parent`: `Parent`. A control moves, with its children, to another container or form.
- `ax_set_name`: `Name`.
- `ax_on_free`: the core tells the C++ layer each control it frees.
- `ax_begin_update` now keeps the union of the held paints.

## Tests

`cpp-form` (in `spike/test.ps1`) drives the C++Builder demo:
1. The form is made from its file.
2. Greet once.
3. Tick "Upper case" and greet again.
4. Clear the log with the button made in code.
5. Close.

It checks each handler's output: `Sender`'s name, `TStrings` counts, `String`'s calls and the close event. The SDK's
`aesxcl-c++` builds the same project from a plain folder. All 27 checks pass.

## Not yet

- C++Builder's closure syntax `Button1->OnClick = Button1Click;` is not standard C++. In code an event takes a
  lambda (or any callable), and handlers in a form file are bound by name.
- `TTreeView.Selected`, `TColorBox.Selected` and other members that C++Builder types as objects (`TTreeNode*`,
  `TColor`) are what the descriptors have: numbers and strings.
- Exceptions: `Exception` exists, but the library throws none, since it reports failures in its results.
- The designer's part of A4 (writing the form class, its `AX_PUBLISHED` line and its handler stubs) is AESBuilder's.
