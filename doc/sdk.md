# The AESXCL SDK (Windows, A2)

AESXCL programs are written in any editor and built from the command line. AESBuilder, an IDE like
NappBuilder, comes later on the same SDK.

## What is in it

`spike\build.ps1` makes it in `spike\out\sdk\`:

| Folder | What |
|--------|------|
| `include\` | `aesxcl.h` (the components); `aesxcl.hpp`, `aesxcl_comp.hpp`, `vcl.h` (C++, C++Builder's classes); `aes.h`, `vdi.h`, `aesx_edit.h` (plain AES programs) |
| `lib\` | `libaesxcl.a`: the VDI (on GDI), the AES, the Windows shell and AESXCL |
| `bin\` | `aesxcl-cc.cmd`: clang with the SDK's folders, the system libraries and a static link; `aesxcl-c++.cmd`: the same for C++ |
| `fonts\` | `UNIFONT.OTF`, the AES's glyph font; `aesxcl-cc` puts it beside each program |

## Building a program

```
aesxcl-cc hello.c -O1 -o hello.exe
```

`aesxcl-cc` passes its arguments to clang (llvm-mingw) and adds the include and library folders,
`-laesxcl`, the Windows libraries (gdi32, user32, comdlg32, uxtheme, dwmapi) and `-static`. The program
needs only Windows's own DLLs. llvm-mingw's folder is the one the SDK was built with, or
`AESXCL_LLVM` when set.

Programs are Windows programs (`-mwindows`: no console window opens with them); `-mconsole` after it makes a
console program.

## C++: C++Builder's classes (A4)

```
aesxcl-c++ Project1.cpp Unit1.cpp -o Project1.exe
```

`aesxcl-c++` is clang++ with C++17 and `-fdeclspec` (C++Builder's properties as `__declspec(property)`). A
C++Builder project builds as it is: `#include <vcl.h>`, `__fastcall`, `__published:`, `__classid`, `_tWinMain`,
`Application->CreateForm`, `Button1->Caption = "OK"`, `ListBox1->Items->Add("x")`, `StringGrid1->Cells[c][r]`,
`String` and its calls (`Trim`, `UpperCase`, `IntToStr`...), `ShowMessage`, `MessageDlg`. Two lines differ from
C++Builder's, written by AESBuilder (C++Builder's RTTI does them): the form class names its components and handlers,
and its constructor loads its form file (put the `.dfm` or `.xfm` beside the program):

```cpp
class TForm1 : public TForm {
__published:
    TButton *Button1;
    void __fastcall Button1Click(TObject *Sender);
public:
    __fastcall TForm1(TComponent *Owner);
    AX_PUBLISHED(TForm1, AX_FIELD(Button1) AX_HANDLER(Button1Click))
};
__fastcall TForm1::TForm1(TComponent *Owner) : TForm(Owner) { LoadForm(this, "Unit1.dfm"); }
```

In code, an event takes any callable: `Button1->OnClick = [this](TObject *Sender) { ... };`. See
`aesxcl\demo\cpp` and `doc\a4-report.md`.

## A program

```c
#include "aesxcl.h"

static AxControl *Form1, *Button1;

static void Button1Click(AxControl *Sender, void *data)
{
    ax_set_caption(Form1, "Clicked");
}

int main(int argc, char **argv)
{
    ax_init(argc, argv);
    Form1 = ax_create(AX_FORM, NULL, "Form1");
    ax_set_caption(Form1, "Hello");
    ax_set_client_size(Form1, 300, 120);
    ax_set_form_position(Form1, AX_POSCREENCENTER);
    Button1 = ax_create(AX_BUTTON, Form1, "Button1");
    ax_set_caption(Button1, "&Click me");
    ax_set_bounds(Button1, 100, 45, 100, 28);
    ax_on_click(Button1, Button1Click, NULL);
    ax_run();
    ax_done();
    return 0;
}
```

The names are the VCL's: `ax_set_caption` is `Caption`, `AX_ALCLIENT` is `alClient`,
`ax_on_click` is `OnClick`. `aesxcl\demo\form1.c` is a larger form (labels, edit fields, a password
field, a group of radio buttons, check boxes, a panel, anchored buttons, a modal form).

## A code editor: TCodeEdit (B1, for AESBuilder)

`axcode.h` adds `AX_CODEEDIT`, a source-code editor as Delphi's `TSynEdit`: Scintilla, with Lexilla's
colouring for C, C++, Pascal, Basic and `.dfm` forms, line numbers, margin marks, find and replace, and the
system's colours and fixed-pitch font. On Windows it is Scintilla's own Win32 window inside the AES window
(kept at its control's place by AESXCL); on GemX, Linux and the BSDs it will be GemX's Scintilla on cairo, on
macOS Scintilla's Cocoa view. The keys are Scintilla's, except the ones the AES should have: a menu's
shortcut (Ctrl and a key Scintilla does not edit with, Alt and a letter), F-keys, Escape.

```c
#include "axcode.h"

Code1 = ax_create(AX_CODEEDIT, Form1, "Code1");
ax_set_align(Code1, AX_ALCLIENT);
ax_code_load_file(Code1, "main.c");             /* the language from the extension */
ax_on_change(Code1, CodeChange, NULL);
ax_on_status_change(Code1, CodeStatus, NULL);   /* the caret, the selection, the modified state */
```

Only a program that includes `axcode.h` links Scintilla and Lexilla (about 5 MB, all of Lexilla's lexers
for now); `aesxcl-cc` names them, so nothing else changes. `aesxcl\demo\code.c` is the example.
## Geany

Build > Set Build Commands:

| Command | Value |
|---------|-------|
| Build | `aesxcl-cc "%f" -O1 -o "%e.exe"` |
| Execute | `"%d\%e.exe"` |

with the SDK's `bin` folder on `PATH` (or `aesxcl-cc`'s full path in the command).
