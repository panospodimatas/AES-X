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
FreeBSD: FreeBSD 15.1, `D:\98.VMs\Qemu\x64\FreeBSD` (`FreeBSD.bat [headless]`; SSH on 127.0.0.1:2224 with its
`ssh\id_ed25519`; Xfce, logged in by itself; QEMU's monitor on 127.0.0.1:55225), made in L6.

| Step | What |
|------|------|
| L1 | **The build in the VM.** `linux\build.py` run on the host: the sources copied into the VM, built there (`linux\build.sh`: GemX's `libvdi` on cairo, `libaes`, AESXCL), the outputs copied back to `D:\claudelocal\aesxcl-linux`; `gemsys_x11.c` (the framebuffer, the TOS calls on the system's); `hello` draws a VDI test picture into an X window. |
| L2 | **The shell.** `linux\aes_x11.c`, `aes_win.c`'s counterpart: a native X11 window for each AES window (its title, its frame's buttons as the window manager's: `WM_DELETE_WINDOW` the closer, the window manager's moving and sizing as `WM_MOVED`, `WM_SIZED`), `WM_REDRAW` from `Expose`, the work area copied from the framebuffer (MIT-SHM); the mouse (buttons, the wheel as `WM_WHEEL`), the keys (`XLookupString`, an input method's text by XIM, the character as Unicode, GEM's key word); the menu bar a bar in the window; the clipboard (the X selection `CLIPBOARD`, UTF-8); timers. |
| L3 | **AESXCL and the tests.** The library and its demos built in the VM; `spike\test.ps1`'s cases run there over SSH (`linux\test.py`: each demo run with its input played, its output read; pictures by the shell's own screen shots); "the same tests pass". |
| L4 | **The desktop's look** (`look_x11.c`): the colour scheme and accent (the settings portal over D-Bus, else XSettings's theme name, else `kdeglobals`), the font (XSettings's `Gtk/FontName`, else fontconfig's `sans-serif`), drawn as AESXCL's own Adwaita or Breeze -- no GTK (GemX dropped GTK for good, 2026-10-28). |
| L5 | **Dialogs and an app.** The file and folder dialogs (the desktop portal's `FileChooser` where there is one, else GemX's own selector), colour and font (GemX's AES's own, as on GemX); GemX's Notepad built for Linux, unchanged. |
| L6 | **FreeBSD.** The FreeBSD VM; the same build (`pkg`: cairo, freetype2, fribidi, the X libraries) and the same tests. |
| L7 | **The SDK's AESXCL for each target** (added 2026-12-10, for AESBuilder's B9e): `libaesxcl.so` and its headers for Linux's and FreeBSD's CPUs (x64, x32, arm64, arm32), built on Windows with one clang against AESBuilder's sysroots; the same tests on the VMs with what it built. |
| L8 | **NetBSD** (added 2026-12-10, the user): AESXCL on NetBSD 11.1 for x64, x32, arm64 and arm32 -- the SDK for its four CPUs cross-built on Windows (as L7) against sysroots made from NetBSD's own sets and pkgsrc's packages, its tests run on a NetBSD x64 VM and an arm64 one (no native build: below). **Done 2026-12-10**: all four 30 of 31, look-xsettings skipped (no xsettingsd on NetBSD). |

Later: Wayland (a shell of its own); the desktop's global menu (DBusMenu, KDE Plasma); OpenBSD and DragonFly (NetBSD is L8).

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

## L2

