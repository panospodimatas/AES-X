# A7: AESXCL on GemX

GemX's apps move from NAppGUI to AESXCL (GemX's X22, D49). A7 is AESXCL built for GemX, over GemX's own
`libaes`, `libvdi` and `libtos`, with GemX's look: its theme, its fonts, its scrap folder, its file selector.
The order agreed with GemX: A7a, A7b, then GemX's TWebBrowser and TCodeEdit (A6g), then A6e/A6f.

| Step | What |
|------|------|
| A7a | **The build.** GemX's `tools/aesxcl.py` (branch `aesxcl` of GemX): `libaesxcl.so.0`, the SDK's headers and commands, the demos, from AES-X at a pinned commit (`git archive` of a clone). The AES's additions AESXCL needs go into GemX's `gem/lib/aes`. `AXTRACE=1` lines for GemX's gate ax0. |
| | **A7a done 2026-12-05.** See below. |
| A7b | **The rest of GemX's side:** a Hint's tool tip drawn (the AES's own window or an overlay); the colour and font dialogs as GemX's AES has them (`colorsel.c`, `fnts.c`); a folder dialog; the canvas's text by the VDI's own font engine (one cache, the same faces as the controls'); a control's `Font` by the VDI's font ids on GemX (A6b's `ax_font.c`); what ax0 finds. |
| | **A7b1 (2026-12-05): ax0's first findings, the tool tip, the dialogs.** See below. **A7b2 (2026-12-05): a control's `Font` by its family on GemX's VDI**; the canvas's text stays FreeType's (see A7b2). **A7b3 (2026-12-06): ax0's second run** (24 of 30): see A7b3. |
| A7c | **Done 2026-12-11** (see below). **TCodeEdit on GemX** (A6g's half for GemX, the user: "start it"): Scintilla drawn by AESXCL itself in the control (GemX has no window of the system's for it), after GemX Notepad's `ScintillaOT.cxx` and `PlatGemX.cxx`; `libaxcode.so.0` beside `libaesxcl`; the demo `CODE.PRG` and ax0's code-edit case. AESBuilder's B10b waits for it. |

## A7a

**GemX's side** (GemX's branch `aesxcl`, `D:\claudelocal\wt\GemX-aesxcl`; GemX's session merges it, gates and pushes):

- `tools/aesxcl.py [lib|sdk|demos|all]`: AES-X's `aesxcl/` at `COMMIT` from a clone (`AESXCL_REPO`, default
  `ClaudeSpace\AES-X`), or a working folder as it is (`AESXCL_TREE`, unpinned). Into `out\gemx\aesxcl`, or
  `AESXCL_BUILD`'s `out` and `obj` (a build apart, which writes nothing of GemX's; `aes` there builds the tree's own
  `libaes` to link with):
  - `lib/libaesxcl.so.0` (`-laesxcl`): AESXCL's C but the Windows files (`*_win.c`) and TCodeEdit (`ax_code.c`, A6g),
    its descriptors (`ncomp/`), form files (`form/`) and C++Builder layer (`cpp/`, libc++). NEEDED: libaes, libvdi,
    libtos, libfreetype, libc++.
  - `include/aesxcl/`: `aesxcl.h`, `aesxcl.hpp`, `aesxcl_comp.hpp`, `vcl.h`, `xfm.h`, `tchar.h` (`axcode.h` with
    TCodeEdit, A6g);
    `bin/aesxcl-cc`, `bin/aesxcl-c++`: `cc`/`c++` with `-I/System/GEM/include/aesxcl ... -laesxcl -laes -lvdi -ltos`.
  - `demos/`: `FORM1.PRG`, `LISTS.PRG`, `LAYOUT.PRG`, `VIEWS.PRG`, `TOOLS.PRG`, `BARS.PRG`, `DATES.PRG`, `CANVAS.PRG`,
    `PAINT.PRG`, `FONTS.PRG`, `RSC.PRG`, `DESC.PRG`, `LANG.PRG` (with `lang/`), `CPPDEMO.PRG` (with `Unit1.dfm`).
