# AESXCL spike: build libvdi and libaes (the program's half) for Windows with llvm-mingw.
# Sources come from the GemX worktree, copied into out\ and patched there, so GemX's own files stay as they are.
#   -Gfx gdi    (the default, A1b) the VDI draws with GDI (gdi\cairo_gdi.c, gdi\gdi_text.c): no DLLs but Windows's
#   -Gfx cairo  (A0, the reference) the VDI on cairo and FreeType, from $Deps; built into out-cairo\
#   -Arch x86 | arm64  Windows on 32-bit x86 or on ARM64 (llvm-mingw's i686 and aarch64): into out-x86\, out-arm64\
#               (GDI only), Scintilla from scintilla-llvm\ARCH
param(
    [ValidateSet('gdi', 'cairo')][string]$Gfx = 'gdi',
    [ValidateSet('x64', 'x86', 'arm64')][string]$Arch = 'x64',
    [string]$GemX = 'D:\claudelocal\wt\GemX',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [string]$Sci = '',      # Scintilla and Lexilla (B1: TCodeEdit): include\, lib\ (D:\claudelocal\scintilla-llvm\ARCH)
    [string]$Deps = 'D:\claudelocal\aesvcl-deps',      # -Gfx cairo: include\ (cairo, freetype2, fribidi, harfbuzz, pixman-1, fontconfig) and bin\ (the DLLs)
    [string[]]$SkipVdi = @('vdiprint.c', 'meta.c'),
    [string[]]$SkipAes = @('fsel.c', 'xlate.c', 'shel.c', 'pdlg.c')
)
$ErrorActionPreference = 'Continue'      # clang writes its messages to stderr
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if ($Arch -ne 'x64' -and $Gfx -ne 'gdi') { throw '-Arch x86 and arm64 are GDI only' }
if (-not $Sci) { $Sci = "D:\claudelocal\scintilla-llvm\$Arch" }
$triple = @{ x64 = 'x86_64-w64-mingw32'; x86 = 'i686-w64-mingw32'; arm64 = 'aarch64-w64-mingw32' }[$Arch]
$out = Join-Path $here ($(if ($Gfx -ne 'gdi') { 'out-cairo' } elseif ($Arch -ne 'x64') { "out-$Arch" } else { 'out' }))
$vdi = Join-Path $out 'vdi'
$aes = Join-Path $out 'aes'
$theme = Join-Path $out 'theme'
$sys = Join-Path $out 'sys'
$tos = Join-Path $out 'tos'
$obj = Join-Path $out 'obj'
New-Item -ItemType Directory -Force $vdi, $aes, $theme, $sys, $tos, $obj | Out-Null
$clang = Join-Path $Llvm 'bin\clang.exe'

