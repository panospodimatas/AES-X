# A1 report (2026-12-02)

A1 makes GemX's AES and VDI run on Windows with native windows (A1a) and native drawing (A1b). The code is in
`spike\`; `build.ps1` builds it, `test.ps1` tests it.

## A1a: the AES's server for Windows (`spike\aes_win.c`)

libaes (GemX's, unchanged apart from four small patches applied by `build.ps1`) asks its server through
`gemsys_ask()`/`gemsys_wait()`; `aes_win.c` is that server, in the program's own process.

- **Windows:** each AES window is a native Win32 window with the native frame (S2). AES coordinates are
  Windows screen coordinates less the virtual desktop's origin; the framebuffer is the virtual desktop's size,
  and each window shows its work area's rectangle of it. `wind_calc` counts the native frame and menu.
- **Events:** `evnt_multi` (keys, buttons, rectangles, timer, messages) on the Win32 message loop; `WM_REDRAW`,
  `WM_CLOSED`, `WM_SIZED`, `WM_MOVED` (the pixels moved with the window), `WM_NEWTOP`, scroll bars as GEM's
  arrows and sliders.
- **The menu bar:** native menus built from libaes's flattened copy; `MN_SELECTED` as GEM sends it.
- **Dialogs, alerts, pop-ups:** what libaes draws on the screen in no window (`form_dial`, `form_alert`,
  `menu_popup`) is shown by a frameless native window at the same place (new server ops 150/151 from
  `aes_screen_keep`/`aes_screen_back`); dialogs and alerts are modal.
- **File selector:** `fsel_input`/`fsel_exinput` are Windows's Open dialog, GEM's path and name back.
- **Scrap:** `scrp_read` is a folder of ours whose `SCRAP.TXT` is the Windows clipboard's text, both ways.
- **Shell:** `shel_write` (launch), `shel_read`, `shel_find`, `shel_envrn`.
- **Cursor:** the AES's mouse forms as Windows cursors.
- **Tests:** `AESW_INJECT` scripts (wait, key, click, move, press, menu, close, file, shot) drive `hello.exe`;
  `test.ps1` checks menus, alerts, a `form_do` dialog, `menu_popup`, the Open dialog and the clipboard.

Patches to libaes (as string replacements in `build.ps1`): pointer-sized `long` fields to `intptr_t`;
`wind_calc` through `aesw_calc`; `aes_screen_keep` takes a kind and tells the server (ops 150/151).

## A1b: the VDI on GDI (`spike\gdi\`)

The user's direction: each OS's native functions under the AES API, as NAppGUI does under its own. GemX's
`libvdi` keeps all of its VDI (attributes, patterns, writing modes, the 269 calls) and draws through 43 of
cairo's calls; `cairo_gdi.c` makes those calls GDI's. Text, which used FreeType and cairo's fonts, is a GDI font
engine (`vditext_head.c` over `gdi_text.c`) with GemX's own bindings appended.

- **Drawing:** paths become polygons and regions; fills are solid or pattern brushes, transparent and XOR
  patterns two raster operations (`D & mask`, `D | colour`; `PATINVERT`); strokes are GDI pens (user dashes);
  the difference operator inverts. Surfaces are DIB sections; the shell's framebuffer is drawn into directly.
- **Fonts:** font 1 is GNU Unifont (private to the program); `vst_load_fonts` adds every TrueType and OpenType
  family Windows has. Metrics follow FreeType's (the hhea ascender and descender), so `vst_height` gives the same
  sizes as on GemX. Antialiased text is ClearType, Windows's own.
- **Result:** `hello.exe` needs only Windows's DLLs and llvm-mingw's `libwinpthread-1.dll` (1.8 MB, from about
  30 MB with cairo's stack). All tests pass. Shapes, frames and colours match the cairo build pixel for pixel;
  Unifont's labels at 13.33 px are a little lighter than FreeType draws them.
- **`-Gfx cairo`** builds the A0 version into `out-cairo\` as the reference.

## Not done yet

- The VDI: GDOS's bitmap fonts (`.FNT`); right-to-left text (FriBidi's reordering); each style of a family as a
  font of its own (`vqt_xname`); NVDI's and SpeedoGDOS's outline and kerning calls (no FreeType face: "none");
  printing (`vdiprint.c`); the difference operator with a colour other than white (an XOR).
- The AES: `shel_write`'s other modes; the print dialog (`pdlg_*`); `fslx_*`; graf's XOR boxes outside the
  program's windows; desk accessories; several programs talking to each other (one program per process here).
- A recipe for the cairo DLLs (only `-Gfx cairo` needs them now).
- The live windows have not been seen from the test sandbox (its desktop is not the user's); run
  `spike\out\hello.exe` to see them.

## Next

A2: the widget core and the simple widgets as AES objects (`doc/proposal.md`).
