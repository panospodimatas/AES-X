# A11: gxBasic and gxPascal on every target

The user, 2026-12-11: "Make gxPascal and gxBasic available in all supported platforms and also AESBuilder can cross
compile them for all platforms".  AESXCL itself is on every target already: Windows x64 (A1-A6), GemX (A7), the web
(A10), Linux and the BSDs on four CPUs each (A8 L7, L8).  gxBasic's and gxPascal's run times and their forms (`gx`)
were Windows's alone; AESBuilder's B9d only reads a Pascal project as another target's (its `{$IFDEF}`s), and a
Basic project is refused for any target but Windows.

The targets are AESBuilder's installed ones: `windows-x64`; `linux-`, `freebsd-`, `netbsd-` `x64`, `x32`, `arm64`,
`arm32`; `gemx-x64`; `web`.  (GemX's arm64, arm32 and x32 come when AESBuilder's targets for them do: B10.)

The way: the run times came from NappBuilder, which built them for Linux (on GTK), GemX and the web too, so their
C has a branch for each.  A probe (2026-12-11, every file compiled for linux-x64 against its sysroot): 5 files of
about 64,000 lines fail -- GTK's headers (`gxapp.c`'s clipboard, `ncdialog.c`'s dialogs), `dfm.inl`'s missing
`<stddef.h>`, `gxnctl.c`'s `on_exit` (glibc has one).  GTK goes: on AESXCL's targets the clipboard and the dialogs
are AESXCL's (GemX dropped GTK for good, 2026-10-28).

The compilers (`gxpascal`, `gxbasic`) run where AESBuilder runs: Windows, and GemX at B10 (GemX's Developer
component, B10c).  Their C is the same for every target but for `{$IFDEF}`s: gxPascal's `-T NAME` gives a target's.

| Step | What |
|------|------|
| G1 | **The sources off Windows.** Every file of `lang\src` and `gx` compiles for each POSIX target. The clipboard is AESXCL's (`ax_clipboard_*`, weakly linked: a console program has no AESXCL), and so are the common dialogs (`ncdialog.c` on AESXCL's open, save, folder, colour and font dialogs). gxPascal's `-T` knows every AESBuilder target's name. |
| G2 | **The kits.** `linux\cross.py` puts gx's libraries into each target's kit (`targets\NAME\lib`: `libgxrt.a`, `libnprt.a`, `libbgi.a`, `libgx.a`, `libgxbasic.a`, `libgxpgui.a`, position-independent) and their headers (`include\gx`). `linux\gxtest.py` builds `lang\tests`' Pascal and Basic programs (those with a `.out`) and gx's forms tests for a target, runs them on its VM, and compares what they print with the `.out`: the same as on Windows. |
| G3 | **GemX.** GemX's `tools\aesxcl.py` builds the same libraries for GemX, and the compilers too (`/System/bin/gxpascal`, `gxbasic`: B10c). It is GemX's tree; its branch is merged by GemX. The kit `aesxcl-gemx\out` has them, for AESBuilder's `gemx-x64`. |
| G4 | **The web.** `web\build.py` builds the libraries with Emscripten; `web\aesxcl-cc.py` links them when it is given a program's generated C. A Pascal and a Basic program as pages, checked in headless Edge as `web\test.py` checks AESXCL's. |
| G5 | **Done 2026-12-11** (see below). **The BGI's window off Windows.** `initgraph` opens a window: on X11 its own (Xlib, a thread of its own, as `bgiwin.c`'s Windows one), on GemX a GEM window, on the web a GEM window in the page's canvas. |

AESBuilder's side is its B11 (`AESBuilder\doc\plan.md`): a Pascal or Basic project built for any installed target --
gxpascal (`-T NAME`) or gxbasic into the project's `NAME\Debug\gen`, then the target's compiler with its kit's gx
libraries, and Run as a C project's (over SSH, or the page served).

## Where it stands (2026-12-11)

