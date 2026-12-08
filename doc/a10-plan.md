# A10: AESXCL for the web

The user, 2026-12-08: "Can we start AES, VDI, AESXCL for web? What else we need to compile a GemX app to web" -- and
yes to the Emscripten SDK's download. A10 comes before A8 (Linux, BSD) and A9 (macOS).

The way is Windows's (A1): GemX's own `libvdi` and `libaes`, built for the browser with Emscripten, copied and
changed in the build as `spike\build.ps1` does, GemX's files as they are; a shell that is the AES's server inside the
program (`aes_web.c`, as `spike\aes_win.c`); AESXCL on top, unchanged.

| Step | What |
|------|------|
| W1 | **The VDI in a page.** Emscripten (`D:\claudelocal\emsdk`); zlib, libpng, FreeType, FriBidi, pixman and cairo for it from GemX's package cache (`web\deps.py`); GemX's `libvdi` with `web\gemsys_web.c` (the screen a framebuffer in WebAssembly's memory, the marked tiles copied to a canvas; the TOS calls over Emscripten's file system); the fonts preloaded in `/System/Fonts`; `web\vditest.c` draws and checks its pixels; `web\test.py` runs the pages in a headless Edge. |
| W2 | **The AES.** `web\aes_web.c`: the server for one program -- windows (each a canvas, or GEM's frames drawn by the AES on one screen), events from the page (mouse, keys, wheel, the page's size), `evnt_multi` waiting by ASYNCIFY, menus, the clipboard (the browser's, text), alerts; `hello.c` and the RSC demos. |
| W3 | **AESXCL.** The library and its demos; spike\test.ps1's cases in the browser (AESW_INJECT's steps from the page). |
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