# vendor the sources
Copy-Item "$GemX\gem\lib\vdi\*" $vdi -Force
Copy-Item "$GemX\gem\lib\aes\*" $aes -Force
Copy-Item "$GemX\gem\lib\theme\*" $theme -Force
Copy-Item "$GemX\gem\lib\sys\gemsys.h" $sys -Force
Copy-Item "$GemX\lib\tos\include\basepage.h" $tos -Force
Copy-Item "$GemX\gem\lib\aes\gemshm.h" $vdi -Force
# AESXCL's additions to GemX's AES (A2: the editor object's single line, selection and frame), whole files over
# GemX's; they go back into GemX at A7
if (Test-Path "$here\aesx") { Copy-Item "$here\aesx\*" $aes -Force }
# patches, as string replacements; GemX's own files stay as they are.  Each must find its text.
function Patch($file, $old, $new)
{
    $t = Get-Content $file -Raw
    if ($t.Contains("`r`n")) { $old = $old.Replace("`r`n", "`n").Replace("`n", "`r`n"); $new = $new.Replace("`r`n", "`n").Replace("`n", "`r`n") }
    if (-not $t.Contains($old)) { throw "patch: '$old' not found in $file" }
    Set-Content $file $t.Replace($old, $new) -NoNewline
}
#  - A2: the look is Windows's (look_win.c): the theme from Windows's colours and fonts, the standard objects
#    drawn by the visual styles, the system font the theme's UI font (not Noto Sans 10pt by name)
if ($Gfx -eq 'gdi') {
    $p = Join-Path $aes 'objc.c'
    Patch $p "static short vh;" ("static short vh;`nint aes_native_draw(void *tree, short obj, unsigned type, unsigned flags, unsigned state, " +
        "const char *text, short x, short y, short w, short h);")
    Patch $p "    if (magic_style(type, flags, state, sp, x, y, w, h))" ("    if (aes_native_draw(t, i, type, flags, state, type == G_BUTTON ? sp.free_string : NULL, x, y, w, h))`n" +
        "        return;`n    if (magic_style(type, flags, state, sp, x, y, w, h))")
    Patch $p 'if (!strcmp(name, "Noto Sans")) {' 'if (!strcmp(name, look()->font[TF_UI].family)) {'
    Patch $p "        vst_point(vh, 10, &cw, &ch, &bw, &bh);" "        vst_point(vh, (short)(look()->font[TF_UI].points > 0 ? look()->font[TF_UI].points : 10), &cw, &ch, &bw, &bh);"
    #    menus are the system's: menu_popup the shell's pop-up menu (aesx\menu_native.inc)
    $p = Join-Path $aes 'menu.c'
    $mninc = Get-Content "$here\aesx\menu_native.inc" -Raw
    Patch $p "short aes_menu_popup(MENU *in, short x, short y, MENU *out)`n{`n    if (!in || !in->mn_tree || !out)`n        return 0;" ($mninc +
        "short aes_menu_popup(MENU *in, short x, short y, MENU *out)`n{`n    if (!in || !in->mn_tree || !out)`n        return 0;`n" +
        "    {`n        int nr = native_popup(in, x, y, out);`n        if (nr >= 0) {`n            if (!nr)`n                memset(out, 0, sizeof(*out));`n            return (short)nr;`n        }`n    }")
    #    form_alert is the system's message box, its buttons the alert's texts (dialogs_win.c's aesw_alert)
    $p = Join-Path $aes 'form.c'
    Patch $p "short aes_form_alert(short defbut, const char *text)`n{" ("int aesw_alert(int def, int icon, const char *lines, int nl, int line_room, const char *buttons, int nb, int button_room);`n" +
        "short aes_form_alert(short defbut, const char *text)`n{")
    Patch $p "    if (!parse_alert(text, &icon, lines, &nl, buttons, &nb))`n        return 0;`n    make_icons();" ("    if (!parse_alert(text, &icon, lines, &nl, buttons, &nb))`n        return 0;`n" +
        "    {`n        int nr = aesw_alert(defbut, icon, &lines[0][0], nl, ALERT_LINE_B, &buttons[0][0], nb, ALERT_BUTTON_B);`n        if (nr > 0)`n            return (short)nr;`n    }`n    make_icons();")
    $p = Join-Path $aes 'look.c'
    Patch $p "static struct theme the;" "void aes_native_theme(struct theme *t);`nstatic struct theme the;"
    Patch $p "    loaded = 1;" "    aes_native_theme(&the);`n    loaded = 1;"
}
$p = Join-Path $aes 'objc.c'
# (A7a: GemX's own objc.c has the next two once its branch aesxcl is merged: then they are not patched in again)
if (-not (Get-Content $p -Raw).Contains('aes_obfont_hook')) {
#  - A6b: an object's own font and colours (aesx\aes_obfont.h: AESXCL's controls' Font and Color), asked for as
#    each object is drawn: its text in that font and ink, its ground (a label's, a panel's) in that colour
Patch $p "static short vh;`n" ("static short vh;`n#include `"aes_obfont.h`"`nint (*aes_obfont_hook)(void *tree, short obj, struct aes_obfont *f);`n" +
    "static struct aes_obfont own = AES_OBFONT_NONE;   /* the object being drawn's (A6b) */`n")
Patch $p "static void text_font(int kind)`n{`n" ("static void text_font(int kind)`n{`n" +
    "    if (own.font > 0 && kind != TEXT_GLYPH) {        /* the object's own font (A6b) */`n" +
    "        short cw_, ch_, bw_, bh_, ha_, va_;`n        vst_font(vh, own.font);`n" +
    "        vst_point(vh, own.points > 0 ? own.points : 10, &cw_, &ch_, &bw_, &bh_);`n" +
    "        vst_effects(vh, own.effects);`n        vst_alignment(vh, 0, 5, &ha_, &va_);`n        return;`n    }`n")
Patch $p "static void text_at(short x, short y, const char *s, short pen, int replace)`n{`n    vst_color(vh, pen);" ("static void text_at(short x, short y, const char *s, short pen, int replace)`n{`n" +
    "    vst_color(vh, own.ink >= 0 ? own.ink : pen);")
Patch $p "static void draw_one(OBJECT *t, short i, short x, short y)`n{`n" ("static void draw_one_(OBJECT *t, short i, short x, short y);`n" +
    "static void draw_one(OBJECT *t, short i, short x, short y)`n{`n" +
    "    static const struct aes_obfont none = AES_OBFONT_NONE;`n    own = none;`n" +
    "    if (aes_obfont_hook && !aes_obfont_hook(t, i, &own))`n        own = none;`n    draw_one_(t, i, x, y);`n    own = none;`n}`n`n" +
    "static void draw_one_(OBJECT *t, short i, short x, short y)`n{`n")
Patch $p "    int sel_done = sbg >= 0;" ("    if (own.back >= 0 && sbg < 0 && !sel)        /* the object's own ground (A6b) */`n        sbg = own.back;`n" +
    "    int sel_done = sbg >= 0;")
#  - A3 (AESBuilder's designer, the descriptors' runner): an object's children are drawn within its box, as
#    objc_find finds them only there; a panel's or a page's controls never paint past it (back into GemX at A7)
$p = Join-Path $aes 'objc.c'
$old = @'
    draw_one(t, i, x, y);
    if (depth <= 0)
        return;
    for (short c = ob_head(t, i); c != NIL && c != i; c = ob_next(t, c))
        draw_tree(t, c, depth - 1, x, y);
}
'@
$new = @'
    draw_one(t, i, x, y);
    if (depth <= 0 || ob_head(t, i) == NIL)
        return;
    /* its children: within its box (objc_find finds them only there) and the caller's clip */
    short ox = clip_x, oy = clip_y, ow = clip_w, oh = clip_h;
    short x1 = x > ox ? x : ox, y1 = y > oy ? y : oy;
    short x2 = (short)(x + t[i].ob_width < ox + ow ? x + t[i].ob_width : ox + ow);
    short y2 = (short)(y + t[i].ob_height < oy + oh ? y + t[i].ob_height : oy + oh);
    if (x2 <= x1 || y2 <= y1)
        return;
    short in[4] = { x1, y1, (short)(x2 - 1), (short)(y2 - 1) };
    clip_x = x1, clip_y = y1, clip_w = (short)(x2 - x1), clip_h = (short)(y2 - y1);
    vs_clip(vh, 1, in);
    for (short c = ob_head(t, i); c != NIL && c != i; c = ob_next(t, c))
        draw_tree(t, c, depth - 1, x, y);
    short back[4] = { ox, oy, (short)(ox + ow - 1), (short)(oy + oh - 1) };
    clip_x = ox, clip_y = oy, clip_w = ow, clip_h = oh;
    vs_clip(vh, 1, back);
}
'@
Patch $p $old.Replace("`r`n", "`n") $new.Replace("`r`n", "`n")
}
#  - pointer-sized fields are `long` in libaes (64 bit on GemX, 32 bit on Windows): intptr_t -- ob_spec's index too,
#    the union's first member, which a resource's C source (an .RSH) initialises with its pointers
$p = Join-Path $aes 'aes.h'
(Get-Content $p -Raw).Replace('long ub_parm;', 'intptr_t ub_parm;').Replace('long pb_parm;', 'intptr_t pb_parm;').Replace(
    '    long index;                     /* a G_BOX', '    intptr_t index;                 /* a G_BOX').Replace(
    'unsigned state, long spec,', 'unsigned state, intptr_t spec,') | Set-Content $p -NoNewline