**G1 done.** `lang\src` and `gx` compile for every target.  What it took, besides GTK's removal: the BSDs' own calls
for what Linux reads in `/proc` (`sysctl`: the program's path, `P_TRACED`; `pthread_getthreadid_np`, `_lwp_self`),
`localeconv_l` for what only glibc's `nl_langinfo` has, `MAP_NORESERVE` absent on FreeBSD; no `__int128` (bit-packed
fields byte by byte); 64-bit atomics on 8-byte aligned types (i386: no libatomic), and NetBSD i386 as an i686
(`-march=i686`: clang's NetBSD i386 is an i486, whose 64-bit atomics are library calls NetBSD has not);
`np_uptr`/`np_iptr` for gxPascal's `PtrUInt` (wasm32's and NetBSD 32-bit's `uintptr_t` is `unsigned long`);
RTTI's sizes pointer-sized; Math's rounding modes as the C library's own `FE_` values (`np_fe_mode`: x87's, ARM's,
FreeBSD's and NetBSD's differ); no fused `a*b+c` (`-ffp-contract=off`: ARM64's FMA changed the BGI's pictures).
Found on the way, a bug on every target: `string(P^)` moved what it should borrow (`emit.c`'s `i_owned`; Emscripten's
ASan found it, TValue.AsType<string>).

**G2 done.** `linux\cross.py` puts the six libraries and the headers into each kit; `linux\gxtest.py NAME` builds
and runs every case (`lang\tests`' Pascal, Free Vision, Graph and Basic programs with a `.out`, gx's forms tests):

| Target | Passed | |
|--------|--------|--|
| linux-x64, linux-x32 | 121 of 121 | Debian 12 x64 VM |
| linux-arm64 | 121 of 121 | Debian 12 arm64 VM |
| linux-arm32 | 120 of 121, 1 the VM's | |
| freebsd-x64, freebsd-x32 | 120 of 120 | FreeBSD 15.1 x64 VM |
| freebsd-arm64 | 120 of 120 | FreeBSD arm64 VM |
| freebsd-arm32 | 119 of 120, 1 the VM's | |
| netbsd-x64, netbsd-x32 | 120 of 120 | NetBSD 11.1 x64 VM |
| netbsd-arm64 | 120 of 120 | NetBSD arm64 VM |
| netbsd-arm32 | 119 of 120, 1 the VM's | |

The VM's fault: QEMU 11.1's 32-bit ARM (TCG) multiplies wrongly by a constant 1 it knows -- `smull` and `smmlar` by
it give the operand as the product's high word (2 x 1: high word 2, not 0) -- so `bas-classes`' `x * 1` (Counter.Bump's
Optional 1) trips the Long's overflow check.  A probe shows it alone (`smull` by 2, or by a 1 in a register, is right);
real ARM hardware is not affected.  `gxtest.py` reports it as "qemu", not passed.

What the systems' own libraries differ in has its own expected output: `locale.freebsd.out` (FreeBSD's el_GR: a
24-hour time) and `locale.netbsd.out` (NetBSD's: a 2-digit year, "μ.μ.", no nominative month names).  (There was a
`graph1.netbsd-x32.screen` too, one arc pixel the other way: netbsd-x32's programs computed on the x87, which rounds
otherwise; they have SSE2 since 2026-12-28, as every other x32 target's, and draw the same.)  The arm
and x32 NetBSD VMs' 32-bit programs use the 32-bit sets' libc, whose locale modules the 64-bit systems lack: they were
put in the VMs' `/emul/netbsd32/usr/lib/i18n` (beside the arm64 one's 32-bit loader).

