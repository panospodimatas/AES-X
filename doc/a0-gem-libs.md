# A0 audit: WinDom, CF-Lib, FlyDials for AESXCL (2026-12-02)

Read-only audit. Nothing was built or run; every claim is from reading the files named. "unverified" marks
what I did not read to the end. Sources: `D:\claudelocal\wt\GemX\third_party\{windom,cflib,flydials}` (the GemX
copies, with the GemX patches), the three `README.GemX`, and `gem\lib\gemlib` + `gem\lib\aes\aes.h` for context.
WinDom's HTML documentation (`doc/html/index.html`, named in its README) is not in the tree (README.GemX keeps
only sources, headers, tutorial and demo); I used the Doxygen comments in `src/*.c` and `include/`.

Sizes (wc -l): WinDom `src/` 32,766 + `include/` 2,427 + demo 2,280; CF-Lib 15,577 (all `.c .h .rsh`) + demo 964;
FlyDials `src/` 10,464 + `include/flydial/` 1,174 + test 113.

## 0. Findings that apply to all three (read this first)

1. **Pointer width.** All three assume a 32-bit `long` that holds a pointer. libaes declares `USERBLK.ub_parm`,
   `PARMBLK.pb_parm` and `OBSPEC.index` as `long` (`gem/lib/aes/aes.h` lines 255, 298, 273). On GemX (LP64) that is
   64 bits and works. On Windows (llvm-mingw, LLP64) `long` is 32 bits: `ub_parm = tree[i].ob_spec.index` (CF-Lib
   `userdef.c:484`, FlyDials `OBJC.C:1020`, WinDom `xobjc_extend.c:_xobjc_init_type`) would drop half of a pointer.
   Counts of `(long)` casts: WinDom 146, CF-Lib 18, FlyDials 28; uses of `ob_spec.index`: 14 / 14 / 28. A Windows
   libaes needs those three fields widened, and the libraries a mechanical `long` -> `intptr_t` pass.
2. **Pointers in AES message words.** WinDom's `ADR(p)` (`mt_wndm.h:87`) splits a pointer in two 16-bit words;
   `mt_WindSetStr/SetPtr` (`wind_set.c:526,564`) and `wind_set.c:109` rebuild it as `(par1<<16)|par2`;
   `evnt_windom.c:61` reads an `OBJECT*` from `buff[5..6]` for `MN_SELECTED`, written at `menu_execcmd.c:105` and
   `mnscroll.c:280`. GemX's AES uses four words per pointer (`gem.h` header comment). Whether these paths work on
   GemX for heap above 4 GiB: unverified. On Windows x64 they do not; about 25 call sites to rewrite.
3. **Atari OS calls.** All three call GEMDOS/XBIOS directly (`Fopen`, `Dgetpath`, `Pexec`, `Malloc/Mxalloc`,
   `Supexec`, `Ssystem`, `Keytbl`, `Getrez`, `Bconout`, `Fselect`, the cookie jar at `0x5A0`); lists per library
   below. An in-process Windows shell needs a `winos` shim (about 25 functions) or the call sites go.
4. **Direct-to-screen drawing.** FlyDials (and WinDom's `FormBegin`, `w_get_bkgr`, popups) save the screen with
   `vro_cpyfm` and draw modal dialogs and popups on the physical screen, outside any window. The proposal's
   Windows look is one Win32 window per AES window; a screen-level dialog then needs a full-screen overlay
   surface in the shell. libaes already has `form.c`, `fsel.c`, `fnts.c`, `wdlg.c`, `menu_popup`, `lbox_*`
   (`aes.h` 489-660), so most of this is covered below the libraries.
5. **The GemX patches carry over.** WinDom's `ot_objc_styled` calls (`xobjc_draw.c:699-760`, under `__GEMX__`) and
   FlyDials' (`OBJC.C:21,310,452,590,779,845`) use a libaes function (`objc.c:638`), so with the unchanged libaes
   client half on Windows they work there too (apart from item 1). Without `__GEMX__` WinDom draws its 3D objects
   with VDI calls (`ub_but3d`, `ub_box3d`... in `xobjc_draw.c`); unverified.
6. **gemlib is thin.** `gem/lib/gemlib/mt.c` (1,376 lines) and `gemlib.c` (569) forward `mt_*` calls to `aes.h`/
   `vdi.h` and add GRECT helpers; `mint/osbind.h` is GemX's trap macros. On Windows gemlib is rebuilt over
   libaes/libvdi (easy); `osbind.h` is replaced (item 3).

---

## 1. WinDom 2.0.1 (LGPL-2.1-or-later; Béréziat, Bercegeay, Opichal; 2006)

### 1.1 What it provides

Everything is `mt_Xxx(APPvar *app, ...)` with a `static inline Xxx()` wrapper over the global `gl_appvar`
(`include/windom.h`, `include/mt_wndm.h`).

- **Application layer** (`appl_init.c`, `appl_*.c`): `ApplInit/ApplExit`, `ApplSet/ApplGet` (look: `APS_*`,
  flags `FLG_*`, `mt_wndm.h:481-518`), `ApplName`, `ApplWrite`, `ApplControl`. `APPvar` holds `aes_global`, VDI
  handle, desktop work area, planes, `EVNTvar` (event parameters), `WINvar` (window list, front window), private data.
  `ApplReInit` (`appl_init.c:163-336`) probes `appl_getinfo` into `app->aes4` (`AES4_*`) and emulates what is missing.
- **Window layer** (`wind_*.c`, `std_evnt.c`): `WindCreate/Open/Close/Delete`, `WindSet/Get/XGet/SetStr/SetPtr`,
  `WindCalc`, `WindFind`, `WindHandle`, `WindTop`, `WindSlider`, `WindClear`. `struct _window` (`mt_wndm.h:237`):
  handle, `status` (`WS_*`), `W_GRAFPORT` (own VDI handle + clip), `W_MENU`, `W_FORM tool` (toolbar), icon data,
  name/info, min/max, scroll position `xpos/ypos` (long) in units `w_u/h_u`, `binding` (events), `data`. Extra
  `WF_*` (`WF_ICONTITLE`, `WF_HILIGHT`, `WF_COMPONENT`...), emulated iconify/bottom/modal/untoppable windows
  (`evnt_windom.c`), default handlers `std_*` (close -> `WM_DESTROY`, move, size, full, top, sliders, arrows).
- **Event dispatch** (`evnt_windom.c`, `evnt_list.c`, `do_update.c`): `EvntWindom(flags)` replaces `evnt_multi`
  (forces `MU_BUTTON|MU_KEYBD|MU_MESAG`, line 495) and dispatches to handlers registered per window or per
  application: `EvntAttach/DataAttach` (replace), `EvntAdd/DataAdd` (chain, `EV_TOP/EV_BOT`), `Delete/Remove/Clear/
  Enable/Disable/Find/Exec`. Handler: `void f(WINDOW *win, short buff[8], void *data)`. Messages are AES `WM_*`,
  `MN_SELECTED`, `AP_TERM` plus its own `WM_XBUTTON 3`, `WM_XKEYBD 2`, `WM_XTIMER 1`, `WM_XM1/XM2`, `WM_FORM 0x4402`,
  `WM_TOOLBAR`, `WM_DESTROY 0x4400`, `WM_PREREDRAW`, `WM_ICONDRAW`, `WM_SLIDEXY`, line/page messages
  (`mt_wndm.h:630-707`). `_do_update` walks the window's rectangle list (`WF_FIRSTXYWH/NEXTXYWH`, or
  `WF_FIRSTAREAXYWH`) and calls `WM_REDRAW` per rectangle with the clip set. `EvntExec` is reentrancy-safe
  (`EVM_IN_USE/EVM_DELETED`, `evnt_list.c:552`). Shortcuts: menu keys (`menu_execcmd.c`), ALT+letter after `[` in an
  object's string for forms and toolbars (`frm_keybd_ev.c`).
