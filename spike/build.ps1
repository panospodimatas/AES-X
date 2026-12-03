# AESVCL spike: build libvdi and libaes (the program's half) for Windows with llvm-mingw.
# Sources come from the GemX worktree, copied into out\ and patched there, so GemX's own files stay as they are.
#   -Gfx gdi    (the default, A1b) the VDI draws with GDI (gdi\cairo_gdi.c, gdi\gdi_text.c): no DLLs but Windows's
#   -Gfx cairo  (A0, the reference) the VDI on cairo and FreeType, from $Deps; built into out-cairo\
param(
    [ValidateSet('gdi', 'cairo')][string]$Gfx = 'gdi',
    [string]$GemX = 'D:\claudelocal\wt\GemX',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [string]$Deps = 'D:\claudelocal\aesvcl-deps',      # -Gfx cairo: include\ (cairo, freetype2, fribidi, harfbuzz, pixman-1, fontconfig) and bin\ (the DLLs)
    [string[]]$SkipVdi = @('vdiprint.c', 'meta.c'),
    [string[]]$SkipAes = @('fsel.c', 'xlate.c', 'shel.c', 'pdlg.c')
)
$ErrorActionPreference = 'Continue'      # clang writes its messages to stderr
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path $here ($(if ($Gfx -eq 'gdi') { 'out' } else { 'out-cairo' }))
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
# patches, as string replacements; GemX's own files stay as they are
#  - pointer-sized fields are `long` in libaes (64 bit on GemX, 32 bit on Windows): intptr_t
$p = Join-Path $aes 'aes.h'
(Get-Content $p -Raw).Replace('long ub_parm;', 'intptr_t ub_parm;').Replace('long pb_parm;', 'intptr_t pb_parm;') | Set-Content $p -NoNewline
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

$inc = @("-I$here\compat", "-I$vdi", "-I$aes", "-I$theme", "-I$sys", "-I$tos", "-I$GemX\gem\nappgui\draw2d")
if ($Gfx -eq 'gdi') {
    $inc = @("-I$here\gdi") + $inc + @('-DAESVCL_GDI')
} else {
    $inc += @("-I$Deps\include", "-I$Deps\include\cairo", "-I$Deps\include\freetype2", "-I$Deps\include\pixman-1",
              "-I$Deps\include\fribidi", "-I$Deps\include\harfbuzz")
}
$flags = @('--target=x86_64-w64-mingw32', '-O1', '-g', '-std=gnu11', '-w', '-include', "$here\compat\posix.h") + $inc
$objs = @()
$failed = @()
function Compile($file, $name)
{
    $o = Join-Path $obj ($name + '.o')
    $log = & $clang @flags -c $file -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { $script:failed += $name; Write-Host "FAILED $name"; ($log -split "`n" | Select-String 'error' | Select-Object -First 3) | ForEach-Object { Write-Host "   $_" }; return }
    $script:objs += $o
}
foreach ($f in Get-ChildItem "$vdi\*.c") { if ($SkipVdi -notcontains $f.Name) { Compile $f.FullName ("vdi_" + $f.BaseName) } }
foreach ($f in Get-ChildItem "$aes\*.c") { if ($SkipAes -notcontains $f.Name) { Compile $f.FullName ("aes_" + $f.BaseName) } }
foreach ($f in Get-ChildItem "$theme\*.c") { Compile $f.FullName ("theme_" + $f.BaseName) }
foreach ($n in 'gemsys_win', 'prn_stub', 'aes_stub', 'aes_win', 'shot', 'hello') {
    if (Test-Path "$here\$n.c") { Compile "$here\$n.c" $n }
}
if ($Gfx -eq 'gdi') {
    foreach ($n in 'cairo_gdi', 'gdi_text') { Compile "$here\gdi\$n.c" $n }
}
if ($failed.Count) { throw "compile failed: $($failed -join ', ')" }
$exe = Join-Path $out 'hello.exe'
$libs = @('-lpthread', '-lgdi32', '-luser32', '-lcomdlg32')
if ($Gfx -eq 'cairo') { $libs = @("$Deps\bin\libcairo-2.dll", "$Deps\bin\libfreetype-6.dll", "$Deps\bin\libfribidi-0.dll") + $libs }
$ld = & $clang --target=x86_64-w64-mingw32 @objs @libs -o $exe 2>&1 | Out-String
if ($LASTEXITCODE) { Write-Host $ld; throw 'link failed' }
# the runtime DLLs beside the program: llvm-mingw's thread library; cairo's whole stack for -Gfx cairo
Copy-Item "$Llvm\x86_64-w64-mingw32\bin\libwinpthread-1.dll" $out -Force
if ($Gfx -eq 'cairo') {
    foreach ($d in 'libc++.dll', 'libunwind.dll') { Copy-Item "$Llvm\x86_64-w64-mingw32\bin\$d" $out -Force }
    Copy-Item "$Deps\bin\*.dll" $out -Force
}
New-Item -ItemType Directory -Force "$out\fonts" | Out-Null
Copy-Item "$GemX\fonts\unifont\unifont-18.0.01.otf" "$out\fonts\UNIFONT.OTF" -Force
Write-Host "built $exe"
