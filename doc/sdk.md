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
| Pure C | `include\compat\purec\`, `osbind.h`, `basepage.h`, `gemerror.h`, `flydial\`; `lib\libtos.a`, `lib\libflydial.a`; `bin\aesxcl-purec.cmd`, `bin\purecheck.exe` (`purec\build.py`: "Pure C programs" below) |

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

Controls can be made while the program runs, as Delphi's (A13 V7), on a form of an `.xfm` or on one with none:

```pascal
B := TButton.Create(Self);              // Self owns it: it is freed with the form
B.Parent := Panel1;                     // it shows from here on; nil: on nothing
B.SetBounds(8, 8, 90, 25);
B.Anchors := [akTop, akRight];
B.Font.Style := [fsBold];
B.OnClick := Pressed;
```

Every control has `Parent`, `Left`, `Top`, `Width`, `Height`, `SetBounds`, `BoundsRect`, `Align`, `Anchors`, `Color`,
`Font`, `ParentColor`, `ParentFont`, `Hint`, `Cursor`, `BringToFront`, `SendToBack`, `OnResize`, `OnClick`, `OnDblClick`
and the mouse's events; one that can have the focus (`TWinControl`) `Controls`, `ControlCount`, `TabOrder`, `TabStop`,
`Focused`, `OnEnter`, `OnExit` and the keys' events. What holds others: a form, a panel, a group box, a scroll box, a
page control (its page that shows); for another `Parent :=` raises `ENCError`. `Align` and `Anchors` place the controls
at once. A control may be freed in its own event. A menu's items cannot be made this way yet.

A form with `FormStyle = fsMDIForm` holds the forms with `fsMDIChild` (A13 V7), in C++ and gxPascal as in Delphi:
`TSheet.Create(Application)` shows one more; `MDIChildCount`, `MDIChildren[I]`, `ActiveMDIChild`, `Cascade`, `Tile` with
`TileMode`, `ArrangeIcons`, `Next`, `Previous`; `WindowMenu` is the menu item with the list of them; a child closed is
minimized unless its `OnClose` says `caFree`. In C: `ax_set_form_style`, `ax_mdi_*`.
Printing is Delphi's `Printers` (A13), or `ax_page_canvas` and `ax_print_*` in C and C++:

```pascal
Printer.BeginDoc;
Printer.Canvas.Font.Size := 24;
Printer.Canvas.TextOut(Printer.XDPI, Printer.YDPI, 'an inch from the corner');
Printer.NewPage;
Printer.Canvas.Rectangle(100, 100, Printer.PageWidth - 100, 600);
Printer.EndDoc;
```

The canvas is in the printer's pixels, `XDPI` of them an inch (there is no `Handle` for `GetDeviceCaps`); a font's `Size`
is points on paper. `Printers`, `PrinterIndex`, `PrinterName`, `Orientation`, `Copies`, `Title`, `Abort` and `AssignPrn` as
in Delphi; `PaperSize` is Windows's number of the paper (9 A4). Every system's last printer is "PDF file": it writes
`Printer.FileName`, or asks for the file. `TPrintDialog` and `TPrinterSetupDialog` (`Dialogs`) are made by the program;
their choice is `Printer`'s.

A Basic form is `name.frm` (its code) and `name.xfm` (the form), a user control (A13 V7) `name.ctl` and `name.xfm`. A VB6 project goes through `vbimport` first, a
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

## Pure C programs (the Pure C track)

An Atari program's Pure C sources build for Windows as they are, or nearly. `purec\build.py` (after
`spike\build.ps1`) brings GemX's Pure C profile to the SDK:

```
purecheck APP.C
aesxcl-purec APP.C WINDOWS.C -o app.exe
aesxcl-purec FLYTEST.C -lflydial -o flytest.exe
```

- **`aesxcl-purec`**: clang with Pure C's habits allowed (gnu89, implicit int and declarations, int and pointer
  conversions) and `<compat/purec.h>` ahead of every source (`__PUREC__`, `__TOS__`; `cdecl` and `pascal` defined
  away). Sources are C whatever their case (`FOO.C` is not C++ here); objects and libraries go after `-x none`.
  The rest is `aesxcl-cc`'s.
- **The AES and the VDI by ints**: a 68000's int is 16 bits, clang's 32. `include\compat\purec\aes.h` and
  `vdi.h` (made by `purec\gen-purec.py`, GemX's, over the SDK's own `aes.h` and `vdi.h`) wrap each call with a
  short in it: values converted, a pointer copied in and back, an array by the length its call gives it. A
  pointer to a structure's 16-bit field (`wind_get(0, WF_WORKXYWH, &r.g_x, ...)` with a `GRECT`) is passed as it
  is. Pure C's own forms: `evnt_multi`'s and `evnt_timer`'s timer as two words, `wind_set` with a string,
  `_GemParBlk.global`, `MOBLK`, `RSHDR`, `_app`, `vq_aes`, `vq_vgdos`.
- **`<tos.h>`, `<ext.h>`, `<portab.h>`** by Pure C's names, over `include\osbind.h` (GemX's calls with their
  arguments and results pointer-sized: Windows's `long` is 32 bits) and **`libtos.a`**, which answers them on
  Windows: files and folders by their Atari paths, which are Windows's (`C:\DATA\NOTES.TXT`, UTF-8 names),
  `Fsfirst`/`Fsnext` with long names, `Dfree`, `Malloc` (`-1` the largest block), the console, the date and
  time, `Kbshift`, `Keytbl` (the US layout), `Random`, `Pexec` mode 0 (a program, its exit code), `_BasPag`
  with its command line and environment. `Super` answers 0 and `Supexec` calls its routine as it is; `Physbase`
  is NULL; the ST's chips, disks, DSP and vectors answer `EINVFN` (`Getrez` 2, `Sversion` 0x2000, as GemX's).
  `Getcookie` finds no cookie.
- **FlyDials** (Julian F. Reschke's dialog library, a Pure C library) as `libflydial.a`, `<flydial\flydial.h>`:
  GemX's sources with its patches, and where FlyDials keeps a pointer or an `ob_spec` in a `long`, `intptr_t`
  (`purec\build.py`'s `FLY_PATCHES`).
- **`purecheck`** lists what the profile cannot take care of, as `file:line: kind: what` (exit code 1 when it finds
  something): inline assembly and Pure C's inline opcodes, the ST's memory by address (`$4BA`, `$5A0` ...),
  `Super`/`Supexec`/`Setexc`, screen memory and the Line-A, the ST's hardware calls, hand-made AES/VDI parameter
  arrays, a pointer or an `ob_spec` kept in a `long`, a value's bytes through a `char *` (the ST is big-endian),
  `sizeof(int)`, `Pexec`'s other modes. It reads the source's own `#include "..."` files (an `.RSH` too). It does
  not know types: a pointer variable cast to `long` by name passes it, and clang's `-Wvoid-pointer-to-int-cast`
  catches some of those.

