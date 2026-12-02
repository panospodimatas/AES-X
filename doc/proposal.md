# AES Everywhere: proposal (2026-12-02, revised the same day)

One widget library on the AES. It holds the VCL toolkit's widgets, in C first, then for NappPascal
and NappBasic. It starts on Windows and moves to GemX when it is mature. NAppGUI is dropped at
the end.

## Decisions so far (the user, 2026-12-02)

- Only VCL widgets are ported; NAppGUI's own API (layout cells, `draw2d`, `osapp`) goes.
- LLVM (clang, lld, llvm-mingw on Windows) is the compiler.
- Simple widgets (button, check box, radio button, label, edit) are AES objects; the complex ones
  are `G_USERDEF` objects that draw themselves.
- Windows first, GemX after the library is mature. Windows is supported for good, not just as a
  stepping stone: NappBuilder is developed there.
- The existing AES libraries (gemlib, WinDom, CF-Lib, FlyDials) are used where they help.
- Atari variants: Pure C; HiSoft BASIC and GFA BASIC; Pure Pascal, ST Pascal Plus, Personal Pascal.

## What exists today

| Piece | Where | Size | Role |
|-------|-------|------|------|
| `libvdi` | GemX `gem/lib/vdi` | 7,630 lines | the VDI **on cairo**, in each program, drawing into a cairo image surface over the display |
| `libaes` | GemX `gem/lib/aes` | 10,254 lines | the AES in each program. Objects (`objc.c`), resources (`rsrc.c`), forms and alerts (`form.c`), the editor, the look are the program's own; windows, menus, events and other programs go to the server through a socket and shared memory (`gemsys.c`) |
| GEM.PRG | GemX `gem/server` | 7,249 lines | the AES's server (windows, menus, events, many programs at once); its display is KMS or VNC |
| gemlib | GemX `gem/lib/gemlib` | | the C bindings (`aes.h`, `vdi.h`, `mt_` calls) |
| WinDom 2.0.1 | `third_party/windom` | 32,960 lines | LGPL; window and event framework: per-window events (`EvntAdd`), per-object callbacks (`ObjcAttach*`), form windows, sliders, application layer |
| CF-Lib | `third_party/cflib` | 12,692 lines | LGPL; dialog, edit, alert and window helpers |
| FlyDials | `third_party/flydials` | | flying dialogs and extended objects; last change 1997, "might not even compile" |
| NappAES | GemX `gem/lib/nappaes` | 5,964 lines | the controls NAppGUI uses on the AES |
| NAppGUI backend | GemX `gem/nappgui` | 14,483 lines | NAppGUI's windows, controls and drawing on the AES/VDI |
| Components | NappBuilder `src/ncomp` | 11,550 lines | `ncdesc.c`: one descriptor table of the VCL components (Delphi, VB6 and `.nform` names, properties, members, events); the run time on NAppGUI; `ncompgen` writes the C header and the Pascal units |
| Language bindings | NappBuilder `src/nbgui/nbbind.c`, NappPascal's `npgui` | | NappBasic and NappPascal reach every control through `NCtl` (`nctl_get`, `nctl_set`, `nctl_call`) |
| Cairo for Windows | `D:\claudelocal\abinapp\deps` | | `libcairo-2.dll` and its import libraries |

## Evaluation

**The VDI and the AES are already libraries.** `libvdi` draws with cairo in the program's own
memory, and the objects, resources, forms and editor of `libaes` run in the program too. Only
the windows, menus, events and other programs need the server. On Windows the server is not
needed: a program is alone, and its windows can be Win32's. So the portability layer is the AES
itself, and "AES Everywhere" is literal: the same `libaes` and `libvdi` on Windows and on GemX.