- `linux\aes_x11.c`, `spike\aes_win.c`'s counterpart: the AES's server for the one program, inside it.  libaes's calls
  in slot 1 answered at once, or held (`evnt_multi`, `appl_read`) while the X events run (`gemsys_wait`: the X
  connection polled, a timer's deadline the longest wait).  GemX's own `gemsys.c` is built too, its calls to GEM.PRG
  (`gemsys_gem`, `_ask`, `_wait`, `_wake`, `_screen`, `_dirty`, `_shm_*`) renamed out of the way in the copy
  (`linux\build.py`), the rest of it (the keyboard's layout, the code pages, the program's own path) used as it is;
  `linux\x11_screen.c` (L1's) is now `vditest`'s alone, the same calls answered as "no server".
- The screen: one framebuffer the X screen's size, in MIT-SHM's shared memory (`XShmPutImage`; a display elsewhere:
  the process's own, `XPutImage`); what the VDI drew (its dirty tiles) put into each window that shows it, when the
  last `wind_update(END_UPDATE)` comes.
- Each AES window a native X window, the window manager's (S2): its title (`_NET_WM_NAME`, UTF-8), its frame's
  buttons the window's kind's (Motif's hints; no `SIZER`: a fixed size), its place its own (`StaticGravity`).  The
  window manager's frame is learned before the first window opens (`_NET_REQUEST_FRAME_EXTENTS`; Xfce's: 5, 5, 29,
  5), so `wind_calc`'s sums are the real frame's plus the menu bar's.  The window manager's moving and sizing come as
  `WM_MOVED` and `WM_SIZED` (the program's own `wind_set`s told apart: the places it asked, their `ConfigureNotify`s
  awaited), its close button as `WM_CLOSED` (`WM_DELETE_WINDOW`), its activating as `WM_NEWTOP`; `Expose` puts the
  framebuffer back and asks the program for a `WM_REDRAW` (what was under another window).  Overlays (ops 150, 151,
  as on Windows: a `form_dial` dialog, an alert) are frameless windows of ours (override-redirect).
- The mouse: the buttons (a second press within 400 ms: GEM's double click), the wheel (buttons 4 to 7) as
  `WM_WHEEL` (345) to the window under it, 3 lines a notch.  The keys: through the input method (XIM,
  `Xutf8LookupString`), each character as Unicode with GEM's key word (the PC's scan code, as GEM's; the special keys
  from a table); the shift keys for `Kbshift` too.  The cursor: the AES's mouse form as an X cursor.
- The menu bar: a bar at the top of each framed window (as Windows's menu bar), its titles from libaes's copy of the
  program's tree (`GEM MENU 01`); a drop-down a window of ours, the pointer and the keys the menu's while it is open
  (the arrows, Return, Escape), submenus beside their items; `menu_popup` the same menus (`spike\aesx\menu_native.inc`
  patched into libaes's `menu.c`, as on Windows).  Drawn with cairo in Noto Sans (the fonts beside the program),
  plain colours till L4.
- The clipboard: the scrap a folder of ours (`~/.cache/AESXCL/scrap/`), its `SCRAP.TXT` the `CLIPBOARD` selection's
  text both ways: written by the program, ours to give (`UTF8_STRING`, `STRING`, `TEXT`); `scrp_read` asks the
  selection's owner for it; at the end it is handed to a clipboard manager if one runs (`SAVE_TARGETS`).
- `shel_write` starts the program beside this one; `shel_get`/`shel_put`, the default command: kept here.  The file
  selector, for now, GemX's own (libaes's `fsel.c`, built, as on the web).  libaes as the web builds it (all of it but
  `xlate.c`), with Windows's patches but those of its look: `intptr_t` for the pointer-sized fields, `wind_calc` the
  shell's (`aesw_calc`), the overlays' ops, `menu_popup` the shell's.  `tos_posix.c` gains the basepage (`_base`: the
  command line, from `argv`).
- Tests (`AESW_INJECT`, Windows's steps but those of native windows and dialogs; and `mbar:N` the bar's title N
  opened, `mshot:FILE`, `drag:DX,DY`, `scrap`, `scrapw:TEXT`): the web's `aestest` on Xvfb -- its window and dialog,
  keys, the wheel, a click, the bar's menus (an item chosen with `pick:`), the alert answered with Return, the dialog
  (`form_do`) typed into, the window sized and moved -- "ended: 0 failed"; the same driven by real X input
  (`xdotool`: typed text through the input method, é the Atari set's 0x82 as GemX's AES gives it; clicks; the wheel
  both ways); the clipboard both ways (`xclip`, Japanese too); on the VM's Xfce: the frame, title and buttons the
  window manager's, its moving, sizing and closing as the program's messages, the menu opened and chosen with the
  mouse (`D:\claudelocal\aesxcl-linux\out\aestest-xfce.png`, `wm2a.png`, `wm2b.png`).

**Done 2026-12-09 (L2).**  Not yet: the frame's scroll bars (`HSLIDE`, `VSLIDE` and their arrows; Windows has the
system's), an `INCR` (large) selection, the menu bar's keys (F10, Alt), a second monitor's work area.

## L3

- AESXCL built in the VM (`linux\build.sh`): `libaxxcl.a` -- AESXCL's C but the Windows files (`*_win.c`) and
  TCodeEdit's `ax_code.c` (Scintilla: later), its GemX side (`ax_*_gemx.c`: GemX's AES's dialogs, the text drawn with
  FreeType), NappBuilder's descriptors (`ncomp\`), AESBuilder's form files (`form\`) and the C++Builder layer
  (`cpp\ax_vcl.cpp`) -- the same set as GemX's `tools\aesxcl.py` and the web build.  The C++ needs clang
  (`__declspec(property)`, `-fdeclspec`; GCC has none) and a new one: Debian 12's clang 14 refuses the
  two-dimensional properties (`Pixels[][]`, `Cells[][]`), its `clang-19` takes them.  The demos (form1, lists, layout,
  views, tools, bars, dates, canvas, paint, fonts, lang, desc, rsc, and the C++Builder project `cppdemo`) go to
  `out/demos/` as `ax*` (fonts, lang and rsc are also the folders they read), with `fonts/`, `lang/`, `Unit1.dfm` and
  the resources (`spike\testdata\rsc`) beside them.
- AESXCL itself, for X11 (`-DAESXCL_X11`): its drop-downs tell the shell their kind (`AX_SCREEN_KEEP`, as Windows's:
  each an overlay window); the menu bar as Windows's (no program menu first, GemX's D83 way); its text's fonts also
  in the program's `fonts/` (`ax_text_gemx.c`: the VDI's folder; GemX's `/System/Fonts` is not there).  The shell
  answers XBIOS's `Keytbl` with the X layout's own tables (the keycode the scan code plus 8; unshifted, shifted, Caps
  Lock), for AESXCL's Alt and a caption's letter.
- The shell's test steps gain `dlg:N` and `file:NAME`, as GemX's gate ax0 plays them: the next modal box answered
  -- an alert's button with Windows's id's word (1 OK, 2 Cancel, 6 Yes, 7 No; libaes's `form_alert` tells the shell
  its buttons' words and places, `linux\build.py`'s patch), a dialog of the AES's (GemX's colour, font dialogs)
  Return or Escape, the file selector its name (Escape, the name, Return).
- `linux\test.py` (on the host): the build, then each case on one Xvfb in the VM (no window manager), its demo run
  with `AXTRACE=1`, `GEMTRACE=1` and its script as `AESW_INJECT`; every expected line must come, none of the absent
  ones, no step unknown, and it must end.  The cases are gate ax0's -- GemX's `tests\qemu\ax0cases.py`, which is
  `spike\test.ps1` as GemX's own AES answers it (read, not changed) -- the names files (`.HRD`, `.DEF`, `.DFN`) made
  as ax0 makes them, and test.ps1's two of hello's (`menus`, `popup-file-scrap`: the scrap checked in its file).
  Their output and pictures go to `D:\claudelocal\aesxcl-linux\out\test`.

**Done 2026-12-09 (L3): all 27 cases pass** (menus, popup-file-scrap, form-keys, form-edit-anchors, lists-menus,
combo-keys, ai-view, bars-tabs, views, views-ai, paint-box, dates-dialogs, canvas, fonts, lang, tools, descriptors,
rsc-list, -rso, -windom, -noname, -dialog, -hrd, -def, -dfn, cpp-form, layout).  Not here: code-edit (TCodeEdit:
Scintilla, Windows's `n*` steps).  Not yet: the desktop's fonts (fontconfig: L4's), `shot:`'s pictures are the
framebuffer's (the native menu bar is in `wshot:`'s).

## L4

- `linux\look_x11.c` (`aes_native_theme`, as `look_web.c`; `look.c` patched to call it, as the web's): the AES's
  theme made from the desktop's settings, no GTK, no Qt.  The scheme: the settings portal
  (`org.freedesktop.portal.Settings`, `org.freedesktop.appearance` `color-scheme`) over D-Bus -- libdbus loaded when
  it is there (`dlopen`: no build dependency) -- else XSettings's theme name (`Net/ThemeName`: "...-dark"), else KDE's
  `kdeglobals` (its scheme's name, else its window colour).  The accent: the portal's `accent-color`, else
  `kdeglobals`'s (`AccentColor`, else the selection's).  The font's size: XSettings's `Gtk/FontName`, else
  `kdeglobals`'s `font=`.  Drawn as AESXCL's own Adwaita (libadwaita's colours: GNOME, Xfce, MATE, Cinnamon -- the
  suggested action in the accent, round buttons, no frames) or Breeze (KDE, by `XDG_CURRENT_DESKTOP`: `kdeglobals`'s
  own colours where it has them, framed buttons, the default's ring the accent).  `AXL_LOOK=gemx` keeps GemX's
  theme, `AXL_SCHEME=light|dark` sets the scheme; `AXTRACE=1` says what was read ("AESX11: look ...").
- Live: the shell watches XSettings's manager window (`_XSETTINGS_SETTINGS`; GNOME, Xfce and KDE's kde-gtk-config set
  it when the theme is chosen); a change reads the look again and does what GemX's server does: `AP_THEME` to the
  program (its AES reads the look again, `aes.c`; AESXCL draws its forms anew), every window and its bar drawn
  again.  The shell's own menu bar and menus are in the theme's colours (`TC_BAR`, `TC_MENU`, `TC_SELECTION`, ...).
  The step `look` reads it again as a change does.
- libaes's copy: an editor object with no frame (AESXCL's memo) in the theme's colours, as a framed one already is
  (its `WHITE` the window's ground, its `BLACK` the ink; a dark look's memo was white).  GemX's own AES would want it
  too in a dark theme.
- Tests: `linux\test.py`'s `look-xsettings` (xsettingsd on the Xvfb: Adwaita-dark at the start, Adwaita while the
  program runs -- "AESXCL: theme adwaita-light") and `look-kde` (Breeze Dark's `kdeglobals`, an orange accent); the
  portal on the VM's Xfce (`gsettings` `color-scheme` `prefer-dark`, answered by xdg-desktop-portal-gtk: "portal:dark"
  over xfsettingsd's "Xfce, Sans 10"; the setting put back).  Pictures: `D:\claudelocal\aesxcl-linux\out\test\t-look-1.png` (dark),
  `t-look-2.png` (light after the change), `t-kde-1.png`.

**Done 2026-12-09 (L4): all 29 cases pass.**  Not yet: the desktop's font family (the VDI draws with its own folder's,
`fonts/`: Noto Sans; fontconfig's files later), the portal's change signal (`SettingChanged`: a change the desktop
makes through the portal alone, not XSettings, is seen at the next start), KDE's own parts (Breeze's scroll bars,
tabs: AESXCL's own shapes in Breeze's colours).

## L5

- The file and folder dialogs are the desktop's own: `linux\portal_x11.c` asks the desktop portal's file chooser
  (`org.freedesktop.portal.FileChooser`: `OpenFile`, `SaveFile`, `OpenFile` with `directory` for a folder), over
  D-Bus with libdbus loaded (`dlopen`, as L4's settings, which now live there too).  The dialog is the program's
  window's (its parent `x11:XID`, modal); AESXCL's filter is the chooser's (each part's name and patterns, `*.*` as
  `*`, the current one; the one the person had comes back as `FilterIndex`), its file name and folder its own
  (`current_name`, `current_folder`).  Its answer (the request's `Response` signal) is waited for while the shell
  keeps the program's windows drawn and drops their input (`aesx_modal_pump`); the URI is the path.  No D-Bus
  session, no portal or no file chooser in it: GemX's own file selector, as before (`AXL_PORTAL=0`: always).
  AESXCL's `ax_dialogs.c` asks it first under `AESXCL_X11`, as the web's asks the browser.
- Colour and font: GemX's AES's own dialogs (AESXCL's `ax_dialogs_gemx.c`, as on GemX), unchanged.  AESXCL's folder
  dialog on GemX's selector now starts in the current folder when it is given none, so its answer is a whole path
  (it was the name alone).
- GemX's Notepad, unchanged (`AXL_GEMX`'s `apps\notepad`), built as GemX's `tools\axnotepad.py` and the web build it:
  `libaxsci.a` (Scintilla and Lexilla from GemX's package cache, `AXL_PKG`; the lexers Notepad has), its C and C++
  with AESXCL, `-lfontconfig` (its Scintilla platform's).  Its bundle `out/apps/Notepad.gbx`: the program `Notepad`,
  its words in `lang/` (`strings.msg`, `po/*.po`: it finds them by `/proc/self/exe`), `fonts/`.
- Tests (`linux\test.py`): `notepad` (on Xvfb, GemX's selector: typed, saved, a file opened, quit) and `folder` (the
  web's `axfolder`: a folder chosen, its files listed, a file written there); with `-desktop`, on the VM's Xfce (its
  session's display and D-Bus), the portal's GTK chooser answered by xdotool as a person would (the location typed,
  Return): `portal-open` (dates's Open), `portal-notepad` (Notepad's Save as and Open), `portal-folder`.  The Xvfb
  cases leave D-Bus out (the ssh session has one: a portal's dialog would come up on the desktop, not the Xvfb).
  Pictures: `D:\claudelocal\aesxcl-linux\out\test\portal-open.png`, `portal-save.png`, `portal-folder.png` (the
  desktop with the chooser over the program), `t-notepad.png`.

**Done 2026-12-09 (L5): all 34 cases pass** (31 on Xvfb, 3 on the desktop).  Not yet: the save dialog's
`DefaultExt` (the chooser's name is taken as it is), a Wayland parent (`wayland:` handles, with the Wayland shell).

## L6

- The VM: FreeBSD 15.1-RELEASE (-p8), `D:\98.VMs\Qemu\x64\FreeBSD`, from the official cloud image
  (`FreeBSD-15.1-RELEASE-amd64-BASIC-CLOUDINIT-ufs.qcow2.xz`, checked against FreeBSD's `CHECKSUM.SHA256`), set up
  unattended by cloud-init (its `seed.iso`, written by its `mkseed.py`: the user, the SSH key, sudo); then by `pkg`
  the libraries (cairo, freetype2, fribidi, fontconfig, the X libraries), the tests' tools (Xvfb, xdotool,
  ImageMagick, xsettingsd) and a desktop (Xorg, Xfce, LightDM logging in by itself, D-Bus, xdg-desktop-portal-gtk).
  Its `README.txt` has it all.  The compiler is the base system's clang 19.
- Under WHPX, FreeBSD with QEMU's `-cpu max` (this Ryzen's features) corrupts its own memory within minutes:
  kernel panics in its page tables and buffers, programs dying of SIGFPE and SIGABRT -- with or without AVX-512,
  PCID, the XSAVE variants, X, a display device or more than one processor.  With `-cpu qemu64` (all FreeBSD's
  packages need) none of it: `FreeBSD.bat`'s default.  (Debian 12 runs with `max`.)  X needs its framebuffer driver
  named (`scfb`: no DRM driver under QEMU).
- The same build (`linux\build.sh`; `linux\build.py` with `AXL_VM`, `AXL_PORT=2224` and `AXL_TOP` its own folder,
  `D:\claudelocal\aesxcl-freebsd`).  On a BSD it takes `linux\bsd_compat.h` into every source (`-include`) for what
  GemX's and AESXCL's sources ask of Linux -- the program's own path by `/proc/self/exe` (gemsys.c, Notepad's
  `lang/`, AESXCL's trace and `ExeName`: `KERN_PROC_PATHNAME`, `linux\bsd_posix.c`) and the AES server's
  `SO_PEERCRED` (FreeBSD's `LOCAL_PEERCRED`) -- and links libintl and libstdthreads (gettext, C11 threads); C++ with
  the system's `clang++` where there is no `clang++-19`.  GemX's and AESXCL's files as they are.
- Found by FreeBSD's clang (an error there, gcc's silence on Linux): AESXCL's `ax_gemx.c` called `Keytbl()` with no
  declaration of it, so C took it as returning an `int` and cut the tables' 64-bit pointer -- now declared in
  `spike\compat\osbind.h`, as the web's has it.
- `linux\test.py`: the cases' folder its real path (`pwd -P`: FreeBSD's `/home` is `/usr/home`, the programs'
  `getcwd()`'s); the desktop session's environment by `procstat -e` where there is no `/proc`; longer waits for a
  just-booted desktop (xsettingsd's 2 s, the portal's first chooser 75 s: Debian's first run after a boot missed
  both, its second passed).  Run:
  `set AXL_VM=D:\98.VMs\Qemu\x64\FreeBSD`, `AXL_PORT=2224`, `AXL_TOP=D:\claudelocal\aesxcl-freebsd`, then
  `py -I linux\test.py -desktop`.
- Pictures: `D:\claudelocal\aesxcl-freebsd\out\test\portal-save.png` (Notepad on FreeBSD's Xfce, the portal's GTK
  "Save as" over it), `portal-open.png`, `portal-folder.png`, `t-notepad.png`.

**Done 2026-12-10 (L6): the same 34 cases pass on FreeBSD 15.1 as on Debian 12** (31 on Xvfb, 3 on the
desktop's portal), from one build script and one test script -- A8's "done when the same tests pass on Linux and
on FreeBSD".  Later, as planned: Wayland, the desktop's global menu, the other BSDs (`bsd_compat.h` already
answers NetBSD's and DragonFly's own path; OpenBSD has none).

## L7

Added after L6 (2026-12-10): A9 (macOS) wants the user's Mac, and the user has put macOS aside; AESBuilder's B9e
(forms programs for Linux and FreeBSD) waits for AESXCL for each target, which is AES-X's work (the user,
2026-12-09).  AESBuilder's target files (`targets\NAME.ini`) want `include\aesxcl\aesxcl.h` and `lib\libaesxcl.so`.

- `linux\cross.py` (on Windows): linux\build.py's tree (`vendor()`, the same patches) compiled by llvm-mingw's clang
  23 (`AXL_LLVM`) for each target, its triple AESBuilder's, against AESBuilder's sysroots (`AXL_SYSROOTS`,
  `D:\claudelocal\sysroots\NAME`: the distributions' own packages) -- `linux\build.sh`'s files and flags, `-fPIC`.
  Into `AXL_CROSS` (`D:\claudelocal\aesxcl-sdk`): `targets\NAME\lib\libaesxcl.so` (one library: GemX's libvdi on
  cairo, gemsys.c, the TOS calls, GemX's libaes and theme, the X11 shell with its look and portal, AESXCL's C and
  its C++Builder layer: 67 objects, 5 to 6 MB), `targets\NAME\include\aesxcl` (GemX's `tools\aesxcl.py`'s six
  headers), `targets\NAME\fonts`; and `NAME\out`, the tests' programs (hello, the 15 demos, Notepad) linked with that
  library (`$ORIGIN/../lib`).  About 20 s a target.
- What the sysroots lack, `-extra` takes from the systems' own VMs into `sysroot-extra\NAME\usr`:
  - FreeBSD 14.5's base packages have no C11 threads (`threads.h`, libstdthreads) and no `bsm/audit.h`
    (`sys/ucred.h`'s): FreeBSD 15.1's, the VM's; libstdthreads from its `/usr/lib` (x64) and `/usr/lib32` (x32); for
    arm64 and arm32 (no such VM) one to link with alone, FreeBSD's symbols and their version (`FBSD_1.3`) -- the
    system's own at run time.
  - FreeBSD's C++: 14.5's libc++ headers (the sysroot's) are LLVM 21's, but FreeBSD 15.1's `libc++.so.1` is LLVM
    19's, and clang's own (llvm-mingw's) are LLVM 23's: built with either, Scintilla's `std::hash` wanted
    `std::__1::__hash_memory`, which 15.1's library has not (Notepad would not start).  The C++ is built with 15.1's
    headers (the VM's `/usr/include/c++/v1`): a newer libc++ runs it too.
  - Debian's sysroots have no GUI libraries: for x64 the Debian VM's (its `-dev` packages, L1's): the headers and
    every library cairo, freetype, fribidi, X11, Xext and fontconfig need (`ldd`'s), the C library's own left to the
    sysroot.  Linux's x32, arm64 and arm32 want Debian's packages for those CPUs (a download: the user's yes).
    Later the same day: the libraries are now a fixed list (`SONAMES`, the 20 that `ldd` gives on x64, the same
    packages on every CPU) taken from the VM's own `/usr/lib/TRIPLET` for x64 and for x32 (the VM already has the
    i386 ones, at the same versions), and for arm64 and armhf from Debian's packages that `linux\debian-debs.sh`
    fetches into the VM (`~/axl-debs/ARCH`: 19 packages, 3.9 MB a CPU, each checked against the SHA256 its
    packages.debian.org page states; the user's yes, 2026-12-10), unpacked with `dpkg-deb -x`.  No header package
    is fetched: the seven `-dev` packages are `Multi-Arch: same`, their headers the same on every CPU, the VM's
    serve.  x64's `sysroot-extra` came out byte for byte as before.
- `linux\test.py -cross NAME`: those programs sent to the VM as they are (nothing built there), the cases run as
  before, their output in `AXL_CROSS\NAME\test`.  FreeBSD x32 runs on the 64-bit VM (15.1's `/usr/lib32`), the
  sysroot's i386 GUI libraries sent beside it (`LD_32_LIBRARY_PATH`).  An SSH command that does not answer in its
  time is now a failed case, not the end of the run.

**Done 2026-12-10 (L7) for FreeBSD's four CPUs and Linux x64.**  Tests:
- FreeBSD x64: all 34 cases pass.
- Linux x64 on Debian 12: all 34 pass.  `portal-notepad` once missed its second chooser; it passed 3 times of 3
  after.  The test's xdotool answering is the weak part, as in L6.
- FreeBSD x32: the 31 Xvfb cases pass.  The 3 portal cases fall back to GemX's selector, as they should: the VM has no
  32-bit libdbus (`dlopen`), and the sysroot has none either.
- FreeBSD arm64 and arm32: built (the library, the programs), ELF and symbol versions checked; not run (no such VM).
- The SDK as AESBuilder uses it: `demo\form1.c` (C) and the C++Builder project, compiled with nothing but
  `targets\NAME\include\aesxcl` and linked with `-laesxcl`, AESBuilder's flags.  They run on FreeBSD x64 and form1 on
  Debian (the library found by `LD_LIBRARY_PATH`).

For AESBuilder:
- A program needs `libaesxcl.so` found when it runs: beside it with `-Wl,-rpath,$ORIGIN`, or `LD_LIBRARY_PATH`.
  It also needs `fonts\` beside it (libvdi's folder).
- Its FreeBSD target files build C++ with clang's own libc++ headers (LLVM 23).  A program whose code wants a
  newer libc++'s symbol (`std::hash` of a string, for one) would not start on FreeBSD 15.1.  The fix is
  `-nostdinc++ -isystem` this SDK's `sysroot-extra\NAME\usr\include\c++\v1`.  The C++Builder demo wants none.

**Done 2026-12-10 (L7, later) for Linux x32, arm64 and arm32**, their GUI libraries as above:
- Linux x32 on the 64-bit Debian 12 VM (its i386 libraries): all 34 cases pass, the 3 portal cases (`-desktop`)
  included -- unlike FreeBSD x32, the VM has a 32-bit libdbus, and the desktop's file chooser answers.
- Linux arm64 and arm32: built (the library, the programs); ELF checked (AArch64; ARM EABI5 hard-float), each
  asking for Debian's loader (`ld-linux-aarch64.so.1`, `ld-linux-armhf.so.3`).
- Then run on the arm64 Debian 12 VM, `D:\98.VMs\Qemu\Aarch64\Debian12` (TCG, emulated; `Debian12.bat headless`;
  SSH on 127.0.0.1:2224 with its `ssh\id_ed25519` -- the FreeBSD VM's port too, so one of them at a time; it has
  Debian's arm64 and armhf GUI libraries, the same versions as the SDK's), `linux\test.py -cross NAME` with
  `AXL_VM` and `AXL_PORT` set to it; `xvfb` and `xsettingsd` installed there for the tests (3.1 MB, the user's yes,
  2026-12-10).  Linux arm64: all 31 Xvfb cases pass.  Linux arm32 (armhf, on the same 64-bit VM): all 31 pass.
  The 3 portal cases (`-desktop`) were not run there: they want xdotool, ImageMagick and xdg-desktop-portal-gtk
  (24.7 MB), and the portal's code is the same on every CPU (passed on Linux x64 and x32).

- FreeBSD arm64 and arm32, then run on a FreeBSD 15.1 arm64 VM made for it (2026-12-10, the user's yes):
  `D:\98.VMs\Qemu\Aarch64\FreeBSD` (TCG, emulated; `FreeBSD.bat`; SSH on 127.0.0.1:2225, its own key; its
  `README.txt`), from FreeBSD's `FreeBSD-15.1-RELEASE-arm64-aarch64-BASIC-CLOUDINIT-ufs.qcow2.xz` (593.7 MB, checked
  against `CHECKSUM.SHA256`) set up by cloud-init as the x64 one.  Its first boot brought the base system up to
  15.1-p8 by itself: 537 MiB of FreeBSD's base packages, not in the list the user was given (the x64 VM did the
  same in L6) -- said so to the user.  armv7 programs run on it by FreeBSD's lib32 (`/usr/lib32`, the image's).
  For the tests only Xvfb and xsettingsd (about 9 MB by pkg): Xvfb by `pkg add -M` without `mesa-dri`, whose LLVM,
  Python and Perl (about 366 MB) Xvfb loads only for OpenGL.  No cairo there: `linux\test.py -cross` sends the
  sysroot's GUI libraries beside the programs for `freebsd-arm64` too (`~/axl/lib`, `LD_LIBRARY_PATH`) as for
  `freebsd-x32` and `freebsd-arm32` (`~/axl/lib32`, `LD_32_LIBRARY_PATH`).  FreeBSD arm64: all 31 Xvfb cases pass.
  FreeBSD arm32: all 31 pass.

So all eight targets' SDKs have run their tests: 34 of 34 on Linux x64, x32 and FreeBSD x64 (portal included);
31 of 31 Xvfb cases on the four arm targets (no desktop there); 31 of 34 on FreeBSD x32 (its portal: below).

Not yet: FreeBSD's 32-bit portal (a 32-bit libdbus); the portal on the arm VMs (their desktop's tools).

## L8

Added 2026-12-10 (the user): NetBSD beside FreeBSD, for the same four CPUs.  Planned:

- The code: `linux\bsd_compat.h` and `bsd_posix.c` answer NetBSD's own path already (`KERN_PROC_ARGS`'s
  `KERN_PROC_PATHNAME`).  Still wanted: the AES server's peer check (Linux's `SO_PEERCRED`) by NetBSD's
  `LOCAL_PEEREID` (its `struct unpcbid`); C11 threads (NetBSD has them: which library links them, to be seen);
  libintl from pkgsrc's gettext, as FreeBSD's from ports.
- L8a, NetBSD x64 (as L6): a NetBSD 11.1 amd64 VM (its live image) in `D:\98.VMs\Qemu\x64\NetBSD` (WHPX with `-cpu qemu64` from the
  start, FreeBSD's lesson; its own SSH key and port); pkgsrc's binary packages for the libraries and the tests'
  tools; `linux\build.py` and `linux\test.py` with `AXL_VM`, `AXL_PORT`, `AXL_TOP`: the same 34 cases.
- L8b, the SDK (as L7): sysroots for `netbsd-x64`, `netbsd-x32`, `netbsd-arm64`, `netbsd-arm32` in
  `D:\claudelocal\sysroots` (AESBuilder's place and layout; NetBSD's sets base, comp, xbase, xcomp for amd64, i386,
  aarch64, earmv7hf, and pkgsrc's packages for cairo, fribidi and what they need); `linux\cross.py`'s four NetBSD
  targets, LLVM's NetBSD triples.  AESBuilder's `targets\netbsd-*.ini` are AESBuilder's to add.
- L8c, the runs: x32 on the x64 VM (NetBSD's 32-bit compatibility); arm64 on a NetBSD arm64 VM (emulated, as the
  arm Debian and FreeBSD ones); arm32 on it if NetBSD/aarch64's 32-bit compatibility runs earmv7hf programs (to
  be seen; else built and checked only).
- Downloads (the images, the sets, the packages: about 1.5 to 2 GB in all) listed with their sizes for the user's
  yes before each.

**Done 2026-12-10.**  As planned, with these differences:

- No native build on the VM (L6's way): pkgsrc's clang and LLVM would be about 200 MB more, for what the
  cross-built SDK already shows.  The VM runs the tests only.
- `linux\netbsd-sysroot.py` (new) makes the four sysroots.  For each it downloads the sets base, comp, xbase and
  xcomp from cdn.netbsd.org and checks each against its folder's SHA512.  It adds pkgsrc's packages for cairo and
  fribidi and everything they need, read from pkg_summary; pkgsrc publishes no checksums, so it checks each
  package's FILE_SIZE.  It keeps only the libraries and headers, and copies links as files (Windows).
- `linux\cross.py`'s NetBSD targets.  GUI libraries come from /usr/pkg (pkgsrc) and /usr/X11R7 (X's own).
  - Libraries: `-lintl -lpthread -lrt -lgcc_s`: C11 threads are in libpthread, shm_open in librt, and the C++
    unwinder in libgcc_s.
  - Paths: `-rpath /usr/pkg/lib:/usr/X11R7/lib`.
  - C++: GCC's libstdc++ (`-stdlib=libstdc++`).
  - arm32 needs two more things.  lld lacks the emulation clang asks for (`armelf_nbsd_eabihf`), so it gets
    `-m armelf_linux_eabi`.  Its ptrdiff_t is a long, not an int, so Scintilla needs `PTRDIFF_DOESNT_ALIAS_INT`
    (Scintilla's own switch, Haiku's).
  - x32 gets `-mstack-alignment=16`.  LLVM keeps i386 NetBSD's stack at 4-byte alignment, but a 64-bit NetBSD's
    32-bit libc uses SSE and needs 16.
- `linux\bsd_posix.c`: the AES server's peer check uses NetBSD's `LOCAL_PEEREID` (`struct unpcbid`).
- `linux\test.py`:
  - Adds X's and pkgsrc's folders to the VM's PATH.
  - Uses coreutils' `gstdbuf`, or no stdbuf where there is none (the arm VM, and the 32-bit runs: gstdbuf's
    preloaded library is 64-bit).
  - Sends the sysroot's libraries to `~/axl/lib32` (32-bit) or `~/axl/lib` (arm64).
  - For the 32-bit runs it also sends the set's own base libraries (libc and the rest).  On the amd64 VM,
    fontconfig from the i386 X set called the amd64 system's 32-bit expat and libc with a 4-byte stack, and
    libc's SSE crashed.  On NetBSD i386 they are one build, so this mix happens only in the test.
  - A case whose tool the VM lacks is reported as skipped (`needs`).  look-xsettings needs xsettingsd, which is
    neither in NetBSD's base nor in pkgsrc.
- The VMs.  Each has a README.txt; no password is used anywhere.
  - `D:\98.VMs\Qemu\x64\NetBSD`: the amd64 live image, WHPX with `-cpu qemu64`, SSH 2226.  Set up by
    typing setup.sh at its console, through QEMU's monitor.  Packages: cairo, fribidi and coreutils.
  - `D:\98.VMs\Qemu\Aarch64\NetBSD`: arm64.img, TCG, SSH 2227.  Set up through its serial console
    (console.py).  For arm32 its kernel runs 32-bit programs (compat_netbsd32), but the image has no 32-bit
    userland.  The earmv7hf set's loader was added at /emul/netbsd32/libexec/ld.elf_so; the libraries come
    from the sysroot.

Results (cases passed of 31, as linux\test.py -cross NAME):

| Target | VM | Result |
|---|---|---|
| netbsd-x64 | x64 NetBSD | 30, look-xsettings skipped |
| netbsd-x32 | x64 NetBSD, 32-bit compatibility | 30, look-xsettings skipped |
| netbsd-arm64 | arm64 NetBSD (TCG) | 30, look-xsettings skipped |
| netbsd-arm32 | arm64 NetBSD, 32-bit compatibility | 30, look-xsettings skipped |

Downloads (all 2026-12-10, from cdn.netbsd.org), about 1.77 GB:

| What | Size |
|---|---|
| NetBSD-11.1-amd64-live.img.gz, `/pub/NetBSD/images/11.1/`, SHA512 checked | 503.6 MB |
| arm64.img.gz, `NetBSD-11.1/evbarm-aarch64/binary/gzimg/`, SHA512 checked | 432.5 MB |
| pkgsrc's pkg_summary.bz2 for the four CPUs | about 16 MB |
| packages for the x64 VM (cairo, fribidi, coreutils: 11 packages) | about 8.7 MB |
| netbsd-x64's sets and packages | 149.6 MB |
| netbsd-x32's sets and packages | 265.0 MB |
| netbsd-arm64's sets and packages | 133.2 MB |
| netbsd-arm32's sets and packages | 263.5 MB |

The sets and packages are kept in `D:\claudelocal\sysroots\dl\netbsd\ARCH`.  The sysroots take 426 to 654 MB
each.  AESBuilder's `targets\netbsd-*.ini` are still AESBuilder's to add.
