# A0: what our programs use of NAppGUI (audit, 2026-12-02)

Read-only audit. No build was run and no program source was touched. Numbers come from a script that
(1) read the declared function and macro names of NAppGUI's installed headers
(D:/claudelocal/nappgui-llvm/x64/Release/inc: gui, draw2d, osapp, osgui, inet, encode, geom2d, osbs,
core, sewer, ogl3d), (2) stripped comments and string literals from each program's sources, and
(3) counted every call `name(` whose name is one of those. Calls inside string literals (code that a
generator emits) are counted apart and marked "emitted". Names the program defines itself are removed
(this is why the IDE's own `json_*` is not counted as NAppGUI's `encode`). Sizes are raw lines of
`.c .h .inl .hxx .cxx .cpp` files in the program's own directories (no third-party trees).
Counts are calls, not distinct functions, unless it says "distinct". `nlib/` appears nowhere in any
source (no program includes it).

Programs audited: 17. NappBuilder (IDE with its run-time layer), NappPascal glue, 12 GemX apps
(activity, archives, calendar, contacts, movies, music, netsurf, notepad, notes, preview, reminders,
screenshot), Mentor, cCOP, the AbiWord proof. `pimui` (GemX shared sync dialog) is a module linked
by calendar, contacts and reminders; its numbers are inside theirs in the tables.

Sources found:

