# The spike: GemX's libvdi and libaes on Windows (A0, A1, A2)

`build.ps1` copies the sources of `libvdi`, `libaes` and the theme engine from the GemX worktree
(`D:\claudelocal\wt\GemX\gem\lib`), patches them (see `..\doc\a1-report.md`), and builds them with
llvm-mingw (clang 23, x86_64) into `out\hello.exe`. GemX's files are not changed.

- `build.ps1` (the default, `-Gfx gdi`): the VDI draws with GDI (`gdi\`); the program needs no DLLs but
  Windows's and llvm-mingw's `libwinpthread-1.dll`.
- `build.ps1 -Gfx cairo`: the A0 build, the VDI on cairo and FreeType, into `out-cairo\` (the reference).
- `test.ps1`: the tests, on `out\`.
- The build also makes `out\libaesxcl.a` (with AESXCL, `..\aesxcl\`), the demos (`form1.exe`) and the SDK, `out\sdk\` (`..\doc\sdk.md`).

| `gdi\` | What |
|--------|------|
| `cairo.h`, `cairo_gdi.c` | the 43 cairo calls libvdi uses, on GDI |
| `gdi_text.h`, `gdi_text.c` | Windows's fonts: Unifont (private) and every TrueType/OpenType family |
| `vditext_head.c` | the VDI's text on them; GemX's vditext.c from its bindings on is appended by the build |
| `ft2build.h` | FreeType's names for vdix.c, nothing behind them |

What is in this folder:

| File | What |
|------|------|
| `build.ps1` | the build; `-GemX`, `-Llvm`, `-Deps` change the folders |
| `compat\` | Windows replacements for headers the sources include: `threads.h`, `dlfcn.h`, `osbind.h`, `mintbind.h`, `sound.h`, `libintl.h`, and `posix.h` (forced into every file) |
| `gemsys_win.c` | what libvdi asks of the system: a framebuffer, the TOS file calls (`Fsfirst`...), `Kbshift`, no server |
| `prn_stub.c` | printing (`vdiprint.c`) left out |
| `aes_stub.c` | the parts of libaes still left out (print dialog, `fslx_*`, `shel_get/put`, gettext) |
| `aes_win.c` | A1a: the AES's server for one program on Windows (S2, native frames): `appl_*`, `evnt_multi`, `wind_*` on native windows, the native menu bar, overlays for dialogs/alerts/pop-ups (ops 150/151), the Windows file selector, the scrap as the Windows clipboard, `shel_write`/`shel_find`/`shel_envrn`, the AES's mouse forms as cursors, the `AESW_INJECT` test script |
| `hello.c` | a plain AES program (no Windows headers): a window with a dialog, a menu bar, alerts, `form_do`, `menu_popup`, `fsel_exinput`, the scrap |
| `shot.c` | `aesw_png`: a picture of the AES screen |
| `look_win.c` | A2: Windows's current look: the theme from Windows's colours and fonts; push buttons, check boxes, radios, group frames and edit borders by the visual styles |
| `aesx\` | A2: AESXCL's additions to GemX's AES, put over its files by the build: the editor object's (`edit.c`, `editdraw.c`, `editint.h`, `aesx_edit.h`) and the native pop-up menu (`menu_native.inc`, into `menu.c`) |
| `test.ps1` | the tests: `hello.exe` driven by `AESW_INJECT` scripts, its output checked |

For `-Gfx cairo` only, dependencies are in `D:\claudelocal\aesvcl-deps` (backup: `D:\claudelocal\backup\aesvcl-deps-2026-12-02.zip`):
`include\` (cairo 1.18.6, freetype2, fribidi, harfbuzz, pixman-1, fontconfig: GemX's own headers from
`D:\claudelocal\gemx\out\root\usr\include`) and `bin\` (the llvm-mingw builds of cairo, FreeType, fribidi,
HarfBuzz, pixman, libpng, zlib, expat, fontconfig and libc++/libunwind/winpthread). The DLL set was
taken from `D:\claudelocal\abinapp\deps` just before that folder was deleted by something else; there is
no recipe for it yet (A1: write one, or build cairo for llvm-mingw from GemX's `src\pkg\cairo`).

Result: see `..\doc\a0-report.md`.