$p = Join-Path $aes 'objc.c'       # (ot_objc_styled's spec: a G_STRING's is its text's address)
(Get-Content $p -Raw).Replace('unsigned state, long spec,', 'unsigned state, intptr_t spec,') | Set-Content $p -NoNewline
#  - wind_calc's sums are the native frame's (aes_win.c), not GEM's drawn frame
$p = Join-Path $aes 'wframe.h'
$t = Get-Content $p -Raw
$t = $t.Replace('static inline struct wrect wf_calc(int type, int kind, struct wrect r)',
                "struct wrect aesw_calc(int type, int kind, struct wrect r);`nstatic inline struct wrect wf_calc_gem(int type, int kind, struct wrect r)")
$t = $t.Replace('/* The parts, as a click finds them */',
                "static inline struct wrect wf_calc(int type, int kind, struct wrect r) { return aesw_calc(type, kind, r); }`n/* The parts, as a click finds them */")
Set-Content $p $t -NoNewline
#  - what is drawn on the screen in no window (a form_dial dialog, an alert: kind 0; a pop-up menu: kind 1) is
#    told to the server (ops 150 and 151), which shows it in an overlay window
$p = Join-Path $aes 'aes_int.h'
(Get-Content $p -Raw).Replace('void aes_screen_keep(short x, short y, short w, short h);',
                              'void aes_screen_keep(short x, short y, short w, short h, short kind);') | Set-Content $p -NoNewline
