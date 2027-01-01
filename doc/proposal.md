# AES-X (then AES Everywhere): proposal (2026-12-02, revised the same day)

One widget library on the AES. It holds widgets modelled on the VCL's, in C first, then for gxPascal
and gxBasic (NappPascal and NappBasic carried over). It starts on Windows and moves to GemX when it is mature. NAppGUI is dropped at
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

Later decisions (the user, 2026-12-03):

- **The name is AESXCL**, the AES eXtra Component Library (it was AESVCL): `aesxcl.h`,
  `libaesxcl.a`, the C prefix `ax_` (`AxControl`, `ax_set_caption`, `AX_ALCLIENT`).
- **Each OS's current theme, on every platform.** The AES draws the objects, but in the look the
  system has now: Windows's visual styles and colours and UI font; macOS's appearance; the Linux or
  BSD desktop's theme; GemX's own theme on GemX; the browser's on the web. See "The look" below.
- **Programs without an IDE first.** AESXCL is an SDK used from the command line and any editor
  (Geany, for example): its headers, its library and a build command. AESBuilder, an IDE like
  NappBuilder, comes later on top of it.
- **The AI view (the user, 2026-12-03, for Mentor):** the AES object tree is good for an AI, and AESXCL's
  component tree says more. `ax_describe` writes an application's forms as JSON (names, VCL classes,
  captions and texts, states, items, bounds, and each control's AES object); `ax_act`/`ax_act_json` do
  what a user would by a control's name, through the same code as the mouse and keys. A password's text
  is never described; disabled, hidden or modal-blocked controls refuse. Mentor uses it first; on GemX it
  can be served over X21's MCP link.
- **The compilers' names (the user, 2026-12-03): gxBasic and gxPascal.** They are NappBasic and
  NappPascal carried over onto AESXCL (A5); NappBuilder keeps its own names while it is on NAppGUI.