**This replaces the port interface the first proposal had** (about 30 functions and a small
object renderer for the hosts). The widget library is written against the AES and VDI calls
(gemlib's bindings). On Windows they come from the Windows build of `libvdi` and `libaes`; on
GemX from the real ones. The later GemX step is then a relink and a QEMU gate, not a port.

**The old libraries fit this.** They only call the AES and VDI, so once those exist on Windows
they build unchanged:

- **gemlib:** use. It is the binding layer.
- **WinDom:** the best help. Its per-object callbacks and per-window events are what a bare AES
  object lacks (objects have no handlers; the first proposal listed that as a cost). Risk: it is a
  33,000-line framework from 2006 with its own object and resource model, and VCL's is
  programmatic. It may duplicate the widget tree. A0 decides with a spike: take its event and
  callback code only, or build on it.
- **CF-Lib:** use for what it already does well (dialogs, edit handling, alerts), after A0 has
  read its API; I have not inspected it yet.
- **FlyDials:** only for extended objects and flying dialogs if they build; do not depend on it.

## Proposal

### Architecture

1. **AES and VDI on Windows:**
   - `libvdi` with cairo for Windows (A0: works). Its screen is a framebuffer; the AES screen is
     the Windows virtual desktop, so AES coordinates are Windows screen coordinates, and each AES
     window's Win32 window shows its work-area rectangle of that framebuffer (blitted with
     `StretchDIBits`). Dragging a window sends `WM_MOVED`, as the AES does, and the program
     redraws at the new place;
   - `libaes`'s client half unchanged: objects, resources, forms, editor, look (A0: `objc_draw`
     works);
   - `aes_win.c` (new, the user's choice of 2026-12-02: S2, native frames; it replaces the server
     and `gemsys.c` for one program, behind `gemsys_ask()`/`gemsys_wait()`): `appl_init`, `wind_*`
     on Win32 top-level windows with the native frame (borders from `AdjustWindowRectEx`, not
     `wframe.h`), `evnt_multi` on the message pump (keys, buttons, rectangles, timer, messages
     `WM_REDRAW`, `WM_CLOSED`, `WM_SIZED`, `WM_MOVED`...), `menu_bar` and popups as native
     menus built from the AES menu tree, clipboard, the native file selector, printing and fonts.
     GEM.PRG's own `wind.c` (rectangle lists) and `menu.c` stay as the reference for what each
     call must answer, and `wind.c`'s rectangle-list code may be reused.
2. **Core (C11, clang; a C ABI that every language reaches):** a retained VCL widget tree per form: a widget is a descriptor, its state
   and a table of functions (create, draw, event, layout, members). Layout is VCL's: Left/Top/
   Width/Height, Align, Anchors, TGridPanel, TFlowPanel.
3. **Simple widgets are AES objects, complex ones draw themselves:** one OBJECT tree per form.
   A button, check box, radio button, label and edit field is a real object (`G_BUTTON`,
   `G_STRING`, `G_BOX`, `G_EDIT`...), drawn by the AES in the theme. VCL properties map to the
   object's fields: Caption to the text, Checked to `OS_SELECTED`, Enabled to `OS_DISABLED`,
   Visible to `OF_HIDETREE`, Left/Top/Width/Height to `ob_x`/`ob_y`/`ob_width`/`ob_height`.
   Other widgets are a `G_USERDEF` object whose draw function is the library's, through the VDI.
   The library finds the object under the mouse (`objc_find`) and gives the event to the VCL
   widget; WinDom's callbacks may do that part.
4. **Why the complex widgets are not objects of their own** (checked against `objc.c`):
   - `draw_tree` clips to the caller's rectangle only, never to the parent's box, so a scrolled
     child draws outside its panel unless a `G_USERDEF` container sets the clip;
   - `OBJECT` coordinates are `short`, so a scrolled area, a long list or a 100,000-row grid does
     not fit;
   - scrolling means changing every child's position and redrawing; lists, grids and trees must
     be virtual, not thousands of 32-byte objects.

   So a scrolling container, list, grid, tree view, memo and calendar are one `G_USERDEF` object
   each, with their rows or cells outside the tree, drawing only what shows with the AES's look
   functions (`look.c`, `theme`).
5. **Canvas:** `TCanvas`, `TPaintBox` and `TImage` draw with cairo, as `libvdi` does.
6. **Descriptors:** `ncdesc.c` moves into this repository and becomes the one source of truth.
   `ncompgen` writes the C header (`aesvcl.h`), the Pascal units and the Basic tables from it.