- **Object attach / callback** (`objc_attach.c`): `ObjcAttachVar` (int = value when selected; radio style),
  `ObjcAttachBit`, `ObjcAttachFormFunc/TBFunc/MenuFunc` (`void f(WINDOW*, int obj, int mode, void *data)`; menu form
  adds `title`). One `BIND` array per form/toolbar/menu. Callbacks fire only for objects `__win_form_do` returns:
  EXIT, and TOUCHEXIT on press (`frm_buttn_ev.c:62-139`); a plain selectable only updates its bound variable.
  `RsrcUserDraw(mode, win, idx, func, data)` (`rsrc_userdraw.c`) is a per-object draw callback with the clip set.
  `DataAttach/Search/Delete` (`data.c`): per-window data keyed by a magic long.
- **Form / dialog handling** (`form_*.c`, `frm_*.c`): `FormCreate` (non-modal form window, tree optionally
  duplicated, sliders added if larger than the screen), `FormAttach/Resize/Save/Restore`, modal window forms
  `FormWindBegin/Do/End`, classic `FormBegin/End` (screen save), `FormAlert(fmt...)`, `FormThumb/ThbSet/ThbGet` (tab
  pages: button shows one page box, hides the rest), `ObjcDup/NDup/Free`, `ObjcEdit` (also XEDIT),
  `ObjcChange/Draw/WindDraw` (`OC_FORM/OC_TOOLBAR/OC_OBJC`, `OC_MSG`). `__win_form_do` re-implements `form_do` for
  window forms (hit test `objc_find`, radio by sibling scan, EXIT via a blocking `graf_mkstate` loop). Keys
  (`frm_keyhd.c`): shortcut, Return = DEFAULT, Undo/Help objects, Up/Down move between editable fields; Tab not
  handled there (unverified elsewhere). Toolbars: `WF_TOOLBAR`, `WM_TOOLBAR`, `OC_TOOLBAR`.
- **Extended object types** (`xobjc_extend.c:_xobjc_extended`, `xobjc_draw.c`, `globals.h:137-139`): the resource's
  `ob_type` high byte becomes `G_USERDEF | (xtype << 8)` via `RsrcXtype(RSRC_XTYPE|RSRC_X3D)`: `DIALMOVER 0x11`,
  `DCRBUTTON 0x12` (shortcut 3D button), `UNDERLINE 0x13`, `TITLEBOX 0x14` (group box), `CIRCLEBUT 0x16`,
  `KPOPUPSTRG 0x18`, `SLIDEPART 0x19`, `XBOXLONGTEXT 0x09` (multi-line), `ONGLET 0x10` (tab), `MENUTITLE 0x0F`,
  `XEDIT 0x0E` (own editor: cursor, block, clipboard; `xobjc_xedit.c` 522 lines), `XCICON 0x0D` (colour icon,
  `cicon.c` 947 lines), `USERDRAW 0xFF`, `XSMENU 0x01`; internal `XTEDINFO 0x0B`, `XBFOBSPEC 0x0A`, `XFREESTR 0x0C`.
  Defined but not converted: `HELPBUT 0x15`, `POPUPSTRG 0x17`, `LONGINPUT 0x1A`, `UNDOBUT 0x1F` (only searched by
  `frm_keyhd.c`). `udlib_*.c` is the dispatch layer for loadable LDG libraries; GemX switched LDG off (`ldg.h` stub)
  and uses only the builtin `xobjc_*`.