| Program | Path | Found |
|---|---|---|
| NappBuilder | D:/claudelocal/wt/NappBuilder-components/src/{ide,nbgui,ncomp,nform,nbrt,nappbasic} | yes |
| NappPascal | D:/claudelocal/wt/NappBuilder-pascal/src/{npgui,nprt,nappascal,bgi} (same tree plus P-steps; its ide/nbgui/ncomp/nform are supersets of the components branch) | yes |
| GemX apps | D:/claudelocal/wt/GemX/apps/* (nothing else in GemX outside gem/nappgui, gem/lib/nappaes includes NAppGUI; cli, recipes, gem/desktop etc. do not) | yes |
| Mentor | C:/Users/panos/ClaudeSpace/Mentor (same sources as D:/claudelocal/wt/Mentor) | yes |
| cCOP | C:/Users/panos/ClaudeSpace/cCOP (web branch worktree wt/cCOP-web is not on disk) | yes, main only |
| AbiWord proof | D:/claudelocal/wt/AbiWord-NAppGUI (front end in src/af, src/wp `nappgui` folders) | yes |

## 1. Per program

How NAppGUI is reached, three ways:
- direct calls (IDE, GemX apps, cCOP, Mentor's C, AbiWord);
- through the NCtl run time (nbgui + ncomp + npgui): every NappBasic and NappPascal program links
  `-lnpgui -lnbgui -lncomp -lnprt -lnbrt` (BASIC: `-lnbgui -lncomp -lnbrt`), see builder.c lines 893-909;
  the compilers themselves (nappbasic 16,332 lines, nappascal 25,080, nbrt 9,840, nprt 7,306, bgi 5,288)
  call NAppGUI zero times;
- through generated C: `nformgen.c` writes NAppGUI calls from `.nform` files (Mentor's two forms).

### 1.1 NappBuilder (components branch; pascal branch in brackets)

| Module | Lines (files) | gui | draw2d | core | sewer | geom2d | osbs | osapp | Role |
|---|---|---|---|---|---|---|---|---|---|
| ide | 15,835 (39) [17,994 (41)] | 635 | 321 | 2,373 | 95 | 52 | 37 | 8 | the IDE: windows, menus, listbox/tableview/tabs/splitview, form designer, LSP/DAP/gdb/remote, project |
| nbgui | 3,330 (4) [3,604 (6)] | 218 | 39 | 33 | 9 | 2 | 2 | 3 | NCtl: BASIC/Pascal control access, graphics view (nbdraw.c), dialogs |
| ncomp | 11,550 (10) [11,613] | 298 | 180 | 17 | 0 | 8 | 2 | 0 | component run time; 5,377 lines are generated `ncompc.h` (5,384 in pascal), 982 `ncdesc.c` is a data table, so about 5,190 are code |
| nform | 6,460 (7) [7,012 (9)] | 223 +148 emitted | 17 +20 emitted | 1,226 +77 | 60 | 11 | 0 | 0 +3 | `.nform` parser, C generator, form builder (nformgui.c); [nfplace.c: positions to layouts for importers] |
| nbrt | 9,840 (16) | 0 | 0 | 0 | 0 | 0 | 0 | 0 | BASIC run time: no NAppGUI |
| nappbasic | 16,332 (14) | 0 | 0 | 0 | 0 | 0 | 0 | 0 | compiler: emits C for nbrt, no NAppGUI |
| tests | 2,880 (11) | 50 | 0 | 754 | 38 | 2 | 7 | 7 | editdemo, lsptest, ... |
| web (html/js/py) | 303 | n/a | n/a | n/a | n/a | n/a | n/a | n/a | NAppGUI-Web shell pages |

Total C of the program: 63,347 lines (57,970 without generated `ncompc.h`); 31,798 of them (ide, nbgui, ncomp
minus the generated header, nform) are in the four modules that touch NAppGUI. Pascal-branch glue: npgui 1,768 lines (3 files:
npgui.c, npcanvas.c, npgui.h): gui 88, draw2d 84, core 8, osapp 3.

Widgets and calls, NappBuilder IDE+runtime (counts of prefix calls, code plus emitted):
button 86, label 65, edit 68, combo 18, popup 59, listbox 102, slider 11, progress 5, updown 4,
textview 24, tableview 25 (plus `tableview_tree` in tree mode, ftree.c: the IDE's only tree), splitview 28,
tabs 35, imageview 12, webview 5, line 5; layout 314, cell 20, panel 67, window 88, menu+menuitem 48,
view 124, guicontrol 154 (the generic NCtl access), draw 404, font 77, image 26, color 70, comwin 8,
gui_ 100, osapp 13.
- draw2d: contexts only inside `view_OnDraw` handlers; fonts (font_system, font_regular_size, font_height,
  font_extents), images (image_from_file/data/pixels, image_copy), line dash, rounded rectangles, polygons,
  text trim/align. No gradients (`draw_fill_linear` 0), no arcs/bezier, no printing (`dctx_*` only npgui: 2 bitmap/image).
- The big custom painters: ide/fpaint.c 843 lines (238 draw2d calls, the form designer's surface),
  ide/fcanvas.c (43), ncomp/ncdraw.c 2,196 lines (178 draw2d + 94 gui; draws the 12 "drawn" components:
  picture, shape, bevel, header, string grid, draw grid, tree view, value list, month calendar, colour
  box, date-time picker, plain view), nbgui/nbdraw.c 1,590 lines (79 gui + 41 draw2d: BASIC graphics view).
- Layout: layout_ 314 + cell_ 20 calls. The `.nform` format itself is a layout/cell grid
  (nform.c parse; nformgen emits 36 more layout calls); `.nform` files in the pascal tree: 26, `.frm` 12,
  `.dfm` 2, `.bas` 67, `.pas` 161 (examples and tests that go through this layer).
- i18n: gui_text 35 calls (IDE only; 197 over all programs), gui_respack 1, gui_language 2; IDE strings in
  src/ide/res/res_ide/strings.msg (290 lines) plus el_gr/strings.msg; `TC()` 0.
- Threads: osbs bthread_create/wait/close 3 each, bmutex 10 lock + 10 unlock + 3 create/close, heap_start_mt 3,
  osapp_task 1 (ide module). Sockets: none through NAppGUI (inet 0); remote.c/rpc.c talk to the debugger and the remote GemX over plain OS calls (12 calls matching socket/connect/send/recv).
- Native escapes: sciedit_win.c embeds Scintilla as a Win32 child of a `View` via `view_native` and
  `guicontrol_get_window` (796 lines, Windows only); nbdraw.c has a GTK branch (`view_native` to GtkWidget).
  gdbproxy_win.c (1,241) and run_win.c (391) are plain Win32, not NAppGUI.
- Builder: builder.c lines 49-81 hold the link lines that put NAppGUI's osapp, gui, osgui, ogl3d, draw2d, geom2d,
  inet, encode, core, osbs, sewer into every program the IDE builds (all targets); i_WEB_JS lists the Web
  backend's JS libs.
- Distinct NAppGUI functions: ide 320, nbgui 132, ncomp 157, nform 274 (incl. emitted).

### 1.2 NappPascal glue

npgui.c + npcanvas.c + npgui.h = 1,768 lines, 106 distinct functions. gui 88, draw2d 84, core 8, osapp 3.
button 6, label 3, edit 3, combo 7, popup 7, listbox 11, progress 1, textview 4, imageview 1, layout 16,
panel 4, window 19, view 2, draw 36 (+ dctx 4), image 25, color 10, font 7, pixbuf 2. TCanvas lives in
npcanvas.c (draw_, image_, pixbuf_, dctx_bitmap/dctx_image). Everything else goes through nbgui's
`nbbind.c` (502 lines, in nbgui above). No i18n, no threads, no files through NAppGUI.

### 1.3 GemX apps (apps/*, one `.c` each unless noted; all NAppGUI libs come from gem/nappgui)

| App | Lines | gui | draw2d | core | osapp | geom2d | Notes |
|---|---|---|---|---|---|---|---|
| activity | 573 | 117 | 0 | 22 | 4 | 3 | tableview 18, layout 28 |
| archives | 564 | 76 | 0 | 12 | 12 | 2 | progress 4, osapp_argv 4 |
| calendar (+pimui) | 1,061 (+312) | 251 (+85) | 56 | 33 (+2) | 7 | 5 | layout 89, edit 23, month grid drawn with draw 29, font 13, color 14 |
| contacts (+pimui) | 666 | 187 | 0 | 21 | 6 | 3 | edit 39, layout 58 |
| movies | 531 | 106 | 11 | 22 | 6 | 3 | slider 7, view 7, draw 6, image 3 |
| music | 798 | 109 | 0 | 29 | 6 | 2 | tableview 20, slider 7 |
| netsurf (2 files) | 607 | 85 | 1 | 30 | 8 | 4 | view 19 (page bitmap in a View), cell 1, edit 4 (URL bar) |
| notepad (9 files) | 3,351 | 220 | 1 | 42 | 6 | 5 | tabs 10, menu 27, view 23; 1,502 notepad.c + 1,412 Scintilla platform layer (PlatGemX.cxx 884, ScintillaOT.cxx 528) |
| notes | 707 | 132 | 3 | 14 | 6 | 3 | listbox 12, edit 10 |
| preview | 561 | 114 | 17 | 23 | 6 | 5 | view 10, image 6, draw 8 |
| reminders (+pimui) | 596 | 189 | 2 | 18 | 4 | 3 | layout 66, listbox 14, popup 7 |
| screenshot | 340 | 77 | 0 | 10 | 8 | 1 | popup 4 |
| pimui (module) | 312 (2 files) | 85 | 0 | 2 | 0 | 2 | account/sync dialog, one pthread_create (not NAppGUI) |
| webt (test) | 56 | 15 | 0 | 5 | 4 | 2 | webview 3: tests/nappgui/webt |
| all apps (12 + pimui) | 10,979 | | | | | | |

Per-widget prefix counts for all 17 programs (Mentor's layout is 0 because its GUI is
`.nform`-generated; the form has 5 layouts and 6+11 widgets). pimui is merged into calendar, contacts, reminders.

| program | button | label | edit | combo | popup | listbox | slider | progress | updown | textview | tableview | splitview | tabs | imageview | webview |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| NappBuilder IDE+runtime | 86 | 65 | 68 | 18 | 59 | 102 | 11 | 5 | 4 | 24 | 25 | 28 | 35 | 12 | 5 |
| NappPascal glue | 6 | 3 | 3 | 7 | 7 | 11 | 0 | 1 | 0 | 4 | 0 | 0 | 0 | 1 | 0 |
| activity | 8 | 8 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 18 | 0 | 0 | 0 | 0 |
| archives | 5 | 8 | 0 | 0 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| calendar | 17 | 19 | 34 | 0 | 9 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| contacts | 13 | 10 | 50 | 0 | 0 | 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| movies | 9 | 6 | 0 | 0 | 0 | 0 | 7 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| music | 10 | 6 | 0 | 0 | 0 | 0 | 7 | 0 | 0 | 0 | 20 | 0 | 0 | 0 | 0 |
| netsurf | 3 | 4 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| notepad | 13 | 6 | 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 0 | 0 |
| notes | 8 | 8 | 10 | 0 | 0 | 12 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| preview | 8 | 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| reminders | 21 | 12 | 30 | 0 | 7 | 14 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| screenshot | 9 | 8 | 0 | 0 | 4 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Mentor | 9 | 8 | 7 | 0 | 4 | 0 | 0 | 0 | 0 | 10 | 0 | 0 | 0 | 0 | 0 |
| cCOP | 12 | 7 | 3 | 0 | 8 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| AbiWord proof | 5 | 6 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| programs using | 17 | 17 | 11 | 2 | 7 | 6 | 3 | 3 | 1 | 3 | 3 | 1 | 2 | 2 | 1 |
| total calls (pimui once) | 232 | 185 | 200 | 25 | 98 | 154 | 25 | 10 | 4 | 38 | 63 | 28 | 45 | 13 | 5 |

| program | layout | cell | panel | window | menu+item | view | draw+dctx | font | image | color | comwin | gui_ | osapp |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| NappBuilder IDE+runtime | 314 | 20 | 67 | 88 | 48 | 124 | 404 | 77 | 26 | 70 | 8 | 100 | 13 |
| NappPascal glue | 16 | 0 | 4 | 19 | 0 | 2 | 40 | 7 | 25 | 10 | 0 | 0 | 2 |
| activity | 28 | 0 | 4 | 21 | 13 | 0 | 0 | 0 | 0 | 0 | 0 | 11 | 3 |
| archives | 15 | 0 | 4 | 16 | 12 | 0 | 0 | 0 | 0 | 0 | 0 | 12 | 11 |
| calendar | 118 | 0 | 10 | 54 | 18 | 8 | 29 | 13 | 0 | 14 | 2 | 38 | 6 |
| contacts | 87 | 0 | 8 | 44 | 17 | 0 | 0 | 0 | 0 | 0 | 2 | 28 | 5 |
| movies | 25 | 0 | 4 | 20 | 15 | 7 | 6 | 0 | 3 | 2 | 1 | 11 | 5 |
| music | 18 | 0 | 2 | 16 | 15 | 0 | 0 | 0 | 0 | 0 | 1 | 13 | 5 |
| netsurf | 15 | 1 | 2 | 13 | 15 | 19 | 1 | 0 | 0 | 0 | 1 | 4 | 7 |
| notepad | 49 | 0 | 8 | 42 | 27 | 23 | 1 | 0 | 0 | 0 | 2 | 28 | 5 |
| notes | 38 | 0 | 4 | 22 | 15 | 0 | 0 | 3 | 0 | 0 | 0 | 12 | 5 |
| preview | 33 | 0 | 4 | 19 | 16 | 10 | 8 | 0 | 6 | 3 | 1 | 13 | 5 |
| reminders | 95 | 0 | 8 | 43 | 17 | 0 | 0 | 0 | 0 | 2 | 0 | 24 | 3 |
| screenshot | 20 | 0 | 2 | 11 | 12 | 0 | 0 | 0 | 0 | 0 | 0 | 11 | 7 |
| Mentor | 0 | 0 | 4 | 16 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 2 |
| cCOP | 35 | 0 | 4 | 15 | 18 | 17 | 58 | 17 | 4 | 4 | 0 | 0 | 3 |
| AbiWord proof | 15 | 0 | 4 | 22 | 16 | 25 | 2 | 0 | 2 | 0 | 2 | 1 | 8 |
| programs using | 16 | 2 | 17 | 17 | 15 | 9 | 9 | 5 | 6 | 7 | 9 | 14 | 17 |
| total calls (pimui once) | 863 | 21 | 135 | 437 | 274 | 235 | 549 | 117 | 66 | 105 | 20 | 288 | 95 |

(`gui_` is the generic prefix: gui_text 197 calls in 13 programs, gui_language 14, gui_respack 14,
gui_alt_color/label_color/view_color/border_color for the theme.)

Common GemX app pattern (all 12): `osmain_sync` entry, `osapp_menubar`, `osapp_argc/argv`, `gui_respack`
+ `gui_language`, one `Window` with one `Panel` and a layout (layout_create, layout_label/button/edit,
layout_hmargin/vmargin/hsize/hexpand), a menu bar (menu_create, menu_add_item, menuitem_*; 12 to 27 calls each),
`window_modal`/`window_stop_modal` for dialogs (`window_defbutton`), events through `listener()` and
`Event` (`event_params`, `event_sender`, `unref`). i18n: one `strings.msg` per app (13 packs, 467 lines
for the 12 apps+pimui: 16 to 86 lines each) and 44 `.po` files per app. No app uses threads,
sockets or inet via NAppGUI; files are plain stdio (notepad 14 raw file calls, netsurf 4, notes 4).

### 1.4 Mentor (1,753 lines, 11 files, plus 2 `.nform` of 50 lines)

gui 59, core 314, sewer 13, osbs 6, osapp 3, geom2d 1 (Mentor's `json.c` 477 lines is its own).
Direct GUI calls: window 16, textview 10 (`textview_printf/writef/scroll_caret`), button 9, label 8,
edit 7, popup 4, panel 4. The window itself comes from `.nform` (`nformgen`: 5 layouts, 1 textview,
2 edits, 6 buttons, 6 labels, 2 popups), not counted above. core is mostly String/Stream building the API JSON:
tc 54, stm_writef 34, str_destroy 32, str_c 21, str_equ_c 19, str_printf 16, str_destopt 13, arrpt 29,
heap_new0/delete 11. Threads: bmutex create/close/lock/unlock 6 and `osapp_task` 1 (posts the streamed
answer to the GUI thread); HTTP is WinInet in net_win.c (93 lines; it includes NAppGUI's core strings and heap), the key in keystore_win.c
(Credential Manager). No i18n (strings hard-coded English).

### 1.5 cCOP (5,490 lines, 23 files)

gui 119, draw2d 83, core 44, geom2d 6, osapp 4. mapview.c 1,234 lines is a custom View (`view_` 17: OnDraw,
OnDown/OnUp/OnDrag/OnWheel/OnSize/OnMove/OnKeyDown) with draw 58 (rect, line, text, image, circle, dash,
font 17). Menu 18, button 12, popup 8, edit 3, layout 35. Own, not NAppGUI: HTTP through WinHTTP
(net_win.c 374) and Emscripten (net_web.c 443), threads in plat_win.c/plat_posix.c (CreateThread, pthread_create). `listener` 20 calls
and unref 13. No i18n. A web build (NAppGUI-Web) exists on another branch.

### 1.6 AbiWord proof (2,304 lines C++, 31 files, plus 165 lines of patches)

gui 99, core 20, osapp 9, geom2d 6, draw2d 4. NAppGUI is only the shell: `Window` 22, `View` 25
(draw is done by AbiWord's Cairo into its own image surface; NAppGUI blits: draw 2, image 2), menu bar built at run
time from AbiWord's menu tables (menu 8, menuitem 8, dynamic check/gray state), comwin open/save 2, layout 15,
osapp 8 (`osapp_open_url`, argc/argv, menubar). Native escape: `view_native` + `SetWindowSubclass`
(xap_NappTextInput_win.cpp) for IME text input (a gemx variant exists). Largest files: xap_NappFrameImpl.cpp 384,
gr_NappGraphics.cpp 207, ap_NappFrame.cpp 162.

## 2. Cross-program summary

17 programs (pimui counted inside its three apps). "calls" is the total over all programs (pimui once).
VCL names are Delphi's.

| NAppGUI module / feature | Programs | Calls | Nearest VCL | Recommendation |
|---|---|---|---|---|
| gui: window (create, title, origin, show/hide, modal, defbutton, OnClose, focus) | 17 | 437 | TForm (ShowModal, Position, DefaultButton via ModalResult) | replace by VCL |
| gui: panel | 17 | 135 | TPanel | replace by VCL |
| gui: layout + cell (grid with margins, expand, halign/valign, hsize) | 16 (17 with Mentor's generated) | 884 | TGridPanel/TFlowPanel, Align/Anchors, Margins, AlignWithMargins | replace by VCL: needs one grid container (TGridPanel with expand rows/columns); the largest single API (layout_create 121, layout_layout 71, vmargin 69, hmargin 69, hsize 46, hexpand 37) |
| gui: button (push, check, radio, state, tag, OnClick) | 17 | 232 | TButton, TCheckBox, TRadioButton | replace by VCL |
| gui: label (text, multiline, colour) | 17 | 185 | TLabel, TStaticText | replace by VCL |
| gui: edit (text, password, multiline, OnFilter/OnChange) | 11 | 200 | TEdit, TMemo, TMaskEdit | replace by VCL |
| gui: popup | 7 | 98 | TComboBox (csDropDownList), TRadioGroup | replace by VCL |
| gui: combo | 2 | 25 | TComboBox | replace by VCL |
| gui: listbox (add_elem 30, select 21, OnSelect) | 6 | 154 | TListBox, TCheckListBox | replace by VCL |
| gui: slider, progress, updown | 3, 3, 1 | 25, 10, 4 | TTrackBar, TProgressBar, TUpDown | replace by VCL |
| gui: textview (printf/writef, scroll_caret, wrap) | 3 | 38 | TMemo, TRichEdit | replace by VCL |
| gui: tableview (columns, OnData virtual rows, header click, select, tree mode 1) | 3 | 63 | TListView (vsReport, OwnerData), TStringGrid, TTreeView | replace by VCL (virtual list view; tree for the IDE's ftree.c) |
| gui: splitview | 1 (IDE) | 28 | TSplitter + panels | replace by VCL |
| gui: tabs | 2 (IDE, notepad) | 45 | TPageControl, TTabControl | replace by VCL |
| gui: imageview | 2 | 13 | TImage | replace by VCL |
| gui: webview | 1 (IDE; webt test) | 5 | TWebBrowser | none: needs a replacement (or drop, nothing ships it) |
| gui: menu, menuitem (submenu, key, state, separator, OnClick) | 15 | 274 | TMainMenu, TPopupMenu, TMenuItem (ShortCut, Checked, Enabled) | replace by VCL |
| gui: view (custom drawn: OnDraw 18, OnDown/Up/Drag/Move/KeyDown/Wheel/Size, scroll, content_size, viewport, update 54) | 9 | 235 | TPaintBox, TCustomControl (OnPaint, OnMouseDown..., Invalidate), TScrollBox | replace by VCL: the G_USERDEF path in the proposal |
| gui: scrollbar widget | 0 (none exists in NAppGUI; scrolling is `view_scroll*` 16 calls in 6 programs) | 0 | TScrollBar | replace by VCL (only where Views scroll) |
| gui: comwin (open_file 13, save_file 7) | 9 | 20 | TOpenDialog, TSaveDialog | replace by VCL |
| gui: guicontrol (generic handle access) | 2 (NCtl layer) | 154 | TControl | none: vanishes with the NCtl layer |
| gui: gui_text / gui_respack / gui_language, .msg packs | 13 | 197 + 14 + 14 | resourcestring, none for .msg | replace by libc or a small helper: a `tr()` with the existing .msg files (or gettext on `.po`) |
| gui: theme colours (gui_alt_color 23, label 15, view 11, border 11) | 2 | 60 | clBtnFace, clWindow, TColor | replace by VCL |
| gui: line (hline/vline) | 1 | 5 | TBevel, TShape | replace by VCL |
| draw2d: draw_* (rect 94, fill_color 77, line 65, text 30, circle, polygon, rndrect, dash, clear) | 9 | 549 | TCanvas (Pen, Brush, Rectangle, LineTo, TextOut, Polygon, RoundRect, Ellipse) | replace by VCL |
| draw2d: font_* (system, regular_size, height, extents, destroy) | 5 | 117 | TFont, Canvas.TextWidth/Height | replace by VCL |
| draw2d: image_* (from_file, from_data, from_pixels, copy, pixels) | 6 | 66 | TPicture, TBitmap (LoadFromFile) | replace by VCL; stb_image already in the tree |
| draw2d: color_* (rgb 67, gray 34, rgba) | 7 | 105 | TColor, RGB() | replace by VCL |
| draw2d: dctx (bitmap, image), pixbuf | 2 (npgui, 1 in netsurf) | 6 | TBitmap.Canvas | replace by VCL |
| draw2d: gradients, arc, bezier, text path, printing | 0 | 0 | TCanvas.GradientFill, Printer | drop (unused) |
| osapp: osmain_sync/osmain, osapp_finish, osapp_menubar, argc/argv | 17 | 95 | TApplication (Run, Terminate, ParamStr, ParamCount, Menu) | replace by VCL |
| osapp: osapp_task (worker to GUI thread) | 2 (IDE, Mentor) | 2 | TThread.Synchronize / Queue | replace by libc or a small helper (post to the AES message loop) |
| osapp: osapp_open_url | 1 (AbiWord) | 1 | ShellExecute helper | replace by a small helper |
| geom2d: s2df, v2df, r2df (+ r2d_containsf, t2d) | 17 | 129 | TSize, TPoint, TRect | replace by libc or a small helper: plain structs |
| core: event/listener/Event (event_params 96, listener 163, event_sender 25, event_result 16) | 17 | about 300 | TNotifyEvent, method pointers | replace by a small helper: one function-pointer type + a user-data pointer |
| core: unref, heap_new0/heap_delete | 16 | 255 + 109 | none | replace by libc: calloc/free, drop unref |
| core: String (str_, tc, stm_, Stream, hfile_) | 2 (IDE, Mentor) | about 2,970 | System.AnsiString, TStringBuilder, TStringStream | keep as a library until later (see part 3) |
| core: arrpt_/arrst_ dynamic arrays | 3 (IDE 2 modules, Mentor; apps 2 calls each) | 692 | TList, TStringList | keep as a library until later, then replace by a small macro vector |
| sewer: cassert_no_null, bstd_printf, bmem_*, ptr_assign, blib_getenv | 2 | 182 | none | replace by libc: assert, printf, memcpy, getenv |
| osbs: bmutex, bthread, btime_now, bfile_dir_exec, log | 2 (IDE, Mentor) | 47 | TThread, TCriticalSection | replace by libc (pthreads in llvm-mingw) or a small helper |
| inet (http) | 0 | 0 | n/a | drop |
| encode (json, base64, url) | 0 (hits come from IDE's own json.h) | 0 | n/a | drop |
| osgui (os* control layer), ogl3d | 0 | 0 | n/a | drop |
| view_native / native HWND | 2 (IDE Scintilla, AbiWord IME) | 4 | TWinControl.Handle | none: needs a replacement (Windows-only embedding path in AESVCL; GemX does it differently) |

Totals of the API actually used (excluding tests): gui 337 distinct functions (3,550 calls), draw2d 50
(839), core 114 (4,388), osapp 9 (112), geom2d 6 (127), sewer 13 (182), osbs 9 (47). Of the 337 gui functions,
51 are used by 10 or more programs, 81 by 5 or more, 166 by exactly one. That is the real port target: about 80
functions cover every GemX app.

## 3. NAppGUI's non-GUI libraries still needed

Used by 2 programs only; the other 15 use core merely for events, heap and `unref`.

core (NappBuilder 3,649 calls of the 4,388 in total, mostly ide and nform; Mentor 314):
- Strings: `tc` (String to char*, 886), `str_destroy` 377, `str_printf` 231, `str_c` 165, `str_equ_c` 114,
  `str_destopt` 99, `str_equ` 61, `str_upd` 37, `str_len` 35, `str_copy` 31, `str_cn` 29,
  `str_empty` 26, `str_is_sufix` 19, `str_filename` 16, `str_len_c` 15, `str_str` 12 (1,351 `str_` calls). Type `String` appears
  753 times in IDE+nform code.
- Streams: `stm_writef` 284, `stm_printf` 214, `stm_close` 39, `stm_memory` 35, `stm_str` 26, `stm_write` 22,
  `stm_token_lexeme` 20 (the `.nform` lexer) (682 `stm_` calls). Type `Stream` 104.
- Arrays: `arrpt_end` 94, `arrpt_foreach_const` 83, `arrpt_append` 78, `arrpt_destroy` 49, `arrpt_create` 47,
  `arrpt_size` 40, `arrpt_get_const` 22; `arrst_get_const` 45, `arrst_end` 40, `arrst_foreach_const` 39,
  `arrst_size` 28, `arrst_get` 15, `arrst_create` 13.
- Files: `hfile_exists` 22 (52 `hfile_` calls: from_string, string, dir_create, buffer, appdata); Buffer 9 calls.
- Event plumbing (all 17): `listener` 163, `event_params` 96, `event_sender` 25, `event_result` 16, `unref` 255,
  `heap_new0` 59, `heap_delete` 50.
- Not used anywhere: regex, sets, trees (`setst/rbtree/treest`), `bhash`, `dbind`, `respack` (only
  `gui_respack`), `keybuf`, `clock`, `date`, `tfilter`.

sewer (IDE, nform, Mentor): `cassert_no_null` 93, `bstd_sprintf` 26, `cassert` 23,
`ptr_assign` 9, `cassert_default` 6, `bmem_zero` 6, `bmem_copy_n` 6, `blib_getenv` 6, `unicode_convers` 2.

osbs (IDE, Mentor): `bmutex_lock` 12, `bmutex_unlock` 12, `bmutex_create` 4, `bmutex_close` 4, `btime_now` 5,
`bthread_create/wait/close` 3 each, `bfile_dir_exec` 1 (tests also `bthread_sleep`, `log_printf/log_output`).

geom2d (17): `s2df` 53 (13 programs), `v2df` 44 (16), `r2df` 26 (IDE 24, cCOP 2), `r2d_containsf` 2, `t2d_scalef`,
`t2d_movef`.

osapp lifecycle (17): `osapp_finish` 36, `osapp_menubar` 23, `osapp_argv` 17, `osapp_argc` 16, `osmain_sync` 14,
`osmain` 2, `osapp_task` 2, `osapp_open_url` 1.

Not used by any program: `inet` (http requests), `encode` (json/base64/url), `ogl3d`, `osgui` directly,
`nlib`. The IDE and Mentor have their own JSON; cCOP and Mentor their own HTTP (WinHTTP, WinInet, Emscripten).

## 4. The five hardest to port

1. NappBuilder IDE (ide 15,835 lines). 635 gui + 321 draw2d + 2,373 core calls, 320 distinct functions, the
   most of any program. The form designer paints itself (fpaint.c 843 lines with 238 draw2d calls, fcanvas.c);
   it needs listbox, tableview in tree mode, splitview, tabs, popup and layout in one window; the editor is
   Scintilla embedded in a `View` through `view_native` (Win32, 796 lines); threads (`bthread`, 13 mutex
   calls, `osapp_task`); core's String/Stream/array are on nearly every line (1,200 `str_` and 632 `stm_` calls over ide and nform),
   so dropping NAppGUI means supplying those too; and builder.c links NAppGUI's libraries into everything
   it builds for every target.
2. The NCtl run-time layer (nbgui 3,330 + ncomp run time about 4,750 lines + nformgui 923 + npgui 1,768, about
   10,800 lines). Every NappBasic and NappPascal program goes through it. It maps 62 components onto about
   28 control kinds (NC_KIND_1..28), 12 of them hand-drawn (ncdraw.c 2,196 lines: 94 gui + 178 draw2d),
   plus BASIC graphics (nbdraw.c 1,590) and TCanvas (npcanvas). This is the VCL layer itself, so AESVCL
   replaces rather than ports it; the hard part is the `.nform` layout/cell model (layout_ 314, cell_ 20, 36
   more emitted, 26 `.nform` files, importers' nfplace.c) against VCL's absolute positions and Align.
3. AbiWord proof (2,304 lines C++). Needs a C++ build, a View that hands out raw key and mouse events and
   an IME text path (`view_native` + `SetWindowSubclass` on Windows, a separate gemx file), a menu bar
   rebuilt from AbiWord's tables with live check/gray state, and Cairo-into-a-View blitting. It depends on
   behaviour NAppGUI gives for free (View key/char events, modal message boxes, open/save dialogs).
4. cCOP (5,490 lines). The heaviest draw2d use per line (83 calls, 58 draw, font 17, image 4; dash lines, rounded
   rectangles, text trimming) inside one 1,234-line custom View with drag, wheel, key and size events and
   scrolling, plus 18 menu calls, 8 popups; its own platform layers (HTTP, threads) are separate, and a
   NAppGUI-Web branch exists, so a replacement must also exist on the Web target.
5. GemX notepad (3,351 lines C and C++). Tabs (10), 27 menu calls, `View` 23, 49 layout calls, comwin
   open/save, and a 1,412-line Scintilla platform layer (PlatGemX.cxx, ScintillaOT.cxx) sitting on a
   `View` with font handling (`Font` type 25 uses) and clipboard. Runner-up: calendar (1,061 lines, 251 gui
   + 56 draw2d calls, layout 118 with pimui); it is dense but mechanical (layouts, edits, a drawn month grid).

Mechanical ports (not on the list): activity, archives, screenshot, notes, preview, movies, music, netsurf,
contacts, reminders (each 76 to 251 gui calls, window plus panel plus layout plus menus plus one list),
Mentor (4 widget kinds, mostly String/Stream/JSON work), pimui, the NappPascal glue.