What a port changes is mostly what `purecheck` finds: on Windows x64 a `long` is 32 bits and a pointer 64, so a
pointer kept in a `long` (GemX's `long` is 64) loses its top half -- FlyDials' `FLYSHOW.C` keeps an `ob_spec` in
one (`intptr_t` keeps it). An embedded resource (an `.RSH`) whose `ob_spec`s are `(LONG)&...` needs `LONG` as
`intptr_t`, or the `.RSC` loaded with `rsrc_load`.

`purec\test.py` runs FlyDials' `FLYTEST` (unchanged) and `FLYSHOW` (that one word changed), `purec\tests\pctest.c`
(a Pure C program over the int bindings and libtos: 41 checks) and `purecheck` over `purec\tests\checkme.c`, FLYTEST
and FLYSHOW: all pass.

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

One kit, and one program, for every Atari from a plain 68000 ST to a 68030 TT, with FreeMiNT and XaAES or with EmuTOS
alone: `targets\tos-m68k` (`include\aesxcl`, `lib\libaesxcl.a`, built by `tos\build.py`), the compiler FreeMiNT's GCC 13 for
`m68k-atari-mintelf`, built for Windows by `tos\toolchain\mint.sh` (`D:\claudelocal\m68k-mint`), with MiNTLib,
fdlibm and gemlib:

```
m68k-atari-mintelf-gcc -m68000 -O2 -I%KIT%\include\aesxcl hello.c -o HELLO.PRG -L%KIT%\lib -laesxcl -lgem -lm
```

The program draws with the Atari's own AES and VDI (gemlib's calls), and what GemX's AES library adds is in the
program (`tos\`): GemX's editor object (`G_EDIT`, its `edit.c`), its look and theme, text in the Atari's character
set (UTF-8 in), colours a screen of 16 or 256 pens has not drawn in its nearest pen, and the system fonts for a
control's Font and the canvas: 6x6, 8x8 or 8x16, the one nearest the size, from 24 pixels up the 8x16 doubled (a
GDOS's fonts, NVDI's, where there is one). C only: AESXCL's C++ classes are clang's (`__declspec(property)`), which
GCC has not. Not there yet: the colour and font dialogs (the AES has none), tool tips. An object's children are
drawn within its box, as on Windows and GemX (the Atari's AESes draw them wherever they are).

**TCodeEdit** (`axcode.h`) is there too: Scintilla and Lexilla's C, Pascal and Basic lexers in `lib\libscintilla.a`
(GCC's C++; `tos\scicompat`: a mutex and a future for MiNTLib's single-threaded libstdc++, C99's math in `std::`),
drawn by AESXCL as on GemX (`ax_code_ot.c`, `ax_code_sci.cxx`) but without cairo: `ax_code_soft.inc` draws Scintilla's
picture itself, its text in the ST's 8x16 system font (EmuTOS's), and the control shows it in the screen's pens. A
program with one links C++'s library and Scintilla's too (`lib\aesxcl.txt` has the line):

```
m68k-atari-mintelf-gcc -m68000 -O2 -I%KIT%\include\aesxcl code.c -o CODE.PRG -L%KIT%\lib -laesxcl -lscintilla -lstdc++ -lgem -lm
```

`tos\test.py` runs gate ax0's cases (33 of them, TCodeEdit's four with them, all passing) on four TTs at once in
Hatari (`tos\hatari\run.py`: EmuTOS, FreeMiNT, XaAES -- its machines without XaAES's first focus, `focus = shell`,
which keeps every program's menu bar off the screen until a menu is opened), a script played in the program
(`tos\inject_tos.c`, `AESW_INJECT`).

### Every Atari: 68000 to 68030, with MiNT and without

**The CPU.** Everything is 68000 code (`-m68000`; a program of `-m68020-60` stops at its start on a Falcon without an
FPU). What a 68020 or an FPU does better is found as the program starts, by TOS's cookies (`tos\fast_start.c`,
`tos\fast_tos.S`): 32-bit multiplying and dividing by the 68020's instructions, `double` and `float` by the FPU, else
GCC's own software. The FPU rounds to a `double`'s 53 bits, so a result is the same with it and without. (Not the
same: infinities, NaNs and overflow, which GCC's software gets wrong on a machine without an FPU.) Milliseconds in
Hatari, the same source:

| | ST, 68000 | Falcon, no FPU | TT, 68882 | TT, `-m68020-60` |
|---|---|---|---|---|
| 20000 multiplications and divisions | 4800 | 605 | 300 | 140 |
| 2000 steps of `double` arithmetic | 4435 | 3835 | 90 | 10 |

`AXL_TOS_CPU=-m68020-60` before `tos\build.py` makes a kit for machines with an FPU alone.

**MiNT.** Looked at as the program runs (MiNTLib's `__mint`), so that the program is the same. Without it (EmuTOS alone):

- Names are the same as under MiNT: `/d/DIR/X` is `D:\DIR\X` (`tos\names_tos.c`). `/tmp`, `TMPDIR` and `TEMP` are
  `C:\TEMP` or `C:\TMP` if there is one, else the folder the program started in.
- `Sleep`, timers and the green threads go by the 200 Hz counter (`tos\clock_tos.c`). An ST has no battery clock: until
  it is set, the date is EmuTOS's own.
- `Shell`, `TProcess` run a program and wait for its end (Pexec); the scrap's folder is made if it is not there.
- Not there, whatever the program does: long names and small letters in them (8.3), a shell for a command line, two
  programs at once, sockets (MiNT's, and not in the kit yet), a file made shorter (`Truncate`: GEMDOS has no call).

AESXCL draws its own objects itself, not by the AES's `objc_draw` calling back: EmuTOS's AES has a small stack for
that and room for 8 levels of objects.

**Memory.** `malloc` is the kit's (`tos\heap_tos.c`; MiNTLib's took 24 s for 4000 blocks on a Falcon, this one 2). A plain
GEM program runs in 1 MB, a form in 2 MB, one with TCodeEdit in 4 MB. A program that began with less than 3 MB free has
edit fields of 4 KB and memos of 32 KB (else 32 and 256). The stack is 256 KB: a program may set its own,
`long _stksize = 65536;`. When AESXCL's memory runs out it says so and ends.

**The screen.** All of the ST's are tried (640x400, 640x200, 320x200), but a form does not shrink: one made for 640x400
needs its own layout on the smaller two.

`tos\test.py -alone MACHINE` and `tos\gxtest.py -alone MACHINE` run the tests without MiNT (`tos\hatari\alone.py`), a boot
for each case: EmuTOS (`st`, `st480`, `stmed`, `stlow`, `falcon`, `tt`) and Atari's own TOS (`tos104`, `tos106`, `tos162`,
`tos206`, `tos306`, `tos404`; the ROMs are the user's, `AXL_TOS_ROMS`). All of them run the same programs. What Atari's TOS
has not is what EmuTOS has not; on a 640x400 screen three demos whose windows are higher do not fit. TOS 1.00 and 1.02
start no program by themselves and are not tried, nor are real machines.

**FreeMiNT on a 68000** (`AXL_TOS_MACHINE=st AXL_MINT_SLIM=1`, `AXL_TOS_MB` 4 or 8) runs them too: with XaAES some 2 MB of 4
are left, too little for TCodeEdit, which needs 1.8 MB in one block: 8 MB, then. It is slow at 8 MHz.

A 68000 stops at a word read at an odd address, which Hatari shows only with `--compatible on` (the runners' 68000
machines have it): a packed record's field is read by bytes, by name (`P^.Field`), and gxPascal says so for a cast of
one (`TFunc(P^.Field)`), but a `PWord(P)^` of a pointer that may be odd is the program's own fault.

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
field from the high bit, and the system font is monospaced.

`tos\gxtest.py` builds `lang\tests`' cases (linux\gxtest.py's: gxBasic's, gxPascal's, their forms, Turbo Vision and
the BGI) and runs them on four Hatari TTs: all 201 pass. With EmuTOS alone 196 pass on a Falcon and 192 on a 4 MB ST;
the rest, which TOS or 4 MB has not, `tos\gxtest.py` lists with its reason (`LIMITS`).

### The compilers on the Atari itself

`targets\tos-m68k\native` (`tos\build.py native`) has `gxbasic.ttp` and `gxpascal.ttp`, the two compilers built for
the Atari (FreeMiNT; 68000 code), and gxPascal's units in `pascal\`: `rtl`, and `fpc\objects`, `fpc\fv`,
`fpc\rtl-console`, as the Windows SDK's `pascal\`. Their arguments are the Windows tools' (AESBuilder's):

    gxbasic.ttp -o GEN -T tos-m68k FILE.frm FILE.bas ...
    gxpascal.ttp -o GEN -T tos-m68k -I P/rtl -F P/fpc/objects -F P/fpc/fv -I P/fpc/rtl-console PROGRAM.dpr

(P the `pascal` folder's path there.) Paths are MiNTLib's: `/d/DIR/FILE`, `u:\d\DIR\FILE` or `d:\DIR\FILE`. Sources
can end their lines with CR LF or LF. The C they write is what the Windows tools write with `-T tos-m68k`, byte for
byte but the paths in its `#line`s: `lang\tests`' and the examples' 179 programs are compared so. The Atari's GCC then
builds it with the kit's libraries as above. Their stack is 768 KB (`tos\native\stack.c`), as deep a nesting as on
Windows, and still within FreeMiNT's `TPA_INITIALMEM` (1024 KB by default); their heap is Malloc's, as much as the
machine has.

Two things made the Atari's C differ, and both are fixed. gxPascal's emitter now writes the parts of a call one
after the other (`emit.c`). C leaves the order of a call's arguments open, GCC's m68k evaluates them from the last,
and `Pos(A, B)`'s two temporaries were numbered the other way round: the same meaning, different text. And MiNTLib's
`string.h` inlines `strlen` and `strcmp` (under `-O`) with no `"memory"` clobber, which its `strcpy` has. GCC could
then move a store into a string past the comparison, and gxPascal's `{$RTTI}` read its visibility words wrong.
`tos\toolchain\mint.sh` adds the clobber to MiNTLib's header before building it. Every program built with these
headers at `-O` had the same risk, the kit's libraries among them.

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

### Its font and colours (B14a)

`ax_set_font(code, family, size, style)` gives it any font the system has (GemX by fontconfig, Windows by GDI;
the Atari has its 8x16 system font, and its 8x8 below 10 points); `ax_set_font(code, NULL, 0, -1)` puts the
system's back (GemX the theme's `font.mono`, Fira Code 10; Windows Consolas 10).

