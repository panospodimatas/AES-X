# A0 spike: GemX's libvdi and libaes on Windows

`build.ps1` copies the sources of `libvdi`, `libaes` and the theme engine from the GemX worktree
(`D:\claudelocal\wt\GemX\gem\lib`), patches one string (the font folder), and builds them with
llvm-mingw (clang 23, x86_64) into `out\spike.exe`. GemX's files are not changed.

What is in this folder:

| File | What |
|------|------|
| `build.ps1` | the build; `-GemX`, `-Llvm`, `-Deps` change the folders |
| `compat\` | Windows replacements for headers the sources include: `threads.h`, `dlfcn.h`, `osbind.h`, `mintbind.h`, `sound.h`, `libintl.h`, and `posix.h` (forced into every file) |
| `gemsys_win.c` | what libvdi asks of the system: a framebuffer, the TOS file calls (`Fsfirst`...), `Kbshift`, no server |
| `prn_stub.c` | printing (`vdiprint.c`) left out |
| `aes_stub.c` | the parts of libaes left out, and a one-slot in-process "server" that answers every call 0 |
| `host.c` | a Win32 window that blits the framebuffer; draws VDI primitives and an AES object tree; `spike.exe -png f.png` writes a screenshot |

Dependencies are in `D:\claudelocal\aesvcl-deps` (backup: `D:\claudelocal\backup\aesvcl-deps-2026-12-02.zip`):
`include\` (cairo 1.18.6, freetype2, fribidi, harfbuzz, pixman-1, fontconfig: GemX's own headers from
`D:\claudelocal\gemx\out\root\usr\include`) and `bin\` (the llvm-mingw builds of cairo, FreeType, fribidi,
HarfBuzz, pixman, libpng, zlib, expat, fontconfig and libc++/libunwind/winpthread). The DLL set was
taken from `D:\claudelocal\abinapp\deps` just before that folder was deleted by something else; there is
no recipe for it yet (A1: write one, or build cairo for llvm-mingw from GemX's `src\pkg\cairo`).

Result: see `..\doc\a0-report.md`.
