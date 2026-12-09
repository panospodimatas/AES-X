# A10: AESXCL for the web

The user, 2026-12-08: "Can we start AES, VDI, AESXCL for web? What else we need to compile a GemX app to web" -- and
yes to the Emscripten SDK's download. A10 comes before A8 (Linux, BSD) and A9 (macOS).

The way is Windows's (A1): GemX's own `libvdi` and `libaes`, built for the browser with Emscripten, copied and
changed in the build as `spike\build.ps1` does, GemX's files as they are; a shell that is the AES's server inside the
program (`aes_web.c`, as `spike\aes_win.c`); AESXCL on top, unchanged.

| Step | What |
|------|------|
| W1 | **The VDI in a page.** Emscripten (`D:\claudelocal\emsdk`); zlib, libpng, FreeType, FriBidi, pixman and cairo for it from GemX's package cache (`web\deps.py`); GemX's `libvdi` with `web\gemsys_web.c` (the screen a framebuffer in WebAssembly's memory, the marked tiles copied to a canvas; the TOS calls over Emscripten's file system); the fonts preloaded in `/System/Fonts`; `web\vditest.c` draws and checks its pixels; `web\test.py` runs the pages in a headless Edge. |
| W2 | **The AES.** GemX's own `libaes` and its server's window manager, menu bar and shell (`gem\server\wind.c`, `menu.c`, `shel.c`) in the page, `web\gem_web.c` in place of the server's `gem.c`: GEM's frames and menu bar drawn on the one screen as on GemX; the page's mouse and keys (`web\shell.html`); `evnt_multi` waiting by ASYNCIFY; `web\aestest.c` with input played by the page's steps. Still to do: the wheel, the page resized, the clipboard (the browser's, text), the file selector's folders. |
| W3 | **AESXCL.** The library (`lib\libaxxcl.a`: its C, the GemX side, `ncomp\`, `form\`, the C++Builder layer) and its 14 demos, a page each; spike\test.ps1's cases in the browser as GemX's gate ax0 plays them (`?inject=`). |
| W4 | **A GemX app.** `web\aesxcl-cc.py` (a GemX program's sources to a page), an app's bundle (its words, its forms) preloaded where the app finds it, the Open and Save dialogs the browser's (open: its file picker; save: its save picker, else a download); GemX's Notepad, unchanged, as a page. |
| W5 | **The browser's look** (`look_web.c`: `prefers-color-scheme`, the accent colour, the system font). |
| W6 | **The page's window.** The page resized: the AES's screen the page's size, the desktop and the bar laid out again (the framebuffer the display's, fixed); the clipboard, text, both ways (GEM's scrap and the browser's: a paste into the page, a copy out of the program). |
| W7 | **Input without keys.** The wheel (GemX's WM_WHEEL to the window under the mouse: AESXCL's lists, memos, OnMouseWheel); text that comes without key presses (an input method's, the browser's insertText) through a hidden text field that has the keyboard. |
| W8 | **Folders and windows.** A TSelectDirectoryDialog the browser's folder picker (the folder copied into the page, a file written there written back); the windows that run past a page made smaller asked back in (`WM_MOVED`). |

**The look:** GemX's own theme first, as the AES draws every object anyway; the browser's look (the proposal's) in W5.

**Not on the web:** a program starting another (`Pexec`, `shel_write`); WebKit, FFmpeg; the network beyond the
browser's fetch (CORS). So Notepad, Calendar, Notes, Contacts, Reminders, Archives and Preview; NetSurf, Movies,
Activity and Screenshot stay GemX's.

## W1

- `web\emenv.py`: the SDK's environment (`AXWEB_EMSDK`; Emscripten 7.0.4's drivers are `.exe` on Windows).
- `web\deps.py`: the six libraries, static, into `D:\claudelocal\aesxcl-web\deps` (prefix `/usr`, installed with
  `--destdir`, read through `PKG_CONFIG_SYSROOT_DIR`; meson wants a prefix that is absolute on the web's side): zlib-ng
  (zlib's API) and libpng by CMake (libpng's `.pc` written by deps.py), FreeType, FriBidi, pixman (no SIMD) and cairo
  (image surfaces, FreeType's fonts, PNG; no fontconfig) by meson -- GemX's venv's meson and ninja, GemX's host
  pkg-config. FriBidi makes its tables with a program built for Windows (llvm-mingw's clang, `AXWEB_HOSTCC`, in a
  native file); cairo's script tools do not link (cairo finds `-lpthread`, which makes Emscripten link for threads),
  so only its two libraries are built and the files tagged `devel` installed.
- `web\build.py`: GemX's `gem\lib\vdi` (but printing and metafiles: `spike\prn_stub.c`), its headers, spike's TOS
  headers; `libaxweb.a`; the fonts (Unifont, Noto Sans, Fira Code, their licences) from a GemX disk's
  `/System/Fonts`; the page `vditest`.
- `web\gemsys_web.c`: the screen is the page's size when the program starts; `axw_present()` copies the marked tiles
  to the canvas `#screen` (B, G, R, X to R, G, B, A); `Syield` presents and gives the browser its turn
  (`emscripten_sleep`, ASYNCIFY); `Fsfirst`/`Fsnext` over `readdir` with the case ignored; the AES's server weak
  (none until W2).
- `web\shell.html`: the page; `?log` POSTs the output's lines to the server.
- `web\serve.py`: the pages on `http://localhost:8790/`; `web\test.py`: the cases in a headless Edge.

**Done 2026-12-08:** `py -I web\deps.py`, `py -I web\build.py`, `py -I web\test.py` -- vditest passes in Edge, its 12
checks (the workstation, its size, 4 fonts loaded, the bars, line, rounded box, ellipse, Unifont and Noto Sans text,
Greek and bold) and the screenshot `out\vditest.png` right. The page: `index.wasm` 2.1 MB, `index.js` 74 KB,
`index.data` (the fonts) 7 MB, of which Unifont 5.3 MB -- W4 can choose the fonts an app needs.

## W2

- The server is GemX's, not a new one: `wind.c`, `menu.c` and `shel.c` as they are, built with libaes into
  `libaxaes.a`; `web\gem_web.c` is its `gem.c` for a page -- the calls' answers and the events (`handle`, `try_event`,
  `button`, `gem_message` ...) taken from `gem.c`, its Linux parts (the socket, epoll, threads, starting programs, the
  display) left out.  libaes asks it as it asks GEM.PRG: slot 1 of the shared state, `gemsys_ask()` (answered at once,
  or held), `gemsys_wait()` (the page's loop: input, held calls, the tiles to the canvas, `emscripten_sleep`).
- A program whose calls are all answered at once (an `evnt_multi` for the button down while it is held) never waits;
  on GemX the server and the input go on beside it.  Here the browser is given its turn every 16 ms in `gemsys_ask`.
- `web\build.py` copies GemX's tree in its own layout (`lib\...`, `server\`) and changes, in the copy: the object
  library's four hooks GEM.PRG's `menu.c` has for itself (`wind_get_grect`, `aes_screen_handle`, `_width`,
  `_height`) renamed, libaes's being the page's; the bar's right side (the keyboard, the network, the sound, the
  clock -- GemX's system status) none: a page is one program, its bar that program's menus (the user, 2026-12-09).
  `web\compat\sound\asound.h`: the ALSA names `menu.c` takes (no sound card in a page).  Not built: `xlate.c`
  (pointers between processes; `web\aes_stub_web.c`).
- The cursor is the browser's: the AES's mouse form drawn as the canvas's CSS cursor, none while hidden.
- The program's name is the page's (`/aestest/index.html`: `aestest`), the bar's first title (GemX's D127).
- `web\shell.html`: the mouse (left, right) and the keys as GEM's -- the ST's scan code by `KeyboardEvent.code` over the
  character (Ctrl+letter 1-26, Alt+letter none, as TOS's), the shift keys, the Unicode; `?env=` the environment;
  `?steps=` input played as the browser's own events (`until:`, `click:NAME` for places the output names -- GemX's
  `GEMTRACE_MENU` lines and a program's `AXW at NAME x,y` -- `type:`, `key:`, `down:`/`move:`/`up`, `shot:` a picture
  to `web\serve.py`).
- `web\aestest.c`: a menu bar, a window with a dialog's objects, an alert, `form_do`; `web\test.py` plays keys, a
  click, the menus, the alert (Return), the dialog (a check box, text typed, OK), a drag of the title and the closer.

**Done 2026-12-09:** vditest and aestest pass in Edge (`py -I web\test.py`); pictures `out\aestest-1..5.png`.
Seen, not fixed (GemX's own drawing): after a menu closes, its title's highlight stays on the bar's rule line (one
pixel row under the title) -- `menu.c`'s `redraw_obj` draws the title's box, not the rule.

## W3

- `web\build.py` builds AESXCL as GemX's `tools\aesxcl.py` does -- `aesxcl\*.c` but the Windows files and `ax_code.c`
  (TCodeEdit: Scintilla, later), `ncomp\`, `form\`, `cpp\ax_vcl.cpp` with em++ -- into `lib\libaxxcl.a`, and a page for
  each demo of `aesxcl\demo` (form1, lists, layout, views, tools, bars, dates, canvas, paint, fonts, desc, lang, rsc,
  and cppdemo, the C++Builder project), four linked at a time.  A page's sources are compiled apart (C with emcc,
  C++ with em++) and linked with em++.  Nothing in AESXCL changed for the web: its GemX side runs as it is.
- A page's working folder is `/home/web_user`, its home; the files a demo reads are preloaded there (lang's pack
  folder, cppdemo's `Unit1.dfm`, rsc's resources from `spike\testdata\rsc`, a second file beside desc's picture).
  The fonts are preloaded from `out\sysfonts` (`out\fonts` is the fonts demo's page).
- `web\compat\osbind.h`: spike's TOS calls and `Keytbl` (XBIOS 16), which `ax_gemx.c` asks for the layout's tables;
  a page has none (`gemsys_web.c`: NULL, so AESXCL takes the US layout's).
- `web\shell.html`: `?args=` the program's arguments; the program's end (EXIT_RUNTIME) is "GEM: ended" and
  `/__exit`; `?steps=` knows AXTRACE's controls by name (`click:Button1`, `click:Form1.Button1`) and `clickw:X,Y`
  (in the last form's work area), `rclick`, `dclick`; `?inject=SCRIPT` plays spike's own script language
  (AESW_INJECT's: `key:SSAA,MODS`, `clickw`, `downw`/`movew`/`upw`, `close`, `grow`, `menu:N`, `pick:N`, `dlg:N`,
  `file:NAME`, `shot`) by the program's AXTRACE=1 and GEMTRACE=1 lines, as GemX's `tests\qemu\ax0.py` plays it.
- `web\test.py` runs GemX's `tests\qemu\ax0cases.py` (spike\test.ps1's cases as GemX's own AES answers them; read
  from AXWEB_GEMX, not changed) as cases `ax:NAME`: `py -I web\test.py -only ax`.  Not run: rsc-hrd, rsc-def, rsc-dfn
  (their names files are made by ax0.py), code-edit (TCodeEdit).
- The mouse wheel: GemX's AES has none yet (no wheel in its server or libaes), so a page has none either.

**Done 2026-12-09:** in Edge, vditest, aestest and all 22 ax cases pass -- the same cases GemX's ax0 passes in QEMU
(form keys and anchors, lists and menus, the combo box's keys, the AI view, bars and tabs, views, the paint box, dates
and AESXCL's dialogs, canvas, fonts and hints, languages, tool bars, the 62 components' descriptors, the GEM
resources, the C++Builder form, the layout).  Sizes: a demo's `.wasm` about 3.0 MB (aestest 2.5 MB), the fonts'
`.data` 7.2 MB; `libaxxcl.a` 0.9 MB.

## W4

- GemX's apps build as pages from AXWEB_GEMX's `apps\NAME`, read as they are: `web\build.py`'s APPS (Notepad first),
  as GemX's `tools\axapps.py` and `tools\axnotepad.py` build them.  Notepad's Scintilla and Lexilla come from GemX's
  package cache (AXWEB_PKG, its unpacked `scintilla` and `lexilla`): `lib\libaxsci.a`, compiled once and kept,
  with `-DPTRDIFF_DOESNT_ALIAS_INT` (WebAssembly's `ptrdiff_t` is a `long` as wide as an `int`: Scintilla's own
  switch for it, RunStyles.cxx).
- An app's bundle (`out\bundles\Name.gbx`: `lang\strings.msg`, `lang\po`, its forms) is preloaded at
  `/System/Apps/Name.gbx`, and the page makes `/proc/self/exe` a link to `Name.prg` there (a `--pre-js`'s
  `Module.thisProgram`, `web\shell.html`): an app finds its words beside its program as on GemX, and its name is its
  own on the menu bar (`gemsys_own_path`).
- fontconfig: `web\compat\fontconfig\fontconfig.h` and `web\fc_web.c` -- what GemX's programs ask of it (a face's
  file for a family and a weight: Notepad's PlatGemX.cxx) answered from the page's fonts (Noto Sans, Fira Code,
  Unifont).
- The Open and Save dialogs (`aesxcl\ax_dialogs.c` under `__EMSCRIPTEN__`, `web\files_web.c`, `web\shell.html`'s
  `axwFileDialog`), the program waiting for them by ASYNCIFY:
  - open: the browser's file picker (`showOpenFilePicker`, else an `<input type=file>`); the file is copied into the
    page's home and its path given back.  Picked by the File System Access API, it is written back when the program
    saves it;
  - save: the browser's save picker (`showSaveFilePicker`: Edge, Chrome): the program writes the path given, and the
    page writes the person's file as the program closes it (`FS.close`); elsewhere the page asks the name in a box of
    its own and the file is a download;
  - a browser shows a picker only right after a click or a key: without one, the page's box (OK, Cancel) first.
  - a test names the file (`file:NAME`): no picker, no download; "AXW file dialog: ..." and "AXW saved ..." lines.
- `web\aesxcl-cc.py`: `-o DIR -n NAME -b BUNDLE -f HOST@PATH -I -D --sci SOURCE...`, a GemX program to a page with
  web\build.py's libraries -- Notepad built by it as by build.py.
- The keys: a page takes key presses (keydown); text put in without them (an input method's, a paste into the page)
  does not reach the program yet.
- The tests under load (the whole suite after a full build) lost and mixed lines; two fixes: `web\serve.py` writes a
  line, then answers (answered first, the page sent its next line while the last was being written, two threads
  writing one log); `web\test.py` ends Edge with all its processes (`taskkill /T`: its page's process outlived the
  first one's end).

**Done 2026-12-09 (W4):** Notepad as a page (`out\notepad`): typed into, saved by the Save dialog (17 bytes, a download),
a file opened by the Open dialog (its own word pack, in its bundle), ended by Ctrl+Q -- case `notepad`; Scintilla's
editor in Fira Code, Notepad's menus in the browser's language (Greek here: its el.po).  Its `.wasm` 4.5 MB.
All cases pass: vditest, aestest, notepad and the 22 ax cases.

## W5

- The browser's look, as Windows's (A2, `spike\look_win.c`): `web\look_web.c`'s `aes_native_theme()`, called by
  `look()` (GemX's `lib\aes\look.c`, patched by `web\build.py` as `spike\build.ps1` patches it), on the program's side
  and the server's, which are one in a page.  The page measures (`web\shell.html`'s `Module.axwLook`, its line
  "AXW look ...") CSS's system colours under the page's scheme -- Canvas, CanvasText, ButtonFace, ButtonText,
  ButtonBorder, Field, FieldText, Highlight, HighlightText, GrayText and AccentColor (Chromium 156 has it: its form
  controls' `#0075ff`; a browser without it, Chromium's `#0075ff` and `#99c8ff`) -- and the form controls' font (a
  button's).
- A page's form is the page's: its paper Canvas, its fields Field, its buttons ButtonFace in ButtonBorder, the
  chosen radio and box, a menu's lit item and the default button's ring the accent; the desktop behind the windows a
  shade of Canvas; flat (no bevels, no trough's dots, no title lines).  Dark: Chromium's dark ButtonBorder is white,
  so the frames are taken halfway to the ground.
- The font: the VDI draws with the page's fonts alone, so the controls' family where the page has it (Noto Sans,
  Fira Code, Unifont), else Noto Sans; its size the browser's -- Edge's controls are Arial 13.33 px, 10 pt, GemX's own
  size (`font: menu`, the system's, is Segoe UI 12 px: not what a page's controls are).  `objc.c` patched as for
  Windows: the AES's objects in the theme's UI font, not Noto Sans 10 pt by name.
- The scheme: `?scheme=light|dark`, else the browser's `prefers-color-scheme`; a change while the program runs is
  input 5 to the server (`web\gem_web.c`'s `look_again`): the look read again, the program told by AP_THEME (as
  GemX's own server tells its programs), the screen drawn anew -- AESXCL draws its forms again in it.  The tests'
  step `scheme:dark` plays the change.  `?look=gemx`: GemX's own theme, as before W5.

**Done 2026-12-09 (W5):** in Edge, all 26 cases pass with the browser's look: vditest, aestest, notepad, the 22 ax
cases and `look` (form1 in light, its scheme changed to dark and back while it runs: "GEM: theme web-dark", AESXCL's
"theme web-dark" and "theme web-light"; pictures `out\look-1.png`, `look-2.png`).  Seen, not fixed: in dark, an
up-down's lower arrow is drawn on a light square.  Notepad rebuilt with W5 once GemX's package cache was readable again
(it had come over to this PC readable by the administrators alone): its case passes, its frame, bar, tab and status
bar in either scheme; its editor stays white in dark, as on GemX -- Notepad sets Scintilla's colours itself
(`apps\notepad\notepad.c`: black on white, the margin and the caret line light), not from the theme.
Left for later: the page resized and the clipboard (W6); text put in without key presses (an input method's); the
wheel (GemX's AES has none yet); the file selector's folders.

## W6

- The page resized: GemX's screen cannot change size under an open workstation (the VDI's cairo surfaces are made
  over the framebuffer once), so the framebuffer is the display's size (`screen.width` by `screen.height`, or the
  page's if larger: a page zoomed out; at most 4096), made once, and the page is its top left part, the view
  (`web\gemsys_web.c`: `gemsys_view`, `axw_view_set`; the canvas the view's size, the tiles copied from it alone).
  The AES's screen is the view: GEM.PRG's (`gs->width`, `height`: the menu bar, the drop-downs, the desktop) and
  libaes's (`aes_screen_width`, `height`: `form_center`, a pop-up's room; `aes.c` patched).  The page resized is
  input 6 (`web\shell.html`, once a frame): `web\gem_web.c`'s `page_resized` sets the view, the screen and desktop
  rectangles again (`wind_screen_size`, added to the build's `wind.c`, as `wind_init` sets them without loading the
  fonts again) and draws the screen anew -- "GEM: screen WxH".  The windows stay where they are: GEM has no word to
  tell a program that the screen changed, so a window left beyond a smaller page is out of sight until it grows.
  `?env=AXW_FIXED=1`: the framebuffer the page's size alone, as before.
- The clipboard, text: GEM's scrap is the AES's fields', AESXCL's and GemX's apps' (`SCRAP.TXT` in GEM.PRG's scrap
  folder, `$HOME/.local/share/gemx/clipboard`).  A paste into the page (Ctrl+V, Shift+Insert) is not prevented, so
  the browser sends its paste event: its text is written to the scrap (its `SCRAP.*` emptied first, GEM's rule; CR LF
  made LF) and then the key goes to the program -- the key alone after 300 ms if no event comes; a paste event with
  no key (the browser's own menu) is the text and Ctrl+V.  A `SCRAP.TXT` the program writes and closes (a copy, a cut)
  is put on the browser's clipboard (`navigator.clipboard.writeText`): "AXW clipboard: copied N characters".  The
  browser's clipboard is read only by a paste, never asked for (that would need its permission).
- Tests' steps: `paste:TEXT` (Ctrl+V and a paste event with TEXT), `resize:W,H`; cases `clip` and `notepad-clip`.

**Done 2026-12-09 (W6):** in Edge, all 28 cases pass: the 26 before and `clip` (form1's name copied by Ctrl+C,
" web" pasted after it, "AESXCL web" at its end; the page made 900x600 and the form closed there; pictures
`out\clip-1.png`, `clip-2.png`) and `notepad-clip` (Notepad's text typed, Ctrl+A, Ctrl+C: "copied 7 characters";
" and paste" pasted after it).  In the app's browser pane a real resize (700x450 and back to 1024x768) lays the
screen out again, the bar and the canvas with it.  Not proven: the copy reaching the browser's own clipboard --
headless Edge and the app's browser pane both refuse `writeText` ("NotAllowedError": the pane's `clipboard-write`
permission is denied); the scrap's side is proven ("copied N characters"), the browser's is a person's Edge or Chrome.
Left: text put in without key presses (an input method's, a browser's insertText -- the app's pane's typing is that,
so its `type` reaches nothing; a hidden text field would take it); the windows kept on a smaller page; the wheel
(GemX's AES has none yet); the file selector's folders.

## W7

- The wheel: GemX's server has none yet, but AESXCL takes GemX's `WM_WHEEL` (345, XaAES's number, as
  `spike\aes_win.c` sends it on Windows: the window at 3, the mouse at 4 and 5, the shift keys at 6 with 0x100 the
  horizontal wheel, the lines at 7, down and right +) -- a control's OnMouseWheel, else a list's or a memo's own
  scrolling.  The page's wheel event is input 7 (`web\shell.html`: three lines a notch, Chromium's notch 100 pixels;
  a touchpad's pixels kept until they make a line); `web\gem_web.c`'s `wheel` sends the message to the owner of the
  window under the mouse (`wind_at_owner`, added to the build's `wind.c` beside `wind_find`'s `window_at`), none while
  a menu is down or the mouse is held.  "GEM: wheel N at X,Y: window H of slot S" with `GEMTRACE_INPUT`.
- Text without keys: the keyboard is a hidden text field's (`#axw-ime`), not the canvas's -- an input method works
  only in a text field; it is put at the last click, where an input method shows its window.  The keys go on as
  before; a key an input method has (`isComposing`, 229) or a dead key is left to the field.  Its text -- the
  composition ended, or the browser's `insertText` (dictation, an on-screen keyboard, a tool's typing) -- goes to the
  program a character at a time: ASCII with its key's scan code (the US layout's), any other character its Unicode
  alone with key word 0 (GemX's N9e, as a VNC viewer's Greek letter comes), new lines Return, tabs Tab;
  "AXW text: N characters".  The Basic Multilingual Plane only, as GemX's server (`ukeys`): an emoji is dropped.
- AESXCL: a key word 0 reached no field -- `ax_form.c`'s `key_down` took a key that was 0 for one an OnKeyDown
  handler had taken, so a character with no byte in the program's code page (日; and on GemX a VNC viewer's Greek
  letter) was dropped; é came, as 0x82.  Now a key word 0 goes on (`key_down`: 0 only when a handler made it 0).
- AESXCL: a memo did not scroll by the wheel, nor stay where its scroll bar put it -- `ax_memo.c`'s `place`, at each
  painting, gave the editor its mode again (`edit_x_mode`), and GemX's `edit_x_mode` brings the cursor into view.
  Now only when the mode, the longest text or the height changes.  Both AESXCL fixes are GemX's too (not yet run
  there).
- Tests' steps: `insert:TEXT`, `compose:TEXT`, `wheel:PLACE,DY[,DX]` (PLACE a name or X,Y; 100 a notch); aestest's
  wheel ("wheel: 9 lines", "wheel: -3 lines across", the window its own), case `text` (form1's name: " wörld" put in,
  then "日本語" composed: "AESXCL wörld日本語").

**Done 2026-12-09 (W7):** in Edge, all 29 cases pass: the 28 before (aestest now with its wheel) and `text`.  In the
app's browser pane: the wheel over lists' list box (three lines a notch) and its memo (Line 7 at the top, the scroll
bar with it); the pane's own typing -- the browser's insertText, which reached nothing before W7 -- into the memo,
"héllo 日本" with the accent and the CJK.  Seen: keys that come in the same moment as a click (a tool's click and
typing in one go) go to the control that had the focus before it -- AESXCL takes an answer's keys as older than its click;
a person's typing comes after.  Left: the file selector's folders (a TSelectDirectoryDialog in a page opens GemX's
own folder dialog, the page's folders alone; W8); the windows kept on a smaller page (W8); the wheel in GemX's own
server (GemX's step, not the page's).

## W8

- A folder chosen: a TSelectDirectoryDialog in a page is the browser's folder picker (`aesxcl\ax_dialogs.c`, under
  `__EMSCRIPTEN__`, before GemX's own folder dialog, which lists the page's folders alone): `web\files_web.c`'s dialog
  with save 2; `web\shell.html`'s `axwFolder` -- `showDirectoryPicker` (Edge, Chrome; read and write), else an
  `<input webkitdirectory>` (Firefox, Safari: a copy, read only).  The folder's files are copied into the page's home
  as `/home/web_user/NAME/...` (at most 2000 files, 256 MB: the rest left out and said so) and its path is the
  program's: "AXW folder: PATH, N files, B bytes".  A file the program writes in it and closes is written back to the
  person's folder through the picker's handle (`axwFolderOut`, in the close hook: "AXW folder: wrote PATH N bytes");
  a file deleted or renamed in the page stays in the person's folder.
- The windows kept on a smaller page: after the page is made smaller, each open window that runs past the desktop is
  asked back -- GEM's `WM_MOVED`, the program moving it with `wind_set` as for a drag -- to where it fits, its size
  kept; one larger than the desktop to its top left (`wind_keep_in`, added to the build's `wind.c`; `web\gem_web.c`'s
  `page_resized`: "GEM: N windows asked back in").
- Tests: `web\axfolder.c` (the web's own test program, page `axfolder`: a TSelectDirectoryDialog, the folder's files
  listed, NOTE.TXT written there); steps `file:NAME` (as `?inject=`'s), `folderwrite:ROOT` (ROOT written back as a
  picked folder is, to a stand-in for the picker's handle over the page's `/tmp/axw-person`); case `folder`
  (lang's folder: "folder: 3 files: LangForm.xfm, po, strings.msg", "AXW folder: wrote /home/web_user/lang/NOTE.TXT
  32 bytes"); aestest's page made 480x300 ("GEM: 1 window asked back in", "moved: ok").

**Done 2026-12-09 (W8):** in Edge, all 30 cases pass: the 29 before (aestest now with its page made 480x300: its
window asked back in, wholly inside, picture `out\aestest-6.png`) and `folder` (picture `out\folder-1.png`).  Not
proven: the browser's own folder picker and its writing back -- the test names the folder and stands in for the
picker's handle; a person's Edge or Chrome is the proof.  Left: a file deleted or renamed in a picked folder (the
person's folder keeps it); the wheel in GemX's own server (GemX's step, not the page's).
