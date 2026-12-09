# A8: AESXCL for Linux and the BSDs

The proposal's A8 (`doc\proposal.md`): "Linux and BSD: one shell (X11, Wayland later) on cairo's `libvdi`; QEMU
for the BSDs" -- done when the same tests pass on Linux and on FreeBSD.  A10 (the web) came first and is done
(`doc\a10-plan.md`).

The way is Windows's (A1, `spike\aes_win.c`): GemX's own `libvdi` (on cairo, as GemX's, A0's `-Gfx cairo`) and
`libaes`, copied and patched in the build, GemX's files as they are; the AES's server for one program inside the
program (`aes_x11.c`, as `aes_win.c`); AESXCL on top, unchanged.  As on Windows: the screen is one framebuffer, the
display's size, that the VDI draws into, and each AES window is a native X11 window that shows its work area's part
of it -- the window manager's frame, title, moving and sizing (S2: native frames), not GEM's drawn ones.

**Where it is built and tested: QEMU VMs, no WSL** (the user, 2026-12-09).  Linux: Debian 12 x86-64,
`D:\98.VMs\Qemu\x64\Debian12` (`Debian12.bat [headless]`; SSH on 127.0.0.1:2223 with its `ssh\id_ed25519`; Xfce,
logged in by itself; QEMU's monitor on 127.0.0.1:55224 for screen dumps).  The build runs in the VM with Debian's
own compiler and libraries (`gcc`, `libcairo2-dev`, `libfreetype-dev`, `libfribidi-dev`, `libx11-dev`,
`libxext-dev`), the sources copied in over SSH (AES-X's tree; GemX's `gem\lib\vdi`, `aes`, `theme`, `sys`).
FreeBSD: a VM still to be made (`D:\98.VMs\Qemu\x64\FreeBSD`, made as Debian 12's was: unattended, SSH, a desktop).

| Step | What |
|------|------|
| L1 | **The build in the VM.** `linux\build.py` run on the host: the sources copied into the VM, built there (`linux\build.sh`: GemX's `libvdi` on cairo, `libaes`, AESXCL), the outputs copied back to `D:\claudelocal\aesxcl-linux`; `gemsys_x11.c` (the framebuffer, the TOS calls on the system's); `hello` draws a VDI test picture into an X window. |
| L2 | **The shell.** `linux\aes_x11.c`, `aes_win.c`'s counterpart: a native X11 window for each AES window (its title, its frame's buttons as the window manager's: `WM_DELETE_WINDOW` the closer, the window manager's moving and sizing as `WM_MOVED`, `WM_SIZED`), `WM_REDRAW` from `Expose`, the work area copied from the framebuffer (MIT-SHM); the mouse (buttons, the wheel as `WM_WHEEL`), the keys (`XLookupString`, an input method's text by XIM, the character as Unicode, GEM's key word); the menu bar a bar in the window; the clipboard (the X selection `CLIPBOARD`, UTF-8); timers. |
| L3 | **AESXCL and the tests.** The library and its demos built in the VM; `spike\test.ps1`'s cases run there over SSH (`linux\test.py`: each demo run with its input played, its output read; pictures by the shell's own screen shots); "the same tests pass". |
| L4 | **The desktop's look** (`look_x11.c`): the colour scheme and accent (the settings portal over D-Bus, else XSettings's theme name, else `kdeglobals`), the font (XSettings's `Gtk/FontName`, else fontconfig's `sans-serif`), drawn as AESXCL's own Adwaita or Breeze -- no GTK (GemX dropped GTK for good, 2026-10-28). |
| L5 | **Dialogs and an app.** The file and folder dialogs (the desktop portal's `FileChooser` where there is one, else GemX's own selector), colour and font (GemX's AES's own, as on GemX); GemX's Notepad built for Linux, unchanged. |
| L6 | **FreeBSD.** The FreeBSD VM; the same build (`pkg`: cairo, freetype2, fribidi, the X libraries) and the same tests. |

Later: Wayland (a shell of its own); the desktop's global menu (DBusMenu, KDE Plasma); the other BSDs.

**Not in A8:** GemX's own apps that need more than AESXCL (WebKit, FFmpeg); high DPI (A6's).

## L1

- The VM: Debian 12 (`Debian12.bat headless`), its SSH key's access list made the user's alone (it came from the old
  PC locked to SYSTEM and the administrators, as `gemx\src` did); Debian's packages installed in it: `build-essential`,
  `pkg-config`, `libcairo2-dev` (cairo 1.16.0), `libfreetype-dev`, `libfribidi-dev`, `libx11-dev`, `libxext-dev`,
  `libfontconfig-dev`, `xvfb`, `x11-apps`, `imagemagick`, `rsync`; gcc 12.2.
- `linux\build.py` (on Windows): GemX's `gem\lib\{vdi,aes,theme,sys}` vendored into `D:\claudelocal\aesxcl-linux\stage`
  in GemX's layout and patched there (libvdi's font folder `fonts/` beside the program, as Windows's cairo build has
  it; `Ssystem`'s cookies declared in the copy of the spike's `mintbind.h`), with AES-X's `linux\`, `web\vditest.c`,
  the spike's `prn_stub.c` (no printing yet) and the fonts; sent to the VM as a tar over SSH (`~/axl`, text with LF),
  built there by `linux\build.sh` (the system's `cc` and `pkg-config`, the sources compiled $(nproc) at once):
  `out/lib/libaxvdi.a` and `out/bin/vditest` with `fonts/` beside it.  `py -I linux\build.py run PROG`: PROG on Xvfb
  in the VM, its output shown, its picture brought back to `D:\claudelocal\aesxcl-linux\out\PROG.png`.
- GemX's own `gemsys.c` is Linux's already: built as it is, a program with no GEM.PRG gets its private framebuffer
  (a memfd, `GEM_MODE`'s size, else 1024x768).  `linux\tos_posix.c`: the few TOS calls libvdi makes (as the web's
  and Windows's) and `Ssystem`'s cookie jar (`gemsys.c` keeps the keyboard's layout and the IDT there).
  `linux\x11_screen.c` (L1's alone): the framebuffer white from the start (GemX's starts black: GEM.PRG paints over
  it), shown in one X window (`XPutImage`), written to a PNG with `AXL_SHOT`.

**Done 2026-12-09 (L1):** the web's `vditest` (unchanged) passes in the VM: the workstation 1024x768, four fonts,
the bars, line, rounded box, ellipse, Unifont and Noto Sans text -- "ended: 0 failed"
(`D:\claudelocal\aesxcl-linux\out\vditest.png`); on the VM's Xfce desktop its window is the window manager's, framed
and titled (`vditest-xfce.png`, QEMU's monitor's screen dump).