- **Lists, popups, sliders, other**: `MenuPopUp(data,x,y,max,size,item,mode)` (`popup.c` 806 lines; `char*` array;
  `P_LIST` scroll bar, `P_CHCK`, `P_WNDW`); in-window menus drawn by WinDom (`comp_menu.c`, `MenuTnormal/Icheck/Text`,
  `mnscroll.c`); sliders as object sets (`Slid*`, `slid_*.c`; callback `f(WINDOW*, int, short value, void*)`;
  `SLD_HORI/VERT`, `SLD_IMME/DIFF`); mouse sprites (`MouseWork`); **frames** (`Frame*`, HTML-frame-like split
  windows; used by `demo/win-fram.c`; deprecated); **components** (`Comp*`, `comp_*.c` ~3,000 lines: `COMPONENT`
  tree, `CLT_VERTICAL/HORIZONTAL/STACK` flex layout, `LGRECT` long coordinates, focus `CM_GETFOCUS/LOSEFOCUS/REFLOW`,
  per-component event lists, slider, splitter, menu, window widgets). Headers say "experimental"/"FIXME"; compiled
  (`files.mak`) but not used by `demo/` or `examples/` (grep). No list box, tree view, grid or combo edit.
- **Resource** (`rsrc_*.c`, `xrsrc.c`): `RsrcLoad`, `RsrcXload/Xfree/Gaddr/Ghdr` (own RSC loader, `rscHDR`; GemX patch
  reads through the AES, `rsrc_xload.c:279`), `RsrcXtype`, `RsrcFixCicon/FreeCicon`, `RsrcUserDraw`.
- **Memory/string helpers**: `Galloc`, `ObjcString/StrCpy/StrFmt`, `conv_path` (TOS<->MiNT), `keybd2ascii/GemCode2Ascii`,
  `rc_set/rc_lset/rc_lintersect` (LGRECT), `GrectCenter`, `list.c` (`listAppend/Insert/Remove/ForEach`, 77 lines),
  `ConfRead/Inquire/Write` (`windom.cnf`, `HOME=`).
- **Drawing helpers**: `ClipOn/ClipOff` (per-window VDI handle), `w_get_bkgr/w_put_bkgr`, `move_work.c` (scroll by
  blit), palette `w_getpal/w_setpal`, fonts (`VstLoadFonts`, `FontName2Id`, `FontSel`, `vqt_xname`), `FselInput`.
- **Atari-protocol layers** (skip): AV protocol `Av*`, BubbleGEM `Bubble*` (external daemon via AES messages),
  `ShelWrite` (`Pexec`).

### 1.2 AES/VDI calls underneath (grep of `mt_` calls in `src/*.c`)

- **appl_** `init exit find write search tplay control getinfo` (11 uses; types `AES_MESSAGE/WINDOW/PROCESS/MOUSE/
  MENU/NAES`, 7: `appl_init.c:245-295`); **evnt_** `multi` (the only loop; all `MU_*`; `bclicks` 258), `timer`, `mesag`;
  messages used: `WM_REDRAW TOPPED UNTOPPED ONTOP NEWTOP BOTTOMED ICONIFY UNICONIFY ALLICONIFY MOVED SIZED FULLED
  CLOSED ARROWED HSLID VSLID`, `MN_SELECTED`, `AP_TERM`, `FNT_CHANGED`.
- **wind_** `create open close delete get set set_str calc find update(BEG/END_UPDATE, BEG/END_MCTRL) new xget_grect`;
  modes `WF_WORKXYWH CURRXYWH PREVXYWH FIRSTXYWH NEXTXYWH FIRSTAREAXYWH TOP BOTTOM ICONIFY UNICONIFY TOOLBAR MENU
  BEVENT HSLIDE VSLIDE HSLSIZE VSLSIZE`; window 0 = desktop (`WF_TOP`, `WF_WORKXYWH`).
- **objc_** `draw(_grect) find offset change edit`; **form_** `alert dial center button keybd do`; **menu_** `bar
  tnormal text icheck` (desktop menu only); **rsrc_** `load gaddr obfix`; **graf_** `mouse` (60 uses; `M_ON/M_OFF`,
  `M_SAVE/M_RESTORE`), `mkstate` (37), `handle`, `growbox shrinkbox dragbox slidebox rubberbox`; **shel_** `envrn`
  (17) `write find read help`; **scrp_** `read`; **fsel_** `exinput`; **fnts_** `create do delete get_name`.
- **VDI** `v_opnvwk/v_clsvwk` (one per window + one for userdefs), `vs_clip(_off,_pxy)`, `vsf_* vsl_* vsm_*`, `vswr_mode`,
  `vst_font point height color effects alignment rotation load_fonts unload_fonts`, `v_gtext v_ftext v_bar v_pline
  v_pmarker vr_recfl vro_cpyfm vrt_cpyfm vr_trnfm v_hide_c v_show_c`, `vq_extnd vq_color vs_color vq_gdos vq_vgdos`,
  `vqt_extent f_extent width name attributes fontheader xfntinfo ext_name`, `vqf_attributes`.
- **Beyond AES 4**: `WF_FIRSTAREAXYWH` + `wind_xget_grect` (MagiC/XaAES), `appl_control`, `appl_search`, `appl_getinfo`
  extension bits, `WF_TOOLBAR/WF_MENU` (a shell may refuse; WinDom then draws both itself), NVDI/FSM calls (only when
  GDOS is reported), MagiC `fslx_*` (`AES4_FSLX`). No `wdlg_*`/`lbox_*` (grep).

### 1.3 Atari dependencies that will not exist on Windows

- Memory: `Galloc` -> `Malloc/Mxalloc(MGLOBAL)` (`galloc.c:87-89`), `Mfree` (`appl_exit.c:66`).
- Cookies: `get_cookie.c` (`Ssystem`, `Supexec`, `0x5A0`), `cookieptr.c`, `vq_mint/vq_magx/vq_extfs`; used in `fsel.c:316`,
  `galloc.c:78`, `objc_str3d.c:47`, `bubble_modal.c:79,114`. A stub answering "none" suffices.