**G3: built, not pinned.** GemX's `tools\aesxcl.py gx` (GemX branch `aesxcl-gx`, after `aesxcl-code`) builds the six
libraries with GemX's compiler from the pinned AES-X archive (now with `lang/src` and `gx`); its pin moves to A11's
commit when this is committed.  In GemX's QEMU machine, AESBuilder's Basic and Pascal console programs
run, and its Basic forms program builds; gx's run times use GemX's own libaes, libvdi and libtos even without forms
(AESBuilder's `gxlibs` in `targets\gemx-x64.ini`).

**G4 done.** `web\build.py gx` builds the libraries with Emscripten (`out\lib`, headers in `out\gxinc`);
`web\gxtest.py` runs the console cases under Node and the forms cases as pages in headless Edge: 117 of 117.  A page
has no threads (`BeginThread` raises EThread: `// not: web` in threads, threads2, threadsgui).  WebAssembly traps a
call through a pointer of another type, so: abstract methods' stubs of their own type, `@Nested`'s adapters
(`np_LT_`), Free Vision's `CallVoidMethod`'s procedure types, gxdraw's event callback (`i_fire_draw`).
`web\aesxcl-cc.py --gx basic|pascal GEN` makes a page from gxbasic's or gxpascal's C.

**G5 done (2026-12-11).** `initgraph` opens a window on every target (`lang\src\bgi\bgiwin.c`):

- **X11** (Linux, the BSDs): as Windows's, a window of its own on a thread of its own, with a connection of its own
  (the thread alone calls Xlib).  libX11 is loaded when `initgraph` first asks (`dlopen`: a program that opens no
  window, or a machine without X, needs no libX11; the kits' link lines are unchanged).  The picture: the visual page
  scaled into a 32-bit image (a TrueColor visual of depth 24 or 32).  Keys as Windows's (`XLookupString`'s key
  symbols to npcon's codes), both buttons, the close box (`WM_DELETE_WINDOW`: the program ends at its next drawing or
  wait, or after 2 s).  No display, or no TrueColor visual: no window (`grNotDetected`), as before.
- **GemX:** a GEM window, as GemX's own BGI (libgraphics) shows its, drawn from the program's own thread: GemX's AES
  is the program's one connection, which AESXCL's or gxrt's may already be (so `appl_exit` is never called).  The
  window is shown at most 50 times a second while the program draws (`bgi_win_changed`, called by `bgi.c`'s
  `i_changed`; the clock looked at once in 512 changes) and whenever it waits or asks (getch, kbhit, delay, the
  mouse).  Keys are the AES's (`evnt_multi`'s scan code and character, its shift bits npcon's); the mouse by
  `graf_mkstate`; the close box ends the program at once.  Under `AXTRACE` it prints AESXCL's form line, so GemX's
  ax0 plays it as it plays AESXCL's forms.  The title: the program's file (`gemsys_own_path`).
- **The web:** the same GEM window, GemX's AES and VDI being AESXCL's in the page (its screen the canvas).
  `web\build.py gx` also makes `libbgi_node.a` (`BGI_NO_WINDOW`) for a program node runs (`web\gxtest.py`'s console
  cases: no page, no AES), and the page `winkeys`.
- Windows's window code is unchanged; its key and mouse queues are now shared with X11's and GemX's (`i_lock`,
  `i_wake`, `i_waitev`, `i_running`, `i_tend`).

The test, `lang\tests\bgiwin\winkeys.c`: it paints the window blue with a red block, then prints each key and each
press and release of the mouse until Escape.

- `linux\g5test.py NAME` (X11): winkeys with the BGI's own sources, and `xplay.c` (an X client: the BSDs' VMs have
  no xdotool nor ImageMagick), on the VM's Xvfb with no window manager.  xplay reads three pixels and takes the
  window's picture (`XGetImage`), clicks left and right, sends a, Shift+B, F1, Ctrl+C, Alt+X, Left, Return, Escape
  (`XSendEvent`), then a second run's close box (`WM_DELETE_WINDOW`).  **All 12 targets pass**: linux-x64, -x32
  (Debian x64), linux-arm64, -arm32 (Debian arm64), freebsd-x64, -x32, freebsd-arm64, -arm32, netbsd-x64, -x32,
  netbsd-arm64, -arm32 (the 32-bit programs on the 64-bit BSDs with the sysroot's 32-bit libX11).  Without a display
  winkeys says it found no graphics hardware and ends.
- GemX: `tools\aesxcl.py demos` makes `WINKEYS.PRG`; ax0's cases bgi-window (two clicks by `clickw`/`rclickw`, the
  same keys by QEMU's keyboard) and bgi-close (the window's closer).  Both pass; the whole ax0, 50 of 50.
- The web: `web\test.py`'s ax:bgi-window and ax:bgi-close (GemX's cases, played by the page) pass, and the whole
  page suite; `web\gxtest.py` 117 of 117.
- Windows: `lang\tests\pascal.ps1` 100 of 100, `basic.ps1` passes; winkeys.exe played by posted window messages
  (the clicks, a, F1, Left, Return, Escape; then WM_CLOSE) prints what it should.
- Not covered: the BGI's colours are the VGA's 6-bit DAC's (blue `0000A8`), as Windows's.  A program that draws for
  a long time without waiting is shown on GemX and the web only every 512 drawing calls (at most 50 times a second).
  On X11, AltGr's characters come through `XLookupString`; dead keys and input methods do not.

AESBuilder's **B11**: a Basic or Pascal project builds for every installed target -- gxbasic or gxpascal `-T NAME`
into `NAME\Debug\gen`, then the target's compiler with its kit's gx libraries (`gxneeds`, `gxflags` in
`targets\NAME.ini`), the web's through `aesxcl-cc.py --gx`.
