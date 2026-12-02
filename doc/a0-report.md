# A0 report (2026-12-02)

A0 was a spike and three audits. This report says what they found and what changes in the proposal.
The audits are in `a0-vcl-gap.md`, `a0-nappgui-use.md` and `a0-gem-libs.md`; the spike is in `spike\`.

## 1. The spike: GemX's libvdi and libaes run on Windows

- **libvdi** (the VDI on cairo and FreeType) builds with llvm-mingw and draws into a framebuffer:
  `v_bar`, `v_ellipse`, `v_rfbox` and `v_gtext` with the Unifont system font work with no server.
- **libaes's own `objc_draw`** draws a hand-built object tree (string, editable text, selected
  check-box button, radio button, default button, disabled button) in the AES theme.
- **A Win32 window** blits the framebuffer and responds. `spike.exe -png` writes a screenshot.
- **Size of the port:** no change to GemX's sources except one string (the font folder). Windows
  needed: 7 small header replacements (`compat\`), about 120 lines for the TOS and system calls
  (`gemsys_win.c`), stubs for printing, the file selector, the shell calls and the print dialog,
  and a 25-line in-process "server" that answers every call 0 so that `appl_init` succeeds.
- **The seam for A1 is `server()` in `aes.c`:** a libaes call that needs the server writes its
  opcode and words into a slot of shared state (`gemshm.h`), then `gemsys_ask()` and
  `gemsys_wait()`. On Windows those two functions can run the server's `handle(slot)`
  in the same process.

Two Windows facts the spike found:

- **`windows.h` and `vdi.h` clash** on `MEDIA_TYPE` (via `winioctl.h`). A file that includes the
  VDI or AES headers must not include `windows.h` unless it defines `WIN32_LEAN_AND_MEAN`, and the
  host code that needs both has to be split into two files. AESVCL's public headers should avoid
  the clash for good.
- **`long` is 32 bits on Windows** (LLP64). libaes uses `long` for `ub_parm`, `pb_parm` and
  `ob_spec.index`; the spike works because `index` is only a style word. Any Windows build that
  stores a pointer in them needs these widened to `intptr_t`. WinDom packs pointers into two 16-bit
  message words, which does not survive 64-bit Windows (`a0-gem-libs.md`).

Dependency lost and rebuilt: the cairo build in `D:\claudelocal\abinapp\deps` was deleted by
something else while A0 ran. The spike now has its own `D:\claudelocal\aesvcl-deps` (headers from
GemX's build, the DLLs from that snapshot), backed up to
`D:\claudelocal\backup\aesvcl-deps-2026-12-02.zip`. There is no recipe for the DLLs yet.

## 2. The server can run in-process (the choice for A1)

GEM.PRG's source is 7,442 lines. Its calls are answered by one function, `handle(int slot)`
(`gem/server/gem.c`, a `switch (s->op)`); the window manager (`wind.c`, 1,320 lines) compiles for
Windows as it is, and the rest needs only a handful of Linux calls replaced: `epoll` (the loop),
`ifaddrs` (the network indicator in the menu bar), `linux/input.h` and `ioctl` (the keyboard and
mouse), `unsetenv`. Running it in the program gives a complete AES (windows, menus, events,
alerts) with the GEM look. Two shells are possible:

| | S1: GEM.PRG's code in-process | S2: a new `aes_win.c` |
|---|---|---|
| Windows | AES windows drawn by the server inside one Win32 window (a GEM desktop, with the menu bar on top); several AES windows are several GEM windows in it | one native Win32 window per AES window |
| New code | the loop, display, keyboard and mouse (about 1,000 lines, estimated) | every opcode of windows, menus and events (about 4,000 to 6,000 lines, estimated) |
| Behaviour | the AES's own, as on GemX | ours to get right, and to keep equal to GemX's |
| Look | GEM frames and menu bar | Windows frames, GEM client |

**Decision (the user, 2026-12-02): S2, native frames.** The A1 shell is a new `aes_win.c` behind
`gemsys_ask()`/`gemsys_wait()`. Design points that follow:

- The AES screen is the Windows virtual desktop; each AES window's Win32 window shows its
  work-area rectangle of the one framebuffer. AES coordinates are Windows screen coordinates, and
  moving a window sends `WM_MOVED`, so the program redraws at the new place as on GemX.
- Window borders come from Win32 (`AdjustWindowRectEx`) instead of `wframe.h`; `wind_calc` answers
  with them.
- The AES menu tree becomes a native menu; VCL's `TMainMenu` and `TPopupMenu` follow.
- GEM.PRG's `handle()`, `wind.c` and `menu.c` are the reference for what each call must answer,
  and `wind.c`'s rectangle-list code may be reused.
- The risk of S2 is drift from GemX's behaviour; the QEMU gates in A7 are the check.

## 3. VCL gap list (`a0-vcl-gap.md`)

- `ncdesc.c` has 62 components. Against the classic palette: 39 have, 16 partial, 34 missing
  (89 rows).
- **The descriptors are thin.** They hold none of Left, Top, Align, Anchors, Color, Cursor or
  TabOrder, and no mouse or key-down events. NappPascal's `TControl` has only Enabled, Visible,
  SetFocus and Handle. "Have" means the component exists, not that it matches Delphi's members.
- **Partial, structure missing:** TListView, TTreeView (no TTreeNode), TStatusBar (no Panels),
  TToolBar (no TToolButton), TPageControl (no TTabSheet), TStringGrid, TMainMenu, TActionList,
  TImageList, TSplitter, the date and calendar pickers.
- **Missing, core or common:** TScrollBar, TFrame, TDataModule, TGridPanel, TFlowPanel,
  TButtonedEdit, TSearchBox, TNumberBox, TLinkLabel, TApplicationEvents, TPrintDialog, TTrayIcon,
  TSpinEdit.
- **Infrastructure missing:** TClipboard, TScreen, TCollection, TThread, TReader/TWriter and a
  `.dfm` reader, TPrinter, TRegistry, shortcuts, mouse events, THintWindow, and the VCL layout
  engine.
- **Size:** the agent's estimate for everything core or common is 55,000 to 70,000 lines of C.
  The proposal said about 32,000, which was only today's code. Use the larger figure.

## 4. NAppGUI use (`a0-nappgui-use.md`)

17 programs use 337 distinct gui functions (3,550 calls), 50 of draw2d, 114 of core, and a few of
sewer, osbs, osapp and geom2d. Counts are heuristic.

- **Unused:** inet, encode, ogl3d, osgui and nlib; gradients, arcs, bezier and printing.
- **Layout is the biggest API:** 863 `layout_` and 21 `cell_` calls in 16 programs, and Mentor's
  forms are generated from `.nform`. AESVCL needs a grid container (TGridPanel) before any app can
  move.
- **Widgets:** only button, label, panel and window are in all 17. The rest are rare: tableview 3,
  splitview 1, webview 1, updown 1.
- **core is used by few:** the IDE (with nform) and Mentor use the String, Stream and array calls
  (1,351 `str_`, 886 `tc`, 682 `stm_`); the other 15 programs use only events, heap and `unref`.
  Keep `core` as a library until the end.
- **Three ways in:** direct calls; the nbgui/ncomp/npgui layer; and `nformgen`'s generated code.
  The compilers and runtimes call NAppGUI zero times, so the swap point holds.
- **Hardest ports:** the NappBuilder IDE, the NCtl run time (about 10,800 lines), the AbiWord
  proof, cCOP and GemX notepad. The IDE's Scintilla and AbiWord's IME need a native-handle route
  on Windows.
- cCOP's web-branch worktree was not on disk, so only its main branch was audited. The AbiWord
  proof's worktree (`D:\claudelocal\wt\AbiWord-NAppGUI`) was audited, and then disappeared from
  disk during A0, together with `D:\claudelocal\abinapp`; its numbers cannot be rechecked, and the
  proof may need to be recovered from its git history if it is still wanted.

## 5. The old GEM libraries (`a0-gem-libs.md`)

- **WinDom (LGPL-2.1+): borrow code, do not build on it.** Its global state and `WINDOW` wrappers
  would duplicate the widget tree. Worth copying: `evnt_list.c` (per-window handler chains), the
  `BIND` idea, the rectangle-list redraw in `do_update.c`. Its demo is a test for the shell. Its
  experimental `comp_*` tree (about 3,000 lines) is the nearest thing to VCL and is design
  reference only.
- **CF-Lib (LGPL-2.1+): reference only.** It mostly duplicates what libaes has. Its demo is a
  second conformance test. Its drag-and-drop sample and the MagiC/xFSL headers have no LGPL
  header: do not copy them.
- **FlyDials (MIT): skip.** Read `LISTMAN.C` (the only real list) and the form keyboard code.
- None supplies a tree view, list view or grid. All three call GEMDOS/XBIOS directly (about 25
  calls to shim) and assume a 32-bit `long`.
- **Licences:** none blocks a GPL-2.0-or-later AESVCL. The Windows binary is GPL through
  libaes and libvdi regardless.

## 6. Changes to the proposal

1. Architecture 1 and 8: the shell is S2, `aes_win.c` with native frames and native menus
   (section 2; the user's choice).
2. WinDom is not a base: borrow code (section 5).
3. Size: 55,000 to 70,000 lines for the widgets, not 32,000.
4. A1 first writes a recipe for the Windows cairo DLLs and widens libaes's pointer-sized `long`
   fields.
5. Descriptors need the VCL's common members (position, Align, Anchors, Color, mouse and key
   events) before A2; today they have none.
6. The VCL layout engine and TGridPanel come before the first NAppGUI app can move (A11).

## 7. Open decisions

- Whether the menu bar is a native menu (my default, following the native frame) or drawn in the
  window.
- Whether to add a `.dfm` text reader for Delphi and C++Builder source compatibility (the gap
  audit rates it M and common; recommend yes, later).