- TOS file calls: `rsrc_xload.c:312-346` (`Fopen/Fseek/Fread/Fclose`; unneeded if resources load via libaes),
  `xobjc_xedit.c:124-148` (clipboard file), `shel_write.c:106-172` (`Dgetdrv/Dgetpath/Dsetpath`, **`Pexec`**), `fsel.c:171`,
  `conf_read.c:221`, `vq_extfs.c:51-58` (`Dpathconf`).
- Keyboard: `Keytbl` in `keybd2ascii.c:81`, `xobjc_xedit.c:109`. The shell must deliver TOS key words (scan<<8|ascii).
- Other: `Getrez()+2` (`appl_init.c:215,326`), LDG (already off), AV/BubbleGEM messages, `appl_tplay`.
- Compiler: `<osbind.h>/<mintbind.h>` (`globals.h`), `stricmp/strnicmp/strupr/strlwr` (`gemxlib.h`), section 0 items 1-2.

### 1.4 Overlap with the planned VCL widgets

See the matrix in section 4. In short: button (EXIT + callback), check/radio (bound variable, no callback), label,
group box, edit (`XEDIT`), combo (popup string only), tab pages, sliders, popup/window menus, toolbar, info line,
timer (one per app). It lacks TListBox, TTreeView, TListView, TStringGrid, a real combo and any drag and drop.
**What it adds that VCL lacks or we would write:** per-window handler chains with data and safe deletion
(`evnt_list.c`), per-object callbacks (`BIND`), a per-object draw callback (`RsrcUserDraw`), window-owned
toolbars/menus, shortcut scanning (`[`), a window scroll model (`xpos/ypos/w_u/h_u`), mouse sprites.
It has no tooltips (BubbleGEM needs a daemon) and no object drag and drop (AV protocol only).

### 1.5 Verdict: borrow specific code; do not build on it

- **Why not build on it.** It is a second object/window model: global `APPvar`, `WINDOW` wrappers over AES windows,
  forms as `OBJECT` trees with `BIND[ob]` side tables and index-based `ObjcAttach`. VCL's widget tree (proposal,
  Architecture 2) owns state and handlers itself; the two would duplicate each other. The pointer/`long` problems
  touch about 170 sites. It fakes clicks by moving `app->evnt.mx/my` to an object's centre (`frm_keyhd.c`,
  `evnt_windom.c:428-433`), blocks in `graf_mkstate` loops, and saves the screen for `FormBegin`. The component
  library that matches VCL best is marked experimental and unused.
- **Borrow (LGPL section 3 copy, keep notices):** `evnt_list.c` (648 lines: chain per message, `EV_TOP/EV_BOT`,
  enable/disable, in-use/deleted flags) as the model for per-window or per-widget handler lists; `objc_attach.c` `BIND`
  (var, bit, func; about 60 lines of logic) for data binding; `do_update.c` (rectangle-list redraw; trivial on
  Windows); `frm_buttn_ev.c` radio/exit/touchexit semantics as the spec for AES-object widgets; read `xobjc_xedit.c`
  and `ub_multiligne/ub_onglet` for TEdit/TMemo/TTabControl (libaes has `edit.c`, `editdraw.c`, `OT_G_TAB`: compare
  first); read `comp_create.c`, `comp_szd.c` (flex layout, `LGRECT`) for the scrolling `G_USERDEF` container.
  Estimated copy: under 1,000 lines.
- **Skip:** `ax_*`, `bubble_*`, `frame_*`, `conf_*`, `cicon.c` (libaes draws colour icons), `fsel.c/font_sel.c`
  (libaes has `fsel.c`, `fnts.c`), `shel_write.c`, cookies, `galloc.c`, `udlib_*`, `mnscroll.c`.
- **Licence.** LGPL-2.1 "or any later version" in every `src/*.c` (checked: none lacks it). LGPL-2.1 section 3 lets us
  apply GPL v2 or later to a copy, so copied files fit a GPL-2.0-or-later tree (libaes, libvdi, AESXCL); linking is
  also fine. The Windows distribution is GPL through libaes/libvdi anyway; WinDom adds no restriction, but its notices
  and the LGPL text must ship. If a non-GPL AESXCL is ever wanted, WinDom would have to stay a replaceable library, and
  libaes, not WinDom, would be the blocker.
- **A0 spike:** build WinDom's `demo/` (2,300 lines: FormCreate, Evnt*, ObjcAttach*, MenuPopUp, Frame*) on the Windows
  shell. It is also a good conformance test of `aes_win.c` (windows, rectangle lists, `evnt_multi`, menus, `appl_getinfo`).

---

## 2. CF-Lib 0.21 (FreeMiNT's copy, ce57817; Christian Felsch, Frank Naumann; LGPL-2.1-or-later)

### 2.1 What it provides (`cflib.h` 757 lines; sources in `SRCFILES`)

A procedural helper library, not a framework: state in globals (`gl_apid`, `gl_desk`, `gl_phys_handle`, `gl_wchar/
hchar`, `sys_big_id/pts`, `gl_mint/magx/naes/xaaes/nvdi`, `cf_vdi_handle`).

- **Application layer** (`appinit.c`, `app.c`, `appexit*.c`, `apphide*.c`, `globals.c`): `init_app(rsc)` (`appl_init`,
  `graf_handle`, desktop rect, cookie probes, system font via `appl_xgetinfo`, own VDI workstation, `shel_read` for the
  start dir, `init_userdef`, optional `rsrc_load`), `exit_app/exit_gem`, `hide_mouse/show_mouse`, `debug_*`.
