# AES Everywhere: proposal (2026-12-02)

One widget library on GemX's AES/VDI. It holds the VCL toolkit's widgets, in C first, then for
NappPascal and NappBasic. NAppGUI is dropped at the end.

## What exists today

| Piece | Where | Size | Role |
|-------|-------|------|------|
| AES, VDI, NVDI calls, theme | GemX `gem/lib/{aes,vdi,theme}` | | native windows, menus, dialogs, file selector, drawing |
| NappAES | GemX `gem/lib/nappaes` | 5,964 lines | controls NAppGUI uses on the AES (buttons, edit, scrollbar, choose, views) |
| NAppGUI backend | GemX `gem/nappgui` (draw2d, osgui, osapp) | 14,483 lines | NAppGUI's windows, controls and drawing on AES/VDI + cairo |
| Components | NappBuilder `src/ncomp` | 11,550 lines | `ncdesc.c`: one descriptor table (Delphi, VB6 and `.nform` names, properties, members, events); `ncomprt.c`, `ncdraw.c`: the run time on NAppGUI; `ncompgen` writes the C header and the Pascal units |
| Language bindings | `src/nbgui/nbbind.c`, NappPascal's `npgui` | | NappBasic and NappPascal reach every control through `NCtl` (`nctl_get`, `nctl_set`, `nctl_call`) |

NAppGUI's own code (`gui`, `draw2d`, `core`, `osbs`, `inet`...) is upstream and is used as it is.

## Evaluation

**Only VCL widgets (the user's narrowing, 2026-12-02): yes.** Every NAppGUI control has a VCL
counterpart (button, label, edit, popup = TComboBox, list box, slider = TTrackBar, progress, up-down,
text view = TMemo/TRichEdit, view = TPaintBox, split view = TSplitter, tabs = TTabControl/
TPageControl, panel, scroll, table view = TStringGrid/TListView, web view). So the library's model
is VCL's, not NAppGUI's. What goes away is NAppGUI's API: its layout cells, its `draw2d`, its
`osapp` life cycle. Programs written against it have to be ported (or kept on NAppGUI until the
end). I recommend no compatibility shim: it would keep NAppGUI's model alive.

**The swap point is already there.** NappBasic and NappPascal never touch NAppGUI directly; they
go through `NCtl` and the descriptors. So the new library implements the `NCtl` run time
natively, and the two compilers, the form designer and the 80 Pascal and the Basic tests stay as
they are. That makes "C first, then Pascal and Basic" cheap: the Pascal units and the Basic
bindings are generated from the same descriptors.

**The big risk: NAppGUI is also NappBuilder's portability layer.** The IDE and the compilers run
on Windows, Linux and the web today, and Windows is where they are developed. A GemX-only
library would take that away. The library therefore needs a small port interface under it, and
the widget code is written once above it.

## Proposal

### Architecture

1. **Core (C11, clang, no C++):** a retained widget tree per form. A widget is a descriptor, its
   state, and a table of functions (create, draw, event, layout, members). Layout is VCL's:
   Left/Top/Width/Height, Align, Anchors, and the container panels (TGridPanel, TFlowPanel).
2. **Native pieces on the AES:** the window and its frame (`wind_create`), menu bar and popup
   menus, alerts, the file selector, the AES editor for edit fields (as NappAES does now), and the
   AES theme (`gem/lib/theme`, `look.c`) so a widget follows the person's GemX theme.
3. **Simple widgets are AES objects, complex ones draw themselves (decided 2026-12-02):** one AES
   window per form, and one OBJECT tree for its client area. A button, check box, radio button,
   label and edit field is a real object (`G_BUTTON`, `G_STRING`, `G_BOX`, `G_EDIT`...), drawn by
   the AES in the theme. Its VCL properties map to the object's fields: Caption to the text,
   Checked to `OS_SELECTED`, Enabled to `OS_DISABLED`, Visible to `OF_HIDETREE`, Left/Top/Width/
   Height to `ob_x`/`ob_y`/`ob_width`/`ob_height`. Any other widget is a `G_USERDEF` object whose
   draw function is the library's, through the VDI (NVDI's RGB calls). The library finds the
   object under the mouse (`objc_find`) and gives the event to the VCL widget; the AES's own
   `form_do` is not used. Why the complex widgets are not objects of their own, checked against
   GemX's `gem/lib/aes/objc.c`:
   - `draw_tree` clips to the caller's rectangle only, never to the parent's box, so a scrolled
     child draws outside its panel unless a `G_USERDEF` container sets the clip itself;
   - `OBJECT` coordinates are `short` (16 bit), so a scrolled area, a long list or a grid with
     100,000 rows does not fit;
   - scrolling means changing every child's `ob_x`/`ob_y` and redrawing; lists, grids and trees
     must be virtual (draw only the visible rows), not thousands of 32-byte objects;
   - an object has no handlers of its own: focus, tab order, mouse capture, hover and
     Enabled/Visible for a subtree are VCL behaviour we write anyway;
   - on the host ports an object tree would need `objc_draw` and `objc_find` emulated.

   So a scrolling container, list, grid, tree view, memo, calendar and the other complex widgets
   are one `G_USERDEF` object each: they set their own clip, keep their rows or cells outside the
   tree, and draw only what shows. They use the same look functions the AES uses (`look.c`,
   `theme`), so every widget looks alike. Tools that inspect the tree see every widget; the
   complex ones appear as one user-defined object. On Windows, Linux and the web, the port
   carries a small renderer for the few object types the library uses (`G_BOX`, `G_BUTTON`,
   `G_STRING`, `G_FTEXT`/`G_EDIT`, `G_USERDEF`), not the whole AES.