$p = Join-Path $aes 'form.c'
$t = Get-Content $p -Raw
$t = $t.Replace('void aes_screen_keep(short x, short y, short w, short h)', 'void aes_screen_keep(short x, short y, short w, short h, short kind)')
$t = $t.Replace("    nkept++;", "    nkept++;`n    { short in5[5] = { kind, x, y, w, h }; aes_server(150, in5, 5, NULL, 0); }")
$t = $t.Replace("    free(kept[nkept].pixels);", "    free(kept[nkept].pixels);`n    { short in1[1] = { 0 }; aes_server(151, in1, 1, NULL, 0); }")
$t = $t.Replace('aes_screen_keep((short)(x - 3), (short)(y - 3), (short)(w + 6), (short)(h + 6));',
                'aes_screen_keep((short)(x - 3), (short)(y - 3), (short)(w + 6), (short)(h + 6), 0);')
Set-Content $p $t -NoNewline
#  - form_center centres on the desktop's work area (aes_win.c's aesw_desk_work: the main monitor's, as wind_get(0,
#    WF_WORKXYWH) answers it), not on the AES's whole screen, which on two monitors is both
$p = Join-Path $aes 'form.c'
$t = Get-Content $p -Raw
$old = "    int sw = aes_screen_width(), sh = aes_screen_height();`n    GRECT r;`n    ob_rect(t, ROOT, &r);`n    r.g_x = (short)((sw - r.g_w) / 2);`n    r.g_y = (short)((sh - r.g_h) / 2);"
$new = "    short dx, dy, sw, sh;`n    aesw_desk_work(&dx, &dy, &sw, &sh);`n    GRECT r;`n    ob_rect(t, ROOT, &r);`n    r.g_x = (short)(dx + (sw - r.g_w) / 2);`n    r.g_y = (short)(dy + (sh - r.g_h) / 2);"
if ($t.Contains("`r`n")) { $old = $old.Replace("`n", "`r`n"); $new = $new.Replace("`n", "`r`n") }
if (-not $t.Contains($old)) { throw 'form.c: form_center has changed' }
$t = $t.Replace($old, $new).Replace('short aes_form_center(OBJECT *t,', "void aesw_desk_work(short *x, short *y, short *w, short *h);`nshort aes_form_center(OBJECT *t,")
Set-Content $p $t -NoNewline
$p = Join-Path $aes 'menu.c'
(Get-Content $p -Raw).Replace('aes_screen_keep((short)(nx - 3), (short)(ny - 3), (short)(br.g_w + 6), (short)(br.g_h + 6));',
                              'aes_screen_keep((short)(nx - 3), (short)(ny - 3), (short)(br.g_w + 6), (short)(br.g_h + 6), 1);') | Set-Content $p -NoNewline