- `gem/lib/aes`: the editor object's additions (`aesx_edit.h`'s `edit_x_*`: one line scrolled by pixels, a selection,
  the scrap, a password character, read-only, a field's frame, a hint, alignment: `edit.c`, `editdraw.c`,
  `editint.h` as AES-X's `spike/aesx`), an object's own font and colours (`aes_obfont.h`, its hook in
  `objc.c`'s `draw_one`), and children drawn within their parent's box (`objc.c`'s `draw_tree`, as `objc_find`
  finds them). These were `spike/aesx` and `build.ps1`'s patches; Windows's build still applies them to its copy.

**AES-X's side** (branch `a3`):

- `aesxcl/ax_clip_gemx.c`: the clipboard is GEM's scrap folder as GemX's GTK side has it (`scrp_read`'s folder, else
  `~/.local/share/gemx/clipboard`): `SCRAP.TXT` (UTF-8), `SCRAP.PNG` a picture; written after `scrp_clear`.
- `aesxcl/ax_text_gemx.c`: a canvas's text by FreeType over `/System/Fonts` and `~/Fonts` (a family by name, the
  theme's UI font for none; bold and italic faces, else made), kerned, no shaping; `ax_sys_color` from the theme.
- `aesxcl/ax_look_gemx.c`: GemX's look is its theme, which AESXCL's own drawing follows: no part drawn by the system;
  a picture laid over the screen by its alpha (`vro_cpyfm`, through the AES's clip).
- `aesxcl/ax_gemx.c`: a Hint's tool tip (not drawn yet: A7b).
- `aesxcl/ax_trace.c` (every system): `AXTRACE=1`.
- GemX's messages in AESXCL's loop: `AP_LANG` (the AES has set `LANG`) is `ax_set_language` with its locale: the forms'
  words, then each form's `OnLanguageChange`; `AP_THEME` paints every form again.
- The file selector: GemX's paths (`/`, the filter's pattern, `*` for all).
- `stb_image.h` (and `spike/stb_image_write.h`) are AES-X's own now, not taken from GemX's NAppGUI.
- C++Builder projects: `vcl.h` makes `_tWinMain` the program's `main`, `posix/tchar.h`; a form file beside the program
  by `/proc/self/exe`.

**AXTRACE=1** (stdout, one line each; every system):

```
AESXCL: form Form1 "Notepad" at 120,80 640x480, work 121,100 638x459
AESXCL: control Form1.Button1 TButton "OK" at 300,400 75x25
AESXCL: menu bar "notepad" "File" "Edit" "Help"
AESXCL: click Form1.Button1
AESXCL: hint Form1.Button1 "Saves the file" at 310,440
AESXCL: language "el_GR"
AESXCL: theme TOS4
AESXCL: form Form1 closed
AESXCL: ended
```

A form's controls follow its line when it opens, is sized, or its language changes; places are the screen's. A name
is the form's and the control's; texts are quoted (`\"`, `\\` inside).

**Not yet on GemX** (A7b, A6g): the tool tip drawn; the colour, font and folder dialogs (Execute gives 0); TCodeEdit;
a rich edit; text shaping. Built and linked (`--no-undefined`) against GemX's libraries; run first by GemX's ax0.

## A7b1

ax0's first run on GemX (GemX main 9edf77f, AESXCL 4a595bf): 10 of 24 checks. What it found, and A7b's first parts:

- **Clicks.** AESXCL's loop asked for the buttons with bit 8 of the clicks set (TOS 4's, MagiC's) as "the left or the
  right in its state" (0x102, 3, 3), as Windows's spike AES took it. GemX's AES takes bit 8 as the real AESs do: the
  buttons NOT in the state (WinDom's 258, 3, 0). Asked 3, 3 that way, a press and its release were both "wanted", so
  no press counted while the program waited (only one made before it asked). Now 0x102, 3, 0 (any pressed), and
  `aes_win.c` reads bit 8 as GemX's AES does.
- **RSC demo:** the names file's name without its folder for `/` too. **Descriptors:** a sample's paths with the
  system's separator; TDriveComboBox on a system with one root: `Drive` is `/`, its list `/` alone.
- **Layout:** the numbers are a system's own (its fonts); the demo also checks the layout's rules -- `margins`,
  `columns`, `expanding column`, `expanding row`, `buttons on the right`, `nested row`, `group` -- "ok" anywhere.
- **Canvas:** "text wrapped" by the lines' bands of the font's own height (it assumed Windows's in 40 pixels); on
  a FAIL it prints the numbers.
- **The tool tip** (`ax_gemx.c`): drawn over the screen in the theme's menu colours, the AES's font, a line a `\n`,
  kept on the screen; gone by GEM.PRG drawing the place again (op 51, FMD_FINISH with nothing kept).
- **The dialogs** (`ax_dialogs_gemx.c`): TColorDialog by `ot_color_do` (the colour it had among the swatches);
  TFontDialog by `fnts_do` (name, size, bold and italic from the face's style; underline and strike out kept);
  TSelectDirectoryDialog by the file selector (the folder it is in at OK, or the folder named).
- **AXTRACE** for ax0's menus: when the bar is shown, a line per item of each title --
  `AESXCL: menu item 7 "New" at 10,20 120x19, title "File" at 8,0 40x19` -- the object being a test's `menu:N`; before
  a pop-up, a line per item -- `AESXCL: popup item 2 "Sort" at x,y wxh` -- its place being a test's `pick:N`.
- **The program's menu** (A7b8, `ax_menu.c`): GEM's bar begins with the program's own menu -- GemX's server makes the
  first title the program's name, as Atari's Desk -- so AESXCL puts one there before the main menu's items:
  `About NAME...` (a message), a line, `Quit NAME` (the main form closed, as its closer); the words `AX_ABOUT_APP`
  and `AX_QUIT_APP`.  The main menu's first item (File) is then a title of its own: Lists shows `Lists File Help`,
  not File's items under the program's name.  A main menu whose first item is the program's menu already -- a
  GEM resource's bar's first title (its Desk), or the program's name (NetSurf's "NetSurf": Open, Location, Quit) --
  gets none: `menu program own "Desk"`.  Its objects come after the main menu's, linked in
  first, so every
  number a program and test.ps1 know stays; a submenu item's `menu item N` line counts the tree without them.
  Windows's shell has no such menu (its bar is the main menu's).  Traced as `menu item N "  About Lists... "`,
  `menu program about`, `menu program quit`.

**ax0's steps on GemX** (test.ps1's, Windows's AES answers them itself): `menu:N` -- a click on the title, then on the
item, by its `menu item N` line; `pick:N` -- a click on the `popup item N` line's place once it is printed; `dlg:N`
(Windows's button ids: 1 OK, 2 Cancel, 6 Yes, 7 No) -- with `GEMTRACE=1` GemX's alert prints `AES: alert button K
"word" at x,y wxh`: a click on the one with that word; `file:NAME` -- the file selector starts in its name field:
Escape (the field cleared), the name, Return; `grow:DW,DH` -- a drag of the window's sizer from the form line's
bottom right corner by DW, DH; `n*` (a TCodeEdit's) -- none on GemX until A6g.

## A7b2

- **A control's `Font` on GemX** (`ax_font.c`'s `ax_font_id`): GemX's VDI has every style of a family as a font of its
  own (D99), named "Noto Sans Bold" and so on, so a family by `vqt_name` alone was found only when a face was named
  as the family. Now, when no font is named so, the family by `vqt_xname`: its regular, upright, normal-width face
  (bold and italic are the VDI's effects, which take the bold face). Windows's VDI answers by name as before.
- **The canvas's text** stays `ax_text_gemx.c`'s, FreeType over `/System/Fonts`: the same files GemX's VDI loads
  (vditext.c's `font_dirs`), so the canvas and the controls have the same faces already. Drawing it by the VDI
  instead (into a `v_opnbm` bitmap, its coverage read back) would only share one cache; not done.

## A7b3

ax0's second run on GemX (GemX main 6856cf9, AESXCL 5caa375): 24 of 30 checks. What the six found:

- **Keys** (form-keys, form-edit-anchors, lists-menus): GemX's AES gives a PC's End as the ST's Undo (61h), and Alt
  with a letter as TOS does, without its character. `ax_key_norm` (`ax_gemx.c`; Windows's keys as they are) makes
  them a PC's -- End 4Fh, Alt and the layout's unshifted letter (`Keytbl`'s, else the US layout's) -- for the form's
  keys and the drop-downs' loops: an edit's End, a list's End, Alt and a caption's letter.
- **Drop-downs** (lists-menus's combo box): GemX's AES answers an `evnt_multi` for one press at once while the
  buttons already are as asked, as TOS's does; the drop-down list and the date picker's calendar asked for a press
  with the one that opened them still held, and closed. Now a held press's release first (let go on a row of the
  list: that row, the VCL's drag into it).
- **Forms on the desktop** (descriptors): a form larger than GemX's screen (1064 x 796 on 1024 x 768) was centred
  at x -20, its closer off the screen. A form is now as large as the desktop at most, and on it.
- **The file selector** (dates-dialogs): an `InitialDir` that is no folder (`C:\Windows` on GemX) or none is the
  current folder, so the name chosen comes with its folder.
- **AXTRACE**: `AESXCL: dialog Form1.ColorDialog1 color` (`open`, `save`, `folder`, `font`) before a system dialog:
  GemX's colour, font and file dialogs are forms of its AES, not alerts, so ax0's `dlg:N` answers them by this line
  (Return for OK and Yes, Escape for Cancel and No); a submenu's items too, numbered as the shells number them
  (the item's object plus the tree's size for each copy of the tree before its submenu's: LISTS's "One" 30), where
  GemX's AES opens the submenu (to the right of its item), and the item to rest on first:
  `AESXCL: menu item 30 "One.txt" at x,y wxh, title "File" at x,y wxh, via "Recent" at x,y wxh`.
- **paint-box**: GemX's side -- ax0's pointer was one pixel short (QEMU's tablet scaled down, GEM.PRG's scaled back,
  both rounding down); its `pointer` now rounds up.

## A7c

**TCodeEdit on GemX** (planned 2026-12-11).  On Windows TCodeEdit is Scintilla's own Win32 window inside the AES
window (`ax_code_win.c`).  GemX's AES has no windows of the system's to put one in, so there Scintilla is drawn by
AESXCL itself, in the control, as GemX's Notepad already draws it in a paint box (its `ScintillaOT.cxx`, X22).

**AES-X's side** (branch `a3`):

- `aesxcl/ax_code_ot.cxx`: Scintilla's editor (`ScintillaBase`) whose window is the TCodeEdit control.
  - Scintilla paints with cairo into a picture of the control's inside, the part it marked to be drawn again.
    The control's drawing puts that picture on the screen (`ax_look_image`, as TPaintBox does).
  - Its two scroll bars are AESXCL's own, drawn in the control (`struct ax_sb`, as the list box's).
  - The control's mouse, keys and wheel are Scintilla's.  A double click is given to it as its two presses, as
    Notepad's.
  - The keys it keeps are Windows's (`ax_code_win.c`'s `child_keys`): the arrows and editing keys, with Ctrl
    and Shift, plus Ctrl+A, C, V, X, Y, Z.  Everything else is the program's (menus, F-keys, Escape).
  - Time: a hook in the loop's timers (`ax_form.c`) for the caret's blink and Scintilla's idle styling.
  - Clipboard: AESXCL's (the scrap folder).
  - Scintilla's news reach `ax_code.c` as on Windows (`AX_WM_NATIVE`, sent to the program itself).
- `aesxcl/ax_code_plat.cxx`: Scintilla's platform on cairo and fontconfig, after Notepad's `PlatGemX.cxx`.
- `aesxcl/ax_code_lex.cxx`: Lexilla's catalogue for the languages TCodeEdit colours: cpp, pascal, vb, null.
- `ax_code_int.h`: the system's side gains `axc_draw`, `axc_mouse`, `axc_wheel`, `axc_key`.  Windows's
  versions do nothing, since its window takes these itself.  `ax_code.c` calls them, and is otherwise unchanged.
- `axc_look` on GemX: the theme's colours (`ax_sys_color`), and a fixed-pitch font (Notepad's).
- This backend needs only cairo and fontconfig, so Linux and the BSDs (A8) could take it later.

**GemX's side** (a branch of GemX, `aesxcl-code`, from main; GemX's session merges, pins and gates):

- `tools/aesxcl.py` builds `libaxcode.so.0` (`-laxcode`), so only a program with a TCodeEdit takes Scintilla
  and cairo, as on Windows.  It holds `ax_code.c`, the three files above, and Scintilla's and Lexilla's
  sources from GemX's packages (as `tools/axnotepad.py` takes them).  Its NEEDED libraries: `libaesxcl`,
  cairo, fontconfig, FreeType, libc++.
- `axcode.h` goes into the SDK; `aesxcl-cc` and `aesxcl-c++` take `-laxcode` when it is asked for.
- The demo `CODE.PRG` (`aesxcl/demo/code.c`).
- ax0's case code-edit: test.ps1's, its native-window steps as ax0's own (`nclickw` as `clickw`, `ntype` as
  `type`, `nkey:VK,KS,WORD` as `key:WORD,KS`).

**Checked by** ax0's code-edit case in the GemX VM (the base0 disk), with this build's libraries beside the demo.
The rest of ax0 must still pass.

### A7c: done (2026-12-11)

**AES-X** (this commit, branch `a3`):

- New: `ax_code_ot.c` (the control's side), `ax_code_ot.h`, `ax_code_sci.cxx` (the editor), `ax_code_plat.cxx`
  (the platform), `ax_code_lex.cxx` (Lexilla's `CreateLexer` for cpp, pascal, vb, null).
- `ax_code_int.h`: `axc_draw`, `axc_mouse`, `axc_wheel`, `axc_key`, and `axc_deliver` (ax_code.c's news given
  now).  `ax_code_win.c`'s versions do nothing (`axc_key` -1: Windows's own way).
- `ax_code.c`: the class's mouse and wheel; its drawing and keys ask the system's side first.
- `ax_int.h`, `ax_form.c`: `ax_tick_hook`, called with the timers (and during a control's drag), its time to
  the next counted in the loop's wait.  NULL on Windows.
- On GemX the news reach the program by that hook, after the loop's round, not by a message: `axc_post` only
  notes them.
- Linux, the BSDs, the web and Windows's spike leave `ax_code_ot.c` out (TCodeEdit is not built there yet).

**GemX** (branch `aesxcl-code` in `D:\claudelocal\wt\GemX-code`, from main 84eede0; not pushed):

- `tools/aesxcl.py code`: `libaxcode.so.0` (54 objects, 1.7 MB, `--no-undefined`).  NEEDED: `libaesxcl`,
  `libaes`, `libvdi`, `libtos`, cairo, fontconfig, FreeType, libc++.  Scintilla's and Lexilla's objects are kept
  in `obj\code-scintilla`.
- `axcode.h` in the SDK; `aesxcl-cc` and `aesxcl-c++` link `-laxcode` as needed.
- The demo `CODE.PRG`.
- ax0: the case code-edit, the check code-saved, and `AX0_LIBS=1` (the build's own libraries in `~/axdemos/lib`).
- Left to GemX: pin this commit, and put `libaxcode.so.0` and `axcode.h` on the disk (the gemx-aesxcl
  component, the devkit).  Then ax0 runs without `AX0_LIBS`.

**Checked:**

- ax0 in the GemX VM, with `AX0_LIBS=1` and the build apart (`D:\claudelocal\aesxcl-gemx`): **40 of 40**.
  code-edit: the click, `// hi` typed, Return, Ctrl+S saved, F3 found, Ctrl+G, Ctrl+Q; the file's first line
  `int x;// hi`.
- The screenshot shows C's colours, the line numbers, the caret's line, and the scroll bars.
- One expected line differs from Windows's: `6 changes`, not `2`.  On Windows the test's `ntype` gives Scintilla's
  window its characters at once, one news for them all; on GemX each key is a round of the loop, and OnChange
  comes for each (as in the VCL).
- Windows: `spike\build.ps1` and `test.ps1`.  code-edit and code-saved pass.  Every case passed; lists-menus and
  cpp-form failed once in the full run and passed again alone (their timing; they have no TCodeEdit).
- Found on the way: focusing the control drew it again, which laid out the form, which focused it again, until
  the stack ran out.  The focus now acts only on a change, and a drawing does not start another.

### A7c2: the completion list and the call tip on GemX (2026-12-11)

AESBuilder's B10b (the user: "Yes, start B10b") asked for them.  Its code help uses Scintilla's own:
`SCI_AUTOCSHOW` and `SCI_CALLTIPSHOW`.  On GemX nothing was drawn, and the list never ended.  `ListBoxOT::Create`
gave it no window, so `lb->Created()` was false and `AutoComplete::Cancel` did nothing: after one SCI_AUTOCSHOW,
autocompletion stayed active and took the keys.

- `ax_code_plat.cxx`: a `Window` is the editor or one of its **pop-ups** (`PopupOT`: a place in the editor's
  picture, shown or not).  The list (`ListBoxOT`) and the call tip are pop-ups.  The editor draws them over its
  picture, so they stay within the control.  A pop-up that would pass the control's right edge moves left.
  `GetMonitorRect` is the editor's part: ScintillaBase puts the list above the caret's line when there is no room
  below.  `Window::~Window` and `Destroy` end a pop-up.
- The list: its rows in the autocompletion style's font, the selected row lit (`SC_ELEMENT_LIST*` colours, else
  white, black, and blue with white), a frame, and a scroll mark when not every row is seen
  (`SCI_AUTOCSETMAXHEIGHT`).  A click picks a row.  A double click completes: GEM's (clicks 2), or a second press
  on the row within 450 ms.  A click on the scroll mark moves a page; the wheel moves 3 rows.  The keys are
  Scintilla's own (Up, Down, PgUp, PgDn, Home, End, Return, Tab, Escape).
- The call tip: `CallTip::PaintCT` (its `SCI_CALLTIPSETHLT` part lit), under the caret's line or above it; a
  press on it is `CallTipClick` (`SCN_CALLTIPCLICK`).
- `ax_code_sci.cxx`: `CreateCallTipWindow` makes the tip's pop-up.  `Picture` lays the pop-ups over the picture
  (a second surface).  The mouse and the wheel go to the pop-ups first.  `End` cancels both before Scintilla ends.
- The demo `code.c`: Edit > Complete (Ctrl+J: 8 C words, at most 5 rows) and Call tip (Ctrl+K: `printf`'s, its
  parameter lit), with the news `autoc: completed, line ...`, `autoc: cancelled`, `tip: click N`.
- `spike\test.ps1`: the case code-complete.  Also, the clipboard checks run only with their cases (`-Only`
  without them leaves the clipboard alone) and no longer print the clipboard.

**Checked:**

- ax0 in the GemX VM, the build apart (`D:\claudelocal\aesxcl-gemx-b10b`, `AX0_LIBS=1`): **46 of 46**.  This
  includes code-complete (the list, Down twice, Return puts `puts`; the call tip; Escape) and GemX's own
  code-complete-mouse (a row clicked, another, Return completes with it).  Screenshots: the list under the line,
  the row lit, the scroll mark; the call tip whole, its parameter lit.
- ax0's injected presses reach the VM 1.5 to 2 s apart, too slow for a double click; that part is not in the
  tests.
- Windows: code-edit, code-saved and code-complete pass (there the list is Scintilla's own window).

**Found by B10b (the AESBuilder session), fixed:**

- A control freed under the mouse stayed the look's hot control (`g_hot`, `ax_form.c`).  `ax_free` cleared only the
  form's own `f->hot`, and a TCodeEdit can be `g_hot` alone.  GemX's loop then read `g_hot->form->f->tree` from
  freed memory (`ax_evnt_m1`).  AESBuilder crashed when going back from an `.xfm`'s text view to its form.  Now
  `ax_hints_forget` (called by `ax_free`, for any control or form) forgets `g_hot` and `g_focus` when they are the
  freed control or lie within it.  Under AXTRACE it prints `hot NAME forgotten (freed)`.
- The demo: Edit > New editor (Ctrl+N) frees the editor and makes another.  ax0's code-free case, GemX's own,
  frees it under the mouse: without the fix its trace line is missing (`g_hot` still names the freed editor); with
  it, the case passes.  The new editor's caret goes to 6:5 before its layout, and Exit prints Scintilla's x offset:
  0 (AESBuilder saw a narrow editor scrolled sideways; not reproduced this way).
- `aesxcl.h` includes `<stddef.h>`: musl's `<stdint.h>` does not define NULL (MinGW's does).