7. **Library:** AESVCL (the user's name, 2026-12-02): a DLL or static library on Windows,
   `libaesvcl.so.0` on GemX.
8. **Each language uses the widgets as its own VCL tradition does (the user, 2026-12-02):**

   | Language | Model | How it is made |
   |----------|-------|----------------|
   | C++ (and C) | C++Builder | `aesvcl.hpp`: the VCL classes (`TObject`, `TComponent`, `TControl`, `TForm`, `TButton`...) over the C API, generated by `ncompgen -cpp` from the descriptors. A form is a class with a field per component and handlers such as `void Button1Click(TObject *Sender)`, owned and parented as in the VCL. Plain C keeps the typed functions (`ncomp_button_...`) and the Pure C profile. |
   | Pascal | Delphi | NappPascal's units (`Controls`, `StdCtrls`, `Forms`...) generated from the same descriptors, as today. |
   | Basic | Visual Basic 6 | NappBasic's forms: controls by name, `Sub Command1_Click()`, control arrays, `Form_Load`, as today. |

   The three differ in names and conventions, not in widgets: the descriptors already carry each
   component's Delphi, VB6 and `.nform` names, and the C++ names are the Delphi ones, as in
   C++Builder.
   - **C++ properties:** `__declspec(property(get=..., put=...))` with `-fms-extensions`, which
     clang supports (to be checked on llvm-mingw in A0), so `Button1->Caption = "OK"` reads as in
     C++Builder.
   - **C++Builder's own keywords:** `__closure`, `__published` and `__fastcall` are not in
     clang. `__closure` becomes a small delegate type (object plus member pointer) behind a
     macro; `__published` is `public:`; `__fastcall` is empty. The designer writes the class
     and the handler stubs, so a program rarely types them.
   - **Runtime:** the C++ layer is header-only, with its own `String` (UTF-8), `TStringList` and
     `TList`; it works with or without exceptions. llvm-mingw has libc++; GemX's C++ runtime is a
     question for A7.
8. **Windows look (decided 2026-12-02: native frames):** one Win32 top-level window per AES
   window, with the native frame (title bar, close, size) and the native menu bar; the AES draws
   the client area, in the AES theme. VCL's `TMainMenu` and `TPopupMenu` become native menus on
   Windows. (The menu bar as native is my default, following from the native frame; say so if the
   menu should be drawn in the window instead.)

### Phases

| Phase | Content | Done when |
|-------|---------|-----------|
| A0 | Spike and audit. Build `libvdi` and `libaes` for Windows with llvm-mingw and cairo; open one window and draw one object tree. Read CF-Lib's API; try WinDom's demo on it. List the VCL widgets we lack (`ncdesc.c` against the VCL palette; ListView, for one, is not in my notes). List the NAppGUI calls each app uses, non-GUI libraries included. | a window with a drawn dialog on Windows; a gap list; the WinDom decision |
| A1 | `aes_win.c` (S2): windows, events, menus, clipboard, file selector; widen libaes's pointer-sized `long` fields; a recipe for the Windows cairo DLLs; gemlib on it | gemlib's and CF-Lib's demos run on Windows |
| A2 | Widget core and the simple widgets as objects (form, label, button, edit, check box, radio button, panel) | a C form runs on Windows |
| A3 | The complex widgets: lists, combo, grids, tree view, tabs, splitter, calendar, date picker, colour box, rich edit, tool bar, status bar, menus, timers, dialogs, image list, action list | `ncdesc.c`'s whole table runs; the form designer paints with the same code |
| A4 | The C++ layer: `ncompgen -cpp` writes `aesvcl.hpp` (C++Builder's classes, properties, events); the form designer writes a C++ form class and its handler stubs | a C++ form runs on Windows as C++Builder's would |
| A5 | The `NCtl` run time on the library; NappBasic and NappPascal run on it | the existing Pascal (80), Basic and `compsc` tests pass on Windows without NAppGUI |
| A6 | Canvas, UTF-8 text and fonts, clipboard, printing, languages (the `.msg` packs) | the apps' needs are covered |
| A7 | GemX: link the real `libaes` and `libvdi`; QEMU gates; GemX's C++ runtime | the same tests pass on GemX |
| A8 | Port the NAppGUI apps, NappBuilder's IDE and the AbiWord proof | no program links NAppGUI |
| A9 | Remove NAppGUI: `gem/nappgui`, NappAES, the recipes, NappBuilder's NAppGUI builds | nothing refers to it |

C is the API of A1 to A3 and C++ is a generated layer on it (A4). Pascal and Basic need no phase
of their own for widgets: they are generated bindings plus the existing binder, tested in A5.
Atari dialects are the compilers' work, not the library's; the Pure C profile reaches the AES
directly, as it does now.

### Open points and risks

- **Linux and the web** lose NAppGUI too. NappBuilder's Linux and web targets have no AES shell
  yet. They wait; GemX is the Linux that matters, and the web would need a canvas shell.
- **Licences:** `libaes` and `libvdi` are GPL-2.0-or-later, so programs that link them statically
  are too; WinDom and CF-Lib are LGPL. Decide for the Windows distribution.
- **Size:** the A0 gap audit estimates 55,000 to 70,000 lines of C for the core and common widgets,
  plus `aes_win.c` (4,000 to 6,000 lines, my estimate). NappAES, the backend and the components are
  about 32,000 lines today. See `a0-report.md`.
- **GemX behaviour:** `aes_win.c` has to answer each call as GEM.PRG does, or programs behave
  differently on Windows and GemX. The GemX QEMU gates (A7) are the check; until then, GEM.PRG's
  `handle()` is the reference.

## Earlier decision this replaces

On 2026-11-17 the user decided NAppGUI stays in GemX. This proposal reverses that, on the user's
word of 2026-12-02: NAppGUI is dropped at the end, once nothing needs it.