# the text: cairo's build keeps GemX's vditext.c, its font folder ours (fonts\ beside the program); GDI's has
# gdi\vditext_head.c, the GDI font engine, with the rest of GemX's vditext.c (from its bindings on) after it
$t = Join-Path $vdi 'vditext.c'
if ($Gfx -eq 'cairo') {
    (Get-Content $t -Raw).Replace('"/System/Fonts/"', '"fonts/"') | Set-Content $t -NoNewline
} else {
    $src = Get-Content $t -Raw
    $at = $src.IndexOf('/* ---- the bindings')
    if ($at -lt 0) { throw "vditext.c: no '/* ---- the bindings' to append from" }
    $head = Get-Content "$here\gdi\vditext_head.c" -Raw
    Set-Content (Join-Path $vdi 'vditext_gdi.c') ($head + "`n" + $src.Substring($at)) -NoNewline
    Remove-Item $t
}

$inc = @("-I$here\compat", "-I$vdi", "-I$aes", "-I$theme", "-I$sys", "-I$tos")     # (stb_image.h: aesxcl's own)
if ($Gfx -eq 'gdi') {
    $inc = @("-I$here\gdi") + $inc + @('-DAESXCL_GDI')
} else {
    $inc += @("-I$Deps\include", "-I$Deps\include\cairo", "-I$Deps\include\freetype2", "-I$Deps\include\pixman-1",
              "-I$Deps\include\fribidi", "-I$Deps\include\harfbuzz")
}
$flags = @("--target=$triple", '-O1', '-g', '-std=gnu11', '-w', '-include', "$here\compat\posix.h") + $inc
$objs = @()
$failed = @()
function Compile($file, $name, $extra)
{
    $o = Join-Path $obj ($name + '.o')
    $more = @(); if ($extra) { $more = @($extra) }
    $log = & $clang @flags @more -c $file -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { $script:failed += $name; Write-Host "FAILED $name"; ($log -split "`n" | Select-String 'error' | Select-Object -First 3) | ForEach-Object { Write-Host "   $_" }; return }
    $script:objs += $o
}
foreach ($f in Get-ChildItem "$vdi\*.c") { if ($SkipVdi -notcontains $f.Name) { Compile $f.FullName ("vdi_" + $f.BaseName) } }
foreach ($f in Get-ChildItem "$aes\*.c") { if ($SkipAes -notcontains $f.Name) { Compile $f.FullName ("aes_" + $f.BaseName) } }
foreach ($f in Get-ChildItem "$theme\*.c") { Compile $f.FullName ("theme_" + $f.BaseName) }
foreach ($n in 'gemsys_win', 'prn_stub', 'aes_stub', 'aes_win', 'shot') {
    if (Test-Path "$here\$n.c") { Compile "$here\$n.c" $n }
}
if ($Gfx -eq 'gdi') {
    foreach ($n in 'cairo_gdi', 'gdi_text') { Compile "$here\gdi\$n.c" $n }
    Compile "$here\look_win.c" "look_win" "-I$(Join-Path (Split-Path -Parent $here) 'aesxcl')"
    Compile "$here\dialogs_win.c" "dialogs_win"
    Compile "$here\tip_win.c" "tip_win"            # (A6b: a Hint's tool tip)
    Compile "$here\tray_win.c" "tray_win"          # (A13: a notification area icon)
}
# AESXCL (A2): the components, in the same library
$repo = Split-Path -Parent $here
$avc = Join-Path $repo 'aesxcl'
$flags += @("-I$avc", "-I$Sci\include")
foreach ($f in Get-ChildItem "$avc\*.c") {          # (GemX's own: *_gemx.c and TCodeEdit's ax_code_ot.c, GemX's tools/aesxcl.py builds them)
    if ($f.Name -notlike '*_gemx.c' -and $f.Name -ne 'ax_code_ot.c') { Compile $f.FullName ("ax_" + $f.BaseName) }
}
foreach ($f in Get-ChildItem "$avc\ncomp\*.c") { Compile $f.FullName ("axd_" + $f.BaseName) }   # NappBuilder's descriptors
foreach ($f in Get-ChildItem "$avc\form\*.c") { Compile $f.FullName ("axf_" + $f.BaseName) }   # AESBuilder's form files
# A4: the C++ layer -- the components' classes written from the descriptors (tools\axgen.c: aesxcl_comp.hpp), its run
# time (cpp\*.cpp) in the same library; C++17 and __declspec(property) (-fdeclspec)
$clangxx = Join-Path $Llvm 'bin\clang++.exe'
$axgen = Join-Path $obj 'axgen.exe'
& $clang --target=x86_64-w64-mingw32 -std=gnu11 "$avc\tools\axgen.c" "$avc\ncomp\ncdesc.c" -o $axgen
if ($LASTEXITCODE) { throw 'axgen: not built' }
& $axgen "$avc\aesxcl_comp.hpp"
if ($LASTEXITCODE) { throw 'axgen failed' }
$cxxflags = @("--target=$triple", '-O1', '-g', '-std=c++17', '-fdeclspec', '-Wall', '-Wno-unknown-pragmas', "-I$avc")
foreach ($f in Get-ChildItem "$avc\cpp\*.cpp") {
    $o = Join-Path $obj ("axc_" + $f.BaseName + '.o')
    $log = & $clangxx @cxxflags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { $failed += "axc_$($f.BaseName)"; Write-Host $log } else { $objs += $o; if ($log.Trim()) { Write-Host $log } }
}
if ($failed.Count) { throw "compile failed: $($failed -join ', ')" }
# the library: libaesxcl.a (the VDI, the AES, the shell, AESXCL), and its header beside it
$ar = Join-Path $Llvm 'bin\llvm-ar.exe'
$lib = Join-Path $out 'libaesxcl.a'
Remove-Item $lib -ErrorAction SilentlyContinue
& $ar rcs $lib @objs
if ($LASTEXITCODE) { throw 'llvm-ar failed' }
# the programs: hello (a plain AES program) and the AESXCL demos
# (Scintilla and Lexilla: only a program with a TCodeEdit takes them)
$libs = @("-L$Sci\lib", '-llexilla', '-lscintilla', '-lc++', '-static', '-limm32', '-lole32', '-loleaut32', '-luuid', '-lmsimg32',
          '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme', '-ldwmapi', '-lshell32')
