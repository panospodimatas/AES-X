# The AESXCL SDK (Windows, A2; Basic and Pascal A5)

AESXCL programs are written in any editor and built from the command line. AESBuilder, an IDE like
NappBuilder, comes later on the same SDK.

## What is in it

`spike\build.ps1` makes it in `spike\out\sdk\`:

| Folder | What |
|--------|------|
| `include\` | `aesxcl.h` (the components); `aesxcl.hpp`, `aesxcl_comp.hpp`, `vcl.h` (C++, C++Builder's classes); `aes.h`, `vdi.h`, `aesx_edit.h` (plain AES programs); `gxrt\`, `nprt\`, `osapp\`, `ncomp\`, `graphics.h` (what gxBasic's and gxPascal's C includes; `graphics.h` the BGI for C) |
| `lib\` | `libaesxcl.a`: the VDI (on GDI), the AES, the Windows shell and AESXCL; `libgxrt.a`, `libnprt.a`, `libbgi.a` (gxBasic's and gxPascal's run times, the BGI), `libgx.a`, `libgxbasic.a`, `libgxpgui.a` (their forms on AESXCL) |
| `bin\` | `aesxcl-cc.cmd`: clang with the SDK's folders, the system libraries and a static link; `aesxcl-c++.cmd`: the same for C++; `gxbasic.cmd`, `gxpascal.cmd`: Basic and Pascal programs; the compilers `gxbasic.exe`, `gxpascal.exe` and the importers `vbimport.exe` (VB6), `dfmimport.exe` (Delphi), `chimport.exe` (C headers as Pascal units) |
| `pascal\` | `rtl\`: gxPascal's units (System, SysUtils, Classes, Forms, StdCtrls ...); `fpc\`: Free Pascal's Objects and Free Vision (Turbo Pascal's world) |
| `fonts\` | `UNIFONT.OTF`, the AES's glyph font; the commands put it beside each program with forms |

`gx\build.ps1` adds the compilers' part (after `lang\build.ps1`); `gx\sdktest.ps1` tests the commands.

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

## Basic and Pascal: gxbasic, gxpascal (A5)

```
gxpascal [options] program.dpr [C files, objects, libraries] [-o program.exe]
gxbasic  [options] module.bas form.frm class.cls ... [C files, objects, libraries] [-o program.exe]
```

Each runs its compiler into a folder of C (`gen\<name>` beside the program, or `-gen dir`), then clang over it
with the SDK's libraries: one `.exe` that needs only Windows's DLLs. A program with forms gets
`fonts\UNIFONT.OTF` beside it. Messages are `file:line:col: error: ...` (the `.pas`, `.frm` or `.xfm` line), and
the exit code is 1 when something is wrong.

| Option | |
|--------|--|
| `-o file.exe` | the program (default: `<name>.exe` beside the program, or beside the first module) |
| `-g` | debug information for lldb / lldb-dap (Pascal's or Basic's lines and variables), no optimisation |
| `-console`, `-windows` | the kind of program (default: `-windows` when it has forms, else `-console`) |
| `-gen dir` | where its C goes |
| `-D sym`, `-U sym` | gxpascal: `{$IFDEF}` symbols (x64's are there: `WINDOWS MSWINDOWS WIN64 CPUX64 CPU64 ...`) |
| `-I dir` | gxpascal: a folder of units (the program's own and `pascal\rtl` are searched anyway) |
| `-F dir` | gxpascal: Turbo Pascal's world (`pascal\fpc`'s Objects and Free Vision are searched anyway) |
| `-M mode` | gxpascal: `delphi` (default), `fpc`, `tp`, `purepascal`, `stpascal`, `personal` |

A Pascal unit's form is its `.xfm` beside it (`{$R *.xfm}`; its class is the `.xfm`'s, `object Form1: TForm1`).
A Basic form is `name.frm` (its code) and `name.xfm` (the form). A VB6 project goes through `vbimport` first, a
Delphi one through `dfmimport`:

```
vbimport -o converted MyApp.vbp
dfmimport -o converted Project1.dpr
```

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

## Languages (A6d)

A program's words are kept by id in a pack folder, as GemX's apps keep theirs:

```
lang\strings.msg      TXT_OPEN_DOTS     Open...          (the English; C comments)
lang\po\el.po         msgid "TXT_OPEN_DOTS"  msgstr "Άνοιγμα..."   (gettext's .po, one per language)
```

`ax_lang_load("lang")` reads it; `ax_tr("TXT_OPEN_DOTS")` is the word in the language (its English
if the language has none; the id if neither). The language is the system's (LC_ALL, LC_MESSAGES,
LANG; else Windows's); `ax_set_language("de")` changes it while the program runs. A form loaded
from a `.xfm` is translated as it loads: its Caption, Hint, TextHint, Title, Filter and Items, by
the ids `Form1.Caption`, `Form1.Button1.Caption`..., from the same `.po` files; when the language
changes they are translated again, then each form's `OnLanguageChange` runs (`ax_on_language_change`,
or `OnLanguageChange = FormLanguageChange` in the `.xfm`) for what the program made in code. A word
may be a `printf` format: a translation whose conversions differ from its English's is not used.
C++: `Tr`, `SetLanguage`, `GetLanguage`, `LoadLanguagePack`, `TForm::OnLanguageChange`; Pascal: unit
`LangPacks`; Basic: `LoadResString`, `App.Language`, `App.LoadLanguagePack`, `Form_LanguageChange`.
`aesxcl\demo\lang.c` and `demo\lang\` are an example.

## On GemX (A7a)

GemX builds AESXCL itself (its `tools/aesxcl.py`, from this repository at a pinned commit); its developer
component has the same SDK: the headers in `/System/GEM/include/aesxcl`, `libaesxcl.so` in `/System/GEM/lib`, and

```
aesxcl-cc hello.c -O1 -o HELLO.PRG
aesxcl-c++ Project1.cpp Unit1.cpp -o PROJECT1.PRG
```

the same sources as on Windows. GemX's look is its theme; the clipboard is GEM's scrap folder (`SCRAP.TXT`);
the file dialogs are the AES's file selector; GemX's language and theme changes reach the program by themselves
(`AP_LANG`: the forms' words again and `OnLanguageChange`; `AP_THEME`: drawn again). Not yet there: the colour,
font and folder dialogs, tool tips, TCodeEdit (`doc/a7-plan.md`). `AXTRACE=1` writes what the forms do on the
standard output, on every system (`AESXCL: form ...`, `AESXCL: control ...`, `AESXCL: click ...`).

## On Atari TOS (A12)

The Atari's 68020 to 68060 machines (a TT, a Falcon) with FreeMiNT and XaAES: the kit is `targets\tos-m68k`
(`include\aesxcl`, `lib\libaesxcl.a`, built by `tos\build.py`), the compiler FreeMiNT's GCC 13 for
`m68k-atari-mintelf`, built for Windows by `tos\toolchain\mint.sh` (`D:\claudelocal\m68k-mint`), with MiNTLib,
fdlibm and gemlib:

```
m68k-atari-mintelf-gcc -m68020-60 -O2 -I%KIT%\include\aesxcl hello.c -o HELLO.PRG -L%KIT%\lib -laesxcl -lgem -lm
```

The program draws with the Atari's own AES and VDI (gemlib's calls), and what GemX's AES library adds is in the
program (`tos\`): GemX's editor object (`G_EDIT`, its `edit.c`), its look and theme, text in the Atari's character
set (UTF-8 in), colours a screen of 16 or 256 pens has not drawn in its nearest pen, and the system fonts for a
control's Font and the canvas: 6x6, 8x8 or 8x16, the one nearest the size, from 24 pixels up the 8x16 doubled (a
GDOS's fonts, NVDI's, where there is one). C only: AESXCL's C++ classes are clang's (`__declspec(property)`), which
GCC has not. Not there yet: the colour and font dialogs (the AES has none), tool tips.

`tos\test.py` runs gate ax0's cases (29 of them, all passing) on four TTs at once in Hatari (`tos\hatari\run.py`:
EmuTOS, FreeMiNT, XaAES), a script played in the program (`tos\inject_tos.c`, `AESW_INJECT`).

### gxBasic and gxPascal on TOS

`gxbasic -T tos-m68k` and `gxpascal -T tos-m68k` make the C, and the m68k GCC builds it as `lib\gx.txt` says: its
`cflags:` line, then the link line of the program's kind (`basic`, `basic-gui`, `pascal`, `pascal-gui`, `c-bgi`), `{kit}`
being `targets\tos-m68k`. `tos\build.py gx` makes the libraries (`libgxrt`, `libnprt`, `libbgi`, `libgx`,
`libgxbasic`, `libgxpgui`; `libaesxcl` in every link: the run times call the AES) and the headers. Every program is a
`.PRG`, a GEM program: the run times use the AES (the scrap is the Clipboard, the desktop is the Screen). gxBasic's
constants there are `Atari`, `TOS` and `Unix` (MiNTLib's POSIX paths: `/d/DIR`); gxPascal's `ATARI`, `TOS`, `MINT`,
`CPUM68K` and `ENDIAN_BIG`, with Free Pascal's Atari units and ObjectGEM on its path as on GemX.

What MiNTLib lacks is in `tos\gxcompat` (in `libgxrt`): POSIX threads as green threads, each with its own stack
(MiNTLib's `makecontext`, `swapcontext`), one running at a time. Another thread gets its turn when the running one
waits: a lock, a condition, a join, `sched_yield`, `nanosleep` and `usleep` (the link line's `--wrap`), and an event
loop's AES wait (`tos_evnt_multi` calls `gx_tos_idle`). They are not pre-emptive: a thread that never waits runs to
its end first. `_Thread_local` is section `gxtls` (`-include gxtls.h`), the running thread's copy there. Also
`posix_spawn` (by `vfork`), no `dlopen` but the program's own, anonymous `mmap` only. The program's path is
FreeMiNT's `/kern/self/fname` (a GEM program's `argv[0]` is empty).

The 68881's `fint` rounds halves to even, and fdlibm's `round` and `lround` and MiNTLib's inline maths used it:
`tos\toolchain\mint.sh` builds fdlibm with its C ones, and `gx.txt`'s cflags have `-D__NO_MATH_INLINES`. Hatari's TT
runs its FPU as Softfloat (`run.py`: the host FPU's emulation rounds `floor(-2.5)` to -2). What is TOS's own, the
tests' `NAME.tos.out`: m68k aligns a `LongInt` to 2 (a record of a `LongInt` and two `Byte`s is 6), GCC packs a bit
field from the high bit, the system font is monospaced, and the 68881's extended precision moves a curve's pixel.

`tos\gxtest.py` builds `lang\tests`' cases (linux\gxtest.py's: gxBasic's, gxPascal's, their forms, Turbo Vision and
the BGI) and runs them on four Hatari TTs: all 120 pass.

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
