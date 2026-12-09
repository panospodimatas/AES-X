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
| W4 | **A GemX app.** `aesxcl-cc` for the web (an `emcc` wrapper), an app's files (forms, language packs, icons) packed into the page, the file dialogs as the browser's (open: a file picker; save: a download); Notepad first. |
| W5 | **The browser's look** (`look_web.c`: `prefers-color-scheme`, the accent colour, the system font), and what is left. |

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