if ($Gfx -eq 'cairo') { $libs = @("$Deps\bin\libcairo-2.dll", "$Deps\bin\libfreetype-6.dll", "$Deps\bin\libfribidi-0.dll") + $libs }
$progs = @(@{ name = 'hello'; src = "$here\hello.c" })
foreach ($f in Get-ChildItem "$avc\demo\*.c") { $progs += @{ name = $f.BaseName; src = $f.FullName } }
foreach ($p in $progs) {
    $o = Join-Path $obj ($p.name + '.o')
    $log = & $clang @flags -c $p.src -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($p.name)" }
    $exe = Join-Path $out ($p.name + '.exe')
    # a Windows program, not a console one: no console window opens with it (its output still goes where it is sent)
    $ld = & $clang --target=$triple -mwindows $o $lib @libs -o $exe 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $ld; throw "link failed: $($p.name)" }
}
# the C++Builder-style demo (demo\cpp: Project1.cpp, Unit1.cpp, Unit1.h, Unit1.dfm): cppdemo.exe, its form beside it
$cppobjs = @()
foreach ($f in Get-ChildItem "$avc\demo\cpp\*.cpp") {
    $o = Join-Path $obj ("cpp_" + $f.BaseName + '.o')
    $log = & $clangxx @cxxflags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($f.Name)" }
    if ($log.Trim()) { Write-Host $log }
    $cppobjs += $o
}
$ld = & $clangxx --target=$triple -mwindows @cppobjs $lib @libs -o (Join-Path $out 'cppdemo.exe') 2>&1 | Out-String
if ($LASTEXITCODE) { Write-Host $ld; throw 'link failed: cppdemo' }
Copy-Item "$avc\demo\cpp\*.dfm" $out -Force
Copy-Item "$avc\demo\lang" $out -Recurse -Force             # (A6d: lang.exe's pack and form)
$progs += @{ name = 'cppdemo' }
# the runtime DLLs beside the program: llvm-mingw's thread library; cairo's whole stack for -Gfx cairo
Copy-Item "$Llvm\$triple\bin\libwinpthread-1.dll" $out -Force
if ($Gfx -eq 'cairo') {
    foreach ($d in 'libc++.dll', 'libunwind.dll') { Copy-Item "$Llvm\x86_64-w64-mingw32\bin\$d" $out -Force }
    Copy-Item "$Deps\bin\*.dll" $out -Force
}
New-Item -ItemType Directory -Force "$out\fonts" | Out-Null
Copy-Item "$GemX\fonts\unifont\unifont-18.0.01.otf" "$out\fonts\UNIFONT.OTF" -Force
# the SDK (A2): out\sdk\ -- include\ (aesxcl.h; aes.h, vdi.h, aesx_edit.h for plain AES programs), lib\libaesxcl.a,
# bin\aesxcl-cc.cmd (clang with them), fonts\UNIFONT.OTF, share\colors\*.colors; for the command line and any editor (doc\sdk.md)
if ($Gfx -eq 'gdi') {
    $sdk = Join-Path $out 'sdk'
    New-Item -ItemType Directory -Force "$sdk\include", "$sdk\lib", "$sdk\bin", "$sdk\fonts" | Out-Null
    Copy-Item "$avc\aesxcl.h", "$avc\aesxcl.hpp", "$avc\aesxcl_comp.hpp", "$avc\vcl.h", "$avc\form\xfm.h", "$avc\axcode.h", "$aes\aes.h", "$vdi\vdi.h", "$aes\aesx_edit.h", "$Sci\include\Scintilla.h", "$Sci\include\Sci_Position.h", "$Sci\include\SciLexer.h" "$sdk\include" -Force
    Copy-Item $lib, "$Sci\lib\libscintilla.a", "$Sci\lib\liblexilla.a" "$sdk\lib" -Force
    Copy-Item "$out\fonts\UNIFONT.OTF" "$sdk\fonts" -Force
    New-Item -ItemType Directory -Force "$sdk\share\colors" | Out-Null      # (B14a) the colour schemes, also built in
    Copy-Item "$repo\sdk\share\colors\*.colors" "$sdk\share\colors" -Force
    $cmd = (Get-Content "$repo\sdk\aesxcl-cc.cmd" -Raw).Replace('@LLVM@', $Llvm).Replace('x86_64-w64-mingw32', $triple).Replace("`r`n", "`n").Replace("`n", "`r`n")   # cmd.exe's labels want CRLF
    Set-Content "$sdk\bin\aesxcl-cc.cmd" $cmd -NoNewline -Encoding ascii
    $cmd = (Get-Content "$repo\sdk\aesxcl-c++.cmd" -Raw).Replace('@LLVM@', $Llvm).Replace('x86_64-w64-mingw32', $triple).Replace("`r`n", "`n").Replace("`n", "`r`n")
    Set-Content "$sdk\bin\aesxcl-c++.cmd" $cmd -NoNewline -Encoding ascii
}
Write-Host "built $lib and $($progs.name -join ', ')"