- **Window layer** (`wd*.c`, `md*.c`): non-modal window dialogs `create_wdial(tree, icon, edit_obj, open_cb, exit_cb)`,
  `open/close/delete_wdial`, `redraw_wdobj`, `change_wdedit`; the app's loop calls `message_wdial(msg)`,
  `click_wdial(clicks,x,y,kstate,button)`, `key_wdial(key,kstate)`. Callbacks: `WDIAL_OCB(WDIALOG*)` on open and
  `WDIAL_XCB(WDIALOG*, exit_obj)` per exit object. Modal window dialogs `open_mdial/do_mdial/close_mdial/simple_mdial`,
  `set_mdial_wincb`. Title from an UNDERLINE first object; closer = object with `OF_FLAG11`; iconify/shade (`wdmesag.c`).
- **Event dispatch**: none. The app calls `evnt_multi` and passes messages, clicks and keys on; `cf_form_do(tree,&edit)`
  (`cfformdo.c`) is a `form_do` with extras; `set_formdo_keycb(KEY_CB)` is the only hook.
- **Object attach/callback**: none per object; per dialog `open_cb/exit_cb`; per object only flags (`OF_FLAG11` cancel/
  Help, `OF_FLAG12` Undo, `cfformkb.c`).
- **Form/dialog**: `simple_dial`, `cf_form_do`, `do_alert/do_walert` (`alerts.c`), `select_file` (`filesel.c`: `fsel_exinput`
  or MagiC `fslx_*`, optional callback), `do_fontsel` (xFSL cookie, font protocol or MagiC `fnts_*`), `ascii_table`.
- **Extended object types** (`magx.h`, `magxobj.c`, `userdef.c` 716 lines): no new `ob_type` codes; it reads MagiC's
  convention (state `WHITEBAK` + `ob_state` high byte) via `get_magx_obj`: `MX_UNDERLINE 1, MX_RADIO 2, MX_SCRADIO 3,
  MX_CHECK 4, MX_SCCHECK 5, MX_SCEXIT 6, MX_SCSTRING 7, MX_GROUPBOX 8, MX_EDIT3D 9, MX_GROUPBOX2 10`, `get_magx_shortcut`.
  `fix_dial/fix_menu/fix_popup(tree)` rewrite objects to `G_USERDEF` (`ob_type=(old<<8)|G_USERDEF`, `ub_parm`=old obspec,
  `userdef.c:483-488`); `G_SHORTCUT 38` for menu/popup lines.
- **Lists/popups/sliders**: popups only (`pp*.c`): `create_popup/append_popup/do_popup/free_popup`, `handle_popup(dial,obj,
  pop,obj,POP_OPEN|POP_CYCLE)`, `cf_menu_popup(MENU*...)`; colour popup `init_colorpop/fix_colorpopobj/handle_colorpop/
  do_colorpop` (`colorpop.c` 590 lines, up to 10 objects); menu `create_menu/delete_menu/enable_menu/disable_menu/
  is_menu_key` (`menu*.c`). No list box, slider, tree.
- **Resource**: `init_app("x.rsc")`, embedded `inline.rsh` (alert box, ASCII table, radio/check colour icons).
- **Memory/string helpers**: `cf_malloc` (`Mxalloc` when MiNT), `ts2ol/ol2ts`, `grect_to_array`, `save/restore_background`,
  accessors `get/set_obspec, get/set_flag, get/set_state, tree_state, get/set_string/short/long, find_flag, redraw_obj`
  (`obg*.c`, `obs*.c`), `nkc_*` key normalisation (`nkcc*.c` 591 lines), `file_exists, path_exists, get_path, set_path,
  split_filename, make_normalpath, fs_long_name, fs_case_sens`, `getcookie`.
- **Drawing helpers**: `open_vwork, set_clipping, height2pts, vdi_str2array`.
- **Drag and drop**: `dd_create/open/stry/rtry/reply/close` (`dd*.c`): the Atari DD protocol over `u:\pipe\dragdrop.xx`
  (`dragdrop.c:21`). `wdlg*.h`, `xfsl.h` are header-only (no `wdlg_*`, `lbox_*` calls in the `.c` files).

### 2.2 AES/VDI calls underneath (grep of `*.c`)

- **appl_** `init exit find write getinfo`; **evnt_** `multi mesag`; **wind_** `create open close delete get set set_str calc
  find update` + `_grect` forms; modes `WF_WORKXYWH CURRXYWH TOP BOTTOM NAME ICONIFY UNICONIFY UNICONIFYXYWH
  FIRSTXYWH NEXTXYWH TOOLBAR SHADE(0x575D)`; `wind_get(0,0x5841)` to detect XaAES. **objc_** `draw(_grect) find offset
  change(_grect) edit` (26 uses; modes `ED_CRSR 100`, `ED_DRAW 103`), `objc_sysvar`; **form_** `do alert dial(_grect)
  center(_grect) button keybd`; **menu_** `popup bar tnormal ienable`; **rsrc_** `load free obfix`; **graf_** `mouse mkstate
  handle`; **shel_** `read write`; **scrp_** `read`; **fsel_** `input exinput`; MagiC **fslx_** `open evnt do close getnxtfile
  set_flags` and **fnts_** `create open evnt do close delete update add get_*` (code tests for them first).
- **VDI** `v_opnvwk/v_clsvwk vs_clip vsf_* vsl_* vst_*(font point height color alignment load/unload) v_gtext v_bar v_pline
  vro_cpyfm vr_trnfm vswr_mode vq_extnd vq_color vs_color vq_vgdos vqt_real_extent vqf/vql_attributes`.
- **Beyond AES 4**: MagiC `fslx_*/fnts_*`, `menu_popup`, `appl_getinfo` types 0/1, XaAES detect by `wind_get`,
  `WF_SHADE/WM_SHADED`, NVDI `vqt_real_extent`.