`ax_code_set_colors(code, scheme)` colours it by a colour scheme, a name (`"night"`) or a `.colors` file's path;
NULL follows the theme. A scheme is `key = value` lines as a GemX `.theme`, `#rrggbb` colours and `#` comments:
`label`, `dark = yes|no`; `editor.ground`, `.ink`, `.caret`, `.caretline`, `.selection`, `.margin`,
`.margin-ink`; `syntax.comment`, `.keyword`, `.type`, `.string`, `.number`, `.preprocessor`, `.operator`,
`.error`; and a terminal's `term.ground`, `.ink`, `.cursor`, `.selection`, `term.color0` .. `term.color15`
(GemX's console reads them). A key left out follows the theme; on a dark ground the syntax colours are a dark set.
Built in: paper, night, atari, phosphor, amber, high-contrast (and theme, an empty one), the same as the SDK's
`share\colors\*.colors` (`sdk\share\colors\builtin.py` writes them into `aesxcl\ax_colors_builtin.h`).
A file overrides a built-in one of its name; the folders: the program's own (`ax_colors_add_dir`),
`~/.config/gemx/colors`, `/System/GEM/share/colors`, `share/colors` beside the program or above it.
`ax_colors_list()` names them (not "theme"), `ax_colors_label`, `ax_colors_dark` and `ax_colors_get(scheme, key,
&rgb)` read them. On GemX the theme chosen again (`AP_THEME`) styles every TCodeEdit again.

A font dialog shows fixed-pitch fonts only with `ax_set_options(dialog, AX_FDFIXEDPITCHONLY)` or
`ax_set_font_mono(dialog, 1)`.

The demo's View menu shows them: Next colours (Ctrl+L), Font (Ctrl+T); ax0's case `code-look`.

### Its scroll bars

On GemX and the Atari a TCodeEdit that fills its window's right edge (from the work area's top to its bottom, but
for the form's tool and status bars) scrolls by the window's own vertical slider, not a bar of its own; one that
fills the bottom edge too, by the window's horizontal slider. As a GEM program's own window does. That is decided
as the form's window opens (a GEM window's sliders are its kind's, from when it is made), and only for the one
TCodeEdit that fills that edge, in a form whose program did not take that slider itself (`ax_form_scrollbar`).
While it no longer fills that edge (laid out again) it has its own bar again, the window's slider all the track.
`ax_code_set_window_bars(code, 0)` keeps its own bars always. On Windows Scintilla's own scroll bars, always.
The demo's View > Many lines (Ctrl+E) gives it a text to scroll; ax0's case `code-wbar`.

## A status bar in the window's frame

On GemX and Windows a form's visible TStatusBar with `Align = alBottom` (its lowest control there) is the window's
last rows: the window's own horizontal slider lies above it, the vertical one ends at that, and the window is sized
by the bar's right corner. The bar is as wide as the window; the form's client area, and so every other control, is
what it would be without that (`ax_client_height` counts the bar, not the slider under which it is). The programs do
nothing for it. An MDI child, a form with AutoScroll and the other systems (X11's window manager sizes the window;
the Atari's AES has no such frame) keep the bar in the work area. The bar draws its grip (`ax_set_size_grip`) only
where the window can be sized by it.

For a plain AES program: `wind_get(0, WF_STATUSBAR, &a, ...)` gives a > 0 where the AES has it (`WF_STATUSBAR`
0x4758; 1 GEM's frame, with its sizer beside the bar; 2 Windows's, the grip drawn in the bar by the program), and
`wind_set(h, WF_STATUSBAR, height, grip, 0, 0)`, before or after `wind_open`, keeps that many rows at the window's
foot for it, 0 none. `WF_WORKXYWH` is then all of the window's inside, sliders and bar too; the rectangle list leaves
out the sliders. `gx/tests/statusframe.c` tries it.

## Windows's own controls

On Windows an edit field, a memo, buttons, check boxes, radio buttons, group boxes, lists, combo boxes, trees, list
views, headers, tabs, status, progress, track, scroll and tool bars, up-downs, calendars, date pickers and link labels are
Windows's own controls, over AESXCL's components; menus, pop-ups, hints and dialogs are Windows's too. A program sees no
difference: the same properties, events and order of events as elsewhere. How many rows a list shows at once, or how far
a page goes, is the system's.

`ax_native_controls(0)` before the first form has AESXCL draw them all in Windows's look, `ax_native_controls(1)` is
what it does by itself, `ax_native_controls(-1)` tells which; on other systems it does nothing and says 0. Setting
`AESXCL_DRAWN=1` in the environment does the same as 0, without a change to the program.

## Geany

Build > Set Build Commands:

| Command | Value |
|---------|-------|
| Build | `aesxcl-cc "%f" -O1 -o "%e.exe"` |
| Execute | `"%d\%e.exe"` |

with the SDK's `bin` folder on `PATH` (or `aesxcl-cc`'s full path in the command).