- **The AES programming model stays open.** AESXCL's model is the VCL's (components, properties,
  handlers), but an AES programmer can keep their own `evnt_multi` loop and hand each answer to
  `ax_evnt` (as MagiC's `wdlg_evnt`), read a form's object tree, and (A3r) load dialogs from `.RSC`
  files made in a GEM resource editor.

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
itself, and the name it had then, "AES Everywhere", was literal: the same `libaes` and `libvdi` on Windows and on GemX.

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
   - **The VDI is native per OS (the user, 2026-12-02, during A1):** the AES API is the one
     interface, and each OS supplies the equivalent underneath, as NAppGUI does with its own API
     (GDI+ on Windows, Cocoa on macOS, GTK/cairo on Linux). `vdi.h` (269 functions) stays the
     contract, so `libaes` and everything above it are unchanged. GemX and Linux keep `libvdi` on
     cairo. Windows gets a new `libvdi-win` on GDI for the VDI's exact semantics (non-antialiased
     lines and fills, the writing modes including XOR, fill patterns, the 16 raster operations, pen
     palette and clip regions all map to GDI's pens, brushes, ROP2/ROP codes and regions) and GDI+
     for the antialiased canvas (`TCanvas`, images). It needs no cairo, FreeType or fontconfig DLLs.
     The A0 cairo build stays as the reference and as the fallback until `libvdi-win` passes the
     same tests. Order in A1: the shell first (it does not depend on the VDI), then `libvdi-win`.
   - The shell and the screen (A0: works with `libvdi` on cairo). Its screen is a framebuffer; the AES screen is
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
   - `draw_tree` clipped to the caller's rectangle only, never to the parent's box, so a child
     drew outside its panel. Fixed after A3 (2026-12-03): each object's children are drawn within its
     box, as `objc_find` finds them only there (a build patch to GemX's `objc.c`, back into GemX at A7),
     and each AESXCL self-drawn control draws within its own box;
   - `OBJECT` coordinates are `short`, so a scrolled area, a long list or a 100,000-row grid does
     not fit;
   - scrolling means changing every child's position and redrawing; lists, grids and trees must
     be virtual, not thousands of 32-byte objects.

   So a scrolling container, list, grid, tree view, memo and calendar are one `G_USERDEF` object
   each, with their rows or cells outside the tree, drawing only what shows with the AES's look
   functions (`look.c`, `theme`).
5. **Canvas:** `TCanvas`, `TPaintBox` and `TImage` draw with the OS's antialiased 2D API: GDI+ on
   Windows (Direct2D later), cairo on GemX and Linux, CoreGraphics on macOS.
6. **Descriptors:** `ncdesc.c` moves into this repository and becomes the one source of truth.
   `ncompgen` writes the C header (`aesxcl.h`), the Pascal units and the Basic tables from it.
7. **Library:** AESXCL (the user's name, 2026-12-02): a DLL or static library on Windows,
   `libaesxcl.so.0` on GemX.
8. **Each language uses the widgets as its own VCL tradition does (the user, 2026-12-02):**

   | Language | Model | How it is made |
   |----------|-------|----------------|
   | C++ (and C) | C++Builder | `aesxcl.hpp`: the VCL classes (`TObject`, `TComponent`, `TControl`, `TForm`, `TButton`...) over the C API, generated by `ncompgen -cpp` from the descriptors. A form is a class with a field per component and handlers such as `void Button1Click(TObject *Sender)`, owned and parented as in the VCL. Plain C keeps the typed functions (`ncomp_button_...`) and the Pure C profile. |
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

9. **The look: each OS's current theme (the user, 2026-12-03).** The AES API stays the one
   interface and the AES still draws every object; what changes per system is the look it draws in.
   GemX's theme engine (`lib/theme`, `struct theme`) already carries the colours, fonts and metrics
   the AES draws with; each system fills it from its own settings, and draws the standard objects
   (push button, check box, radio button, group frame, edit field) with its own widget renderer
   where it has one:

   | System | Theme from | Standard objects drawn by |
   |--------|-----------|---------------------------|
   | Windows | `GetSysColor`, DWM's accent, the message font (Segoe UI 9pt), Consolas | the visual styles (UxTheme): `look_win.c`, done in A2 |
   | macOS (A9) | `NSAppearance` (light, dark), the accent and highlight colours, the system font | AppKit's cells drawing into the CoreGraphics context |
   | Linux, BSD (A8) | the desktop's settings: the GTK or KDE theme name, colour scheme, accent and font (XSettings, the settings portal, `kdeglobals`) | AESXCL's own drawings of the common styles (Adwaita, Breeze), no GTK library (GemX dropped GTK for good, 2026-10-28) |
   | GemX (A7) | GemX's own theme, as now | the AES, as now |
   | Web (A10) | the browser: `prefers-color-scheme`, `accent-color`, the system font | the canvas, in the browser's form-control style |

   The hooks are two: `aes_native_theme()` (called by `look()`), and `aes_native_draw()` /
   `aes_native_edit()` (asked first by `objc.c` and the editor object). AESXCL tells the look which
   object has the focus and which is under the mouse. Dark mode on Windows waits (Win32's own
   controls have none); high DPI waits (A6).

10. **Menus: each OS's native menus (the user, 2026-12-03).** The program's menu stays GEM's menu
    tree (`menu_bar`, `menu_popup`, `menu_attach`; AESXCL's `TMainMenu` and `TPopupMenu` make those
    trees), and each shell shows it with the system's own menus:

    | System | The menu bar | Pop-up menus |
    |--------|--------------|--------------|
    | Windows | the window's `HMENU` bar (A1a) | `TrackPopupMenuEx` (A2, `aesx\menu_native.inc` + `aes_win.c`) |
    | macOS (A9) | the global menu bar (`NSMenu`), the application menu (About, Quit) added as macOS has it | `NSMenu popUpMenuPositioningItem` |
    | Linux, BSD (A8) | the desktop's global menu where there is one (DBusMenu: KDE Plasma, others), else a bar in the window drawn in the desktop's style | a pop-up window in the desktop's style |
    | GemX (A7) | the AES's own menu bar | the AES's own `menu_popup` |
    | Web (A10) | a bar in the page, in the browser's style | a pop-up in the page |

    Shortcuts keep GEM's text convention (`"  Open...   ^O"`: two spaces, then the key), which each
    shell turns into its own (`Ctrl+O` after a tab on Windows, the key equivalent on macOS).

    **On Windows native wherever there is a native one (the user, 2027-01-01)**, menus, pop-ups and widgets. The menus
    were native from the start; what a GEM tree has no place for comes with them since 2027-01-01 (`aesw_menu_more`):
    the letter after an `&` underlined, Alt and it (or F10) opening the bar's menu, a dot for `RadioItem`, `Default` in
    bold, the picture of `ImageIndex` (`Images` of the menu, or of its action's list). A program with no window open
    has a native pop-up too. A bar's menu whose `Visible` is false has no title, on every system. Hints are the
    system's tool tip (`tooltips_class32`), find and replace its `FindText` and `ReplaceText`, and every dialog and
    message box has the present look whatever the program's manifest (`aesw_look_on`).

    The widgets since 2027-01-01 too: edit field, memo, push button, check box, radio button, group box, list box, combo
    box, list view, tree view, header, tabs, status bar, progress bar, track bar, up-down, scroll bar, tool bar,
    calendar, date picker, link label. AESXCL's component stays the master: what it is, its events, its keys and its
    place in the AES's tree are the same on every system. A Windows control in a child window over it shows it
    (`ax_nat_win.c` what a component says of itself, `ax_native_win.c` the windows; `ax_natviews_win.c`,
    `ax_natdates_win.c`, `ax_natbars_win.c`, `ax_natbtns_win.c` the kinds) and is brought up to date as the form is
    painted; keys go to the form first, the mouse to the control or through it to the AES. What is see-through (tabs, a
    tool bar, a check box) stands on a copy of what the AES drew under it. A form's picture (`PrintForm`) has them drawn.
    Windows has none for, and AESXCL draws: grids, panel, label, picture, shape, bevel, splitter, paint box, speed
    button. Also drawn, in the same look, where Windows's own cannot do it: tabs at the left, right or bottom, a
    bitmap button with a picture, the words of a button or a box in a colour of their own.
    `ax_native_controls(0)`, or `AESXCL_DRAWN=1` in the environment, has all of them drawn.

11. **The SDK (the user, 2026-12-03).** A program is written in any editor and built from the command
    line: `aesxcl.h` (and later `aesxcl.hpp`, the Pascal units, the Basic forms), `libaesxcl.a`, and a
    build command (`aesxcl-cc`, a wrapper over clang with the include and library paths and the
    system libraries). Geany or any editor runs that command. AESBuilder, the IDE like NappBuilder
    (form designer, Object Inspector), is built on the same SDK later, after A5.

### Phases

| Phase | Content | Done when |
|-------|---------|-----------|
| A0 | Spike and audit. Build `libvdi` and `libaes` for Windows with llvm-mingw and cairo; open one window and draw one object tree. Read CF-Lib's API; try WinDom's demo on it. List the VCL widgets we lack (`ncdesc.c` against the VCL palette; ListView, for one, is not in my notes). List the NAppGUI calls each app uses, non-GUI libraries included. | a window with a drawn dialog on Windows; a gap list; the WinDom decision |
| A1a | `aes_win.c` (S2): windows, events, menus, clipboard, file selector; widen libaes's pointer-sized `long` fields; gemlib on it (on the A0 cairo `libvdi` for now) | gemlib's and CF-Lib's demos run on Windows |
| A1b | `libvdi-win`: the VDI on GDI, GDI+ for the canvas; no cairo, FreeType or fontconfig; the system font choice (GEM's Unifont or the Windows UI font) | A0's spike and A1a's demos give the same pictures on `libvdi-win` |
| A2 | Widget core and the simple widgets as objects (form, label, button, edit, check box, radio button, panel, group box); Windows's current look; the SDK's build command | a C form runs on Windows, built from the command line |
| A3 | The complex widgets: lists, combo, grids, tree view, tabs, splitter, calendar, date picker, colour box, rich edit, tool bar, status bar, menus, timers, dialogs, image list, action list | `ncdesc.c`'s whole table runs; the form designer paints with the same code |
| A3r | GEM resource files as forms (the user, 2026-12-03): `ax_form_load_rsc` loads an `.RSC` (`rsrc_load`) and makes each dialog tree an AESXCL form, its objects components by their type and flags (`G_BUTTON`: a button, or a check box or radio by `SELECTABLE`/`RBUTTON` without `EXIT`; `G_FTEXT`/`G_FBOXTEXT`: an edit field, the template's length as `MaxLength`; `G_STRING`/`G_TEXT`/`G_BOXTEXT`: a label; a `G_BOX`/`G_IBOX` with children: a panel; MagiC's frames: group boxes; anything else kept as a plain object); the names from the resource editor's `.H`/`.HRD`/`.DEF`/`.DFN` files, so `ax_find(form, "OK_BUTTON")` and handlers by name or by object number work; `ax_form_from_tree` does the same for a program's own `OBJECT` array. Classic `form_do` code keeps working beside it | a dialog made in a GEM resource editor (Interface, ResourceMaster, ORCS) runs as an AESXCL form on Windows, its handlers attached by the editor's names. **Done 2026-12-03** (`doc/a3r-report.md`): `ax_rsc_load`, `ax_form_from_rsc`, `ax_menu_from_rsc`; names from `.RSO`, `.HRD`, `.DEF`/`.RSD`, `.DFN` and `.H` |
| A4 | The C++ layer: `ncompgen -cpp` writes `aesxcl.hpp` (C++Builder's classes, properties, events); the form designer writes a C++ form class and its handler stubs | a C++ form runs on Windows as C++Builder's would. **Done 2026-12-03** (`doc/a4-report.md`): `aesxcl.hpp` + `tools/axgen.c`, `ax_form_load_xfm`; the designer's part is AESBuilder's |
| A5 | The `NCtl` run time on the library (`ax_member_get`/`set`/`call`, A3's descriptors); gxBasic and gxPascal (NappBasic and NappPascal carried over) run on it | the existing Pascal (80), Basic and `compsc` tests pass on Windows without NAppGUI |
| A6 | Canvas, UTF-8 text and fonts, clipboard, printing, languages (the `.msg` packs) | the apps' needs are covered |
| A7 | GemX: link the real `libaes` and `libvdi`; QEMU gates; GemX's C++ runtime | the same tests pass on GemX |
| A8 | Linux and BSD: one shell (X11, Wayland later) on cairo's `libvdi`; QEMU for the BSDs | the same tests pass on Linux and on FreeBSD |
| A9 | macOS: a Cocoa shell (native windows, menus, dialogs, clipboard), drawing on cairo or CoreGraphics; tested on the user's Mac | the same tests pass on macOS |
| A10 | Web: a canvas shell for the browser target (WebAssembly), as NappBuilder has now | the same tests pass in a browser |
| A11 | Port the NAppGUI apps and NappBuilder's IDE (as AESBuilder, on the SDK) | no program links NAppGUI |
| A12 | Remove NAppGUI: `gem/nappgui`, NappAES, the recipes, NappBuilder's NAppGUI builds | nothing refers to it |
| A13 | gxBasic toward VB6 (`doc/a13-plan.md`, 2026-12-23): handlers it drops, controls' run-time members, controls made at run time, the missing statements, functions and classes. Not started: the user decides whether and when | each step's tests behave as VB6's documentation says |

**Pure C track (parallel, from A2):** legacy Atari programs are recompiled from Pure C sources (the
user, 2026-12-02: sources, not 68k binaries). Pure C assumes a 16-bit `int`, which clang cannot give;
the Pure C profile (GemX's `gen-purec.py` compat headers) types the AES and VDI interfaces as `short`,
and a checker finds `int` used in AES parameter arrays and structs, Pure C's `cdecl` and register
keywords, inline assembly and TOS calls (`Super`, `Pexec`, `Malloc`) that a port must change. Tests:
GemX's own Pure C demos and a set of real Pure C sources.

C is the API of A1 to A3 and C++ is a generated layer on it (A4). Pascal and Basic need no phase
of their own for widgets: they are generated bindings plus the existing binder, tested in A5.
Atari dialects are the compilers' work, not the library's; the Pure C profile reaches the AES
directly, as it does now.

### Open points and risks

- **Linux, BSD, macOS and the web** lose NAppGUI too and need their own shells (A8 to A10). The
  user has a Mac for macOS testing; the BSDs run in QEMU; the web shell is a canvas.
- **Running 68k binaries** (GEM68's Musashi and TOS emulation on the host AES) is not planned: the
  user chose recompiling Pure C sources (2026-12-02).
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