### 2.3 Atari dependencies

`cookie.c` (Getcookie, `0x5A0`, `Supexec`); `Keytbl` in `nkccinit.c:99`, `menucre.c:38`, `fdfindsc.c:48`; `Getrez`
(`appinit.c`); `Mxalloc(size,0x23)` (`cfmalloc.c`); file helpers `fexists.c fsexists.c fsgetpth.c fssetpth.c fscase.c
fslong.c fsnorm.c` (`Fsfirst Fgetdta Dgetdrv Dgetpath Dsetpath Dpathconf`); clipboard files `scclear.c scrtxt.c scwtxt.c`
(`Fopen Fread Fcreate Fwrite Fdelete`); drag and drop (`ddcreate.c`: pipe `Fcreate`, `Fselect`); `Bconout(2,7)` beep
(`cfformdo.c`). `gemxlib.h`/`portab.h` supply `ltoa/ultoa/unx2dos/DTA/LONG` (GemX patches). Texts are German/English mixed.

### 2.4 Overlap with the planned VCL widgets

See section 4. Button/check/radio/label/group box exist only as MagiC-look emulation (`userdef.c`), now redundant with the
libaes theme; edit has `cf_objc_edit` (Ctrl-X/C/V via the scrap, Insert opens the ASCII table); combo/popup menu via
`handle_popup`/`cf_menu_popup`; colour box via `colorpop.c`; dialogs via `wdial/mdial`; file/font dialogs.
It lacks list, tree, slider, tab, toolbar. **Adds:** only the dialog-level callback style (`exit_cb`) and small helpers;
no per-object or per-window registration, no toolbars, no tooltips; drag and drop is the Atari pipe protocol.

### 2.5 Verdict: reference only, a few functions to borrow; use its demo as a conformance test

- Smaller and tidier than WinDom, but it mostly duplicates what libaes already has below it (forms, alerts, fsel, fnts,
  popups, theme-drawn MagiC objects) or what VCL widgets replace, in singleton style. Worth reading: `cf_form_keybd`
  (Help/Undo/Return/Esc, Ctrl-X/C/V, ALT shortcuts), the non-modal dialog pattern (`wd*.c`, about 560 lines) as the model
  for a `TForm` without a modal loop, `pphandle.c` (163 lines) for popup/cycle buttons.
- Borrow candidates: `wdmesag.c` (125 lines, message routing), `pphandle.c`, `cfobjced.c` clipboard keys (check
  `gem/lib/aes/edit.c` first). Skip `fs*.c`, `dd*.c`, `cookie.c`, `nkcc*.c`, `userdef.c`, `cfmalloc.c`, MagiC headers.
- **Use `demo/demo.c` + `pdlg.c`** (1,000 lines: menu, window dialog, modal dialog, popups, alerts, font/file selector)
  as the A1 test that `aes_win.c` serves a real GEM program.