4. **Port interface (`aesk_port.h`, about 30 functions):** window, surface, input events, timers,
   clipboard, file dialogs, fonts. GemX's port calls the AES/VDI directly. Windows follows right
   after, then Linux and the web, as thin ports. This is not a full AES emulator: the library
   uses only the calls it needs.
5. **Canvas:** the widgets draw on the VDI, so they look like GEM. `TCanvas`, `TPaintBox` and
   `TImage` draw with cairo, which GemX already has (anti-aliasing, curves, images).
6. **Descriptors:** `ncdesc.c` moves into this repository and becomes the one source of truth.
   `ncompgen` writes the C header (`aeskit.h`), the Pascal units and the Basic tables from it.
7. **Library:** `libaeskit.so.0` on GemX (x64, arm64, arm32), static for the host ports. Named
   `aeskit` for now; the name is open.

### Phases

| Phase | Content | Done when |
|-------|---------|-----------|
| A0 | Audit: VCL widgets we lack (`ncdesc.c` against the VCL's palette; ListView, for one, is not in my notes), which NAppGUI calls each app uses (including the non-GUI libraries), the port interface | a gap list and a port list, agreed |
| A1 | Core, port interface, GemX port, form, label, button, edit, check box, radio button, panel | a C form runs in GemX's QEMU gate |
| A2 | Windows port, so NappBuilder can be developed on the PC | A1's test form runs on Windows |
| A3 | The rest of Standard, Additional and Win32 widgets: lists, combo, grids, tree view, tabs, splitter, calendar, date picker, colour box, rich edit, tool bar, status bar, menus, timers, dialogs, image list, action list | `ncdesc.c`'s whole table runs; the form designer paints with the same code |
| A4 | `NCtl` run time on the library; NappBasic and NappPascal run on it | the existing Pascal (80), Basic and `compsc` tests pass without NAppGUI |
| A5 | Canvas, UTF-8 text and fonts, clipboard, printing, languages (the `.msg` packs and the AES's relabel) | the apps' needs are covered |
| A6 | Port the ten NAppGUI apps, NappBuilder's IDE, the AbiWord proof; Linux and web ports | no program links NAppGUI |
| A7 | Remove NAppGUI: `gem/nappgui`, NappAES, the recipes, NappBuilder's NAppGUI builds | nothing refers to it |

### Order of work

C is the API of phases A1 to A3. Pascal and Basic need no phase of their own for widgets: they are
generated bindings plus the existing binder, tested in A4. Atari dialects are the compilers' work,
not the library's; the Pure C profile reaches the AES directly, as it does now.

### Decisions I recommend

- **Platforms:** a port interface with Windows right after GemX, not GemX only.
- **Widgets:** simple ones are AES objects, complex ones are `G_USERDEF` objects drawing through
  the VDI (user's choice, 2026-12-02).
- **Drawing:** the VDI for widgets, cairo for the canvas.
- **Order:** A0 first, because the gap list and the apps' NAppGUI calls decide the size.
- **Size:** NappAES, the backend and the components are about 32,000 lines today. I expect the new
  library to land in the same order of magnitude; that is an estimate, to be redone after A0.

## Earlier decision this replaces

On 2026-11-17 the user decided NAppGUI stays in GemX. This proposal reverses that, on the user's
word of 2026-12-02: NAppGUI is dropped at the end, once nothing needs it.