- **Licence.** `COPYING.LIB` is LGPL-2.1; headers say "2.1 or any later version" (122 files). Without that header:
  `dd*.c`/`dragdrop.*` (Atari 1992 sample code, licence unverified), `xfsl.h`, `wdlg*.h` (others' MagiC/xFSL headers),
  `symbols.h`, `inline.h`: do not copy those. The rest is copyable into GPL-2.0-or-later files under LGPL section 3.

---

## 3. FlyDials (Julian F. Reschke, 1989-1997, commit f1ab8fa; MIT)

### 3.1 What it provides (`include/flydial/*.h`; `src/*.C`, upper-case Pure C sources)

- **Dialog layer** (`DIAL.C` 699 lines, `FORM.C` 971, `ALRT.C`, `WNDL.C` 314): `DialInit/Exit`, `DialStart(tree,DIALINFO*)/
  DialDo/DialXDo/DialEnd`: a **flying** dialog (saves the background raster with `RastSave` = `vro_cpyfm`, draws on the
  screen, moves by blitting, `DialMove`; mover = ext. type 17); `DialAlert/Alertf/Say/Warn/Fatal/Ask`, `DialAnimAlert`
  (`G_ANIMIMAGE 42`), 12 built-in alert images (`Im*()`). Window dialogs `WndlStart/Open/FeedEvent/Do/End`: the caller feeds
  `MEVENT` records (`evnt_event`, `evntevnt.h`, three mouse rectangles).
- **Form replacements** (`FORM.C`): `FormDo/XDo/Button/WButton/Keybd`, hooks `FormSetFormKeybd`, `FormSetValidator(valchars,
  funs)` (input validators), `FormSetHelpFun(fun, delay)`; keyboard: ALT shortcuts (`[` mark), Help/Undo keys, movement
  between fields, scan-to-char via `Keytbl` (`FORM.C:497`).
- **Event dispatch / per-object callbacks**: none (only the hooks above and list/popup draw callbacks).
- **Extended object types** (`flydial.h`, `OBJC.C` 1,534 lines): `FD_ESELSOHR 17` (mover), `FD_SHORTCUT 18` (button/check/
  radio with shortcut), `FD_UNDERLINE 19`, `FD_TITLELINE 20` (group frame), `FD_HELPKEY 21`, `FD_CYCLEFRAME 22`,
  `FD_VSTRETCH 23`, `FD_3DFRAME 24`, `FD_EDITFRAME 25`, `FD_CUT 26`; `ObjcTreeInit(tree)` makes them `G_USERDEF` blocks
  (`ub_parm = old ob_spec`, `OBJC.C:1020-1153`), `ObjcRemoveTree` undoes it; helpers `ObjcChange/Toggle/Sel/Dsel/GParent/
  VStretch/Xywh`.
- **Lists, popups, sliders** (`LISTMAN.C` 1,301 lines, `SLID.C` 412, `JAZZ.C` 525, `MENU.C` 138, `FONTSEL.C` 678): `LISTINFO` +
  `ListInit/Draw/Click/Scroll2Selection/UpdateEntry/VSlide/HSlide...`: a list in a box of a tree or window, linked `LISTSPEC`
  entries with a `selected` bit, a **draw callback per entry** `drawfunc(l,x,y,offset,cliprect,how)`, selection mode 0/1/2,
  vertical and horizontal sliders; `SLIDERSPEC` (`SlidCreate/Click/Pos`, drawn from an `OBJECT ob[5]`); popups `PoppUp/
  PoppChain/PoppResult` (sub-menus), `JazzUp/JazzSelect/JazzCycle/JazzId` (cycle button + popup + check mark), `MenuTune/
  MenuBar/MenuItemEnable`, `FontLoad/FontGetList/FontSetPoint` and a font selector.
- **Resource**: built-in `UHR.*` and test `FLYTEST.RSC` only. **Helpers**: `DIALMALLOC` hooks, raster manager `Rast*`
  (disk swap DOS-only), `Rect*`, `Hand*` (screen, system font, `DialWk`), `Wk*`, `Clip*` (scrap files), `WindUpdate`,
  `GrafMouse`, `GrafMouseIsOver`. About 1,000 lines are `#if MSDOS` PC-GEM branches.

### 3.2 AES/VDI calls underneath (grep of `src/*.C`)

- **appl_** `getinfo/xgetinfo write search find`; **evnt_** `multi event(own) timer keybd button`; **wind_** `create open close
  delete get set calc update get_color`; **objc_** `change`(15) `draw`(14) `edit`(13) `find offset`; **form_** `dial do center`;
  **menu_** `bar ienable`; **rsrc_** `load gaddr obfix`; **graf_** `mkstate`(13) `mouse handle slidebox`; **shel_** `write`;
  **scrp_** `read write`; no `fsel_`.
- **VDI** `v_opnvwk/v_clsvwk`, `v_opnwk/v_clswk/v_clrwk/v_updwk` (in the `VV*.C` wrappers; GemX patched to "the screen
  only"), `v_enter_cur/v_exit_cur/v_justified`, `vs_clip vsf_* vsl_*`(incl. `vsl_udsty`) `vst_*`(incl. `vst_arbpt`) `v_gtext v_bar
  v_pline v_hide_c v_show_c vr_recfl vro_cpyfm vrt_cpyfm vr_trnfm vswr_mode vq_extnd vq_gdos vqt_attributes extent width
  name fontinfo`, `vqt_devinfo` (shimmed in `gemx.c`).
- **Beyond AES 4**: `objc_sysvar`, `appl_control`, `appl_xgetinfo` (GemX copy dropped its fallbacks), `vst_arbpt` (FSM/NVDI),
  `vqt_devinfo`, `wind_get(0,17)` (PC GEM buffer, DOS only), 3D flags `FL3D*`.

### 3.3 Atari dependencies

- Built for Pure C (16-bit `int`, `cdecl`, `<tos.h>`); GemX compiles it with its Pure C profile (`gen-purec.py` int
  bindings). On Windows `int *` out-arguments are wrong for AES calls unless that profile is reused (unverified).
- `Supexec/Super` for `_hz_200` (`JAZZ.C:463,486`, `LISTMAN.C:772-784`; GemX: `__fd_hz200()` in `gemx.c`), `Supexec(tosversion)`
  (`FORM.C:857`, GemX answers 4.00), cookie jar `0x5A0` (`DIAL.C:35-45`), `Fopen/Fread` (`FORM.C:292`), scrap files
  (`CLIP.C`: `Fsfirst Fopen Fcreate Fwrite Fdelete Dgetdrv`, boot drive via `Supexec` at line 91), `Keytbl`, `Bconout`, `Fgetdta`.
- Design dependency: modal drawing straight on the screen (section 0 item 4).

### 3.4 Overlap with the planned VCL widgets

See section 4. FlyDials has the only real list (`ListMan`), sliders (`SLIDERSPEC`), cycle/popup buttons, dialogs and alerts
with images, and the shortcut/validator keyboard layer; its visible objects are now drawn by libaes. **Adds:** per-entry
draw callback for lists, input validators, cycle buttons, help-key and a help delay hook (`FormSetHelpFun`). It lacks tab,
tree, toolbar, timer, drag and drop and any per-object or per-window registration.

### 3.5 Verdict: skip as a dependency; reference only for ListMan and the keyboard model

- The oldest of the three ("might not even compile", `README.md`), written for direct-to-screen dialogs, Pure C ints and
  low-memory reads; its objects are now libaes' work. Building it on Windows needs the Pure C profile, the pointer pass and
  a screen overlay for flying dialogs. What libaes and the VCL plan lack: `LISTINFO` (read `ListClick`, selection ranges,
  scroll-to-selection, slider coupling when writing TListBox) and `FormKeybd`/`FormSetValidator`. Both are small to rewrite.
- Do not depend on it; do not put FlyDials objects (types 17-26) into AESXCL forms.
- **Licence.** MIT (`LICENSE`, 2025, Julian Reschke): compatible with GPL-2.0-or-later and any Windows distribution; keep the
  notice if code is copied. The easiest licence of the three, and the least useful code.

---

## 4. Overlap matrix (VCL widget -> what each library has)

| VCL | WinDom | CF-Lib | FlyDials |
|-----|--------|--------|----------|
| TButton | EXIT object + `ObjcAttachFormFunc`; `DCRBUTTON` | `MX_SCEXIT` look | `FD_SHORTCUT` |
| TCheckBox, TRadioButton | `ObjcAttachVar/Bit`; RBUTTON sibling scan; no change callback | `MX_CHECK/MX_RADIO` look | `FD_SHORTCUT` |
| TLabel, TGroupBox | G_STRING, `UNDERLINE`; `TITLEBOX` | `MX_UNDERLINE`; `MX_GROUPBOX` | `FD_UNDERLINE`; `FD_TITLELINE` |
| TEdit, TMemo | `XEDIT` (cursor, block, clipboard); no OnChange found (unverified) | `cf_objc_edit` (Ctrl-X/C/V) | validators, `FD_EDITFRAME` |
| TListBox | `MenuPopUp(P_LIST)` only | none | `ListMan` (draw callback, h/v slider, 3 selection modes) |
| TComboBox | `KPOPUPSTRG` + `MenuPopUp` | `handle_popup(POP_OPEN/CYCLE)` | `JazzCycle/JazzSelect` |
| TTrackBar, TScrollBar | `Slid*`, window sliders (callback with value) | none | `SLIDERSPEC` |
| TTabControl | `ONGLET` + `FormThumb` (libaes now has `OT_G_TAB`) | none | none |
| TTreeView, TListView, TStringGrid | none | none | none |
| TPopupMenu, TMainMenu | `MenuPopUp`, window menus, `ObjcAttachMenuFunc` (`MenuAttach`: "don't use") | `create_popup`, `create_menu`, `cf_menu_popup` | `PoppUp/PoppChain`, `MenuBar` |
| TToolBar, TStatusBar | `WF_TOOLBAR`/`OC_TOOLBAR`, `WF_INFO` | none | none |
| TSplitter, TPanel, TScrollBox | `comp_split`, components, frames (experimental/deprecated) | none | none |
| TColorBox | none | `colorpop.c` | none |
| TTimer | `evnt.timer` + `WM_XTIMER` (one per app) | none | none |
| TForm, MessageDlg | `FormCreate`, `FormWind*`, `FormAlert` | `wdial`, `mdial`, `do_alert` | `Dial*`, `Wndl*`, `DialAlert` |
| Open/Font dialogs | `FselInput`, `FontSel` | `select_file`, `do_fontsel` | font selector |
| Drag and drop | AV protocol only | Atari DD pipes | none |
| Shortcuts | `[` + ALT; menu keys | `cf_form_keybd`, `is_menu_key` | `FormKeybd`, `FormSetValidator` |

## 5. What an in-process Windows AES shell must provide (union of the three)

- **appl_** `init exit find write search getinfo` (honest bits; WinDom emulates what is absent; claim `WF_BEVENT`,
  `WF_FIRSTAREAXYWH`, menu/toolbar in window only if real), `control` (optional), `tplay` (skippable).
- **evnt_** `multi` with all `MU_*`, double click, key word = scan<<8|ascii, `mkstate`; `timer mesag keybd button`.
- **wind_** `create open close delete get set set_str calc find update(BEG_MCTRL too) new`; the `WF_*` modes in 1.2/2.2/3.2;
  window 0 = desktop; messages `WM_REDRAW TOPPED CLOSED FULLED ARROWED HSLID VSLID SIZED MOVED NEWTOP ONTOP UNTOPPED
  BOTTOMED`, `AP_TERM`, `MN_SELECTED` with the menu pointer in four words.
- **menu_** `bar tnormal ienable icheck text popup`; **graf_** `handle mouse(M_SAVE/M_RESTORE, user forms) mkstate dragbox
  slidebox rubberbox` (grow/shrink box may be no-ops); **shel_** `envrn read write find`; **scrp_** `read write` (the clipboard
  directory model; a Win32 clipboard behind it is the shell's choice).
- **VDI** (libvdi, unchanged): the families in 1.2/2.2/3.2; the shell adds `v_hide_c/v_show_c`, screen-level `vro_cpyfm` if
  screen-saving dialogs stay, `vq_gdos` ("no GDOS" unless any-size fonts are claimed), `vst_load_fonts/unload_fonts`.
- **`winos` shim** if the libraries are built unchanged: `Fopen Fread Fwrite Fclose Fseek Fcreate Fdelete Fsfirst Fsnext
  Fgetdta Fsetdta Dgetdrv Dsetdrv Dgetpath Dsetpath Dpathconf Malloc Mxalloc Mfree Pexec Supexec(stub) Ssystem/Getcookie
  (stub: none) Keytbl Getrez Bconout Fselect`. Or strip the call sites: WinDom 12 files, CF-Lib 21 files,
  FlyDials 5 files.

## 6. Recommendation for A0

1. **gemlib** (outside this audit): use.
2. **WinDom**: borrow `evnt_list.c`, the `BIND` idea and the rectangle-list redraw; read `comp_*` and `xobjc_xedit.c` while
   designing the G_USERDEF container and TEdit; run its demo as an A1 conformance test. Do not build the widget library on it.
3. **CF-Lib**: reference; run its demo as the second A1 test; possibly copy `pphandle`/`wdmesag` logic. Do not depend on it.
4. **FlyDials**: skip; read `LISTMAN.C` and `FORM.C` (`FormKeybd`) when writing TListBox and form keyboard handling.
5. Before any of them compiles for Windows: widen `ub_parm/pb_parm/ob_spec.index` in the Windows libaes, do the `long` ->
   `intptr_t` pass, and write the `winos` shim or strip the TOS calls (section 0).
6. Licences: WinDom and CF-Lib are LGPL-2.1-or-later, FlyDials is MIT; none constrains a GPL-2.0-or-later AESXCL, and the Windows
   binary is GPL through libaes/libvdi regardless. Exclude CF-Lib's Atari 1992 drag-and-drop sample and the third-party MagiC/
   xFSL headers. Keep the authors' notices (WinDom `AUTHORS`, CF-Lib headers, FlyDials `LICENSE`).
