# gx (A5): gxBasic's and gxPascal's run time on AESXCL -- gx\*.c into out\gx\libgx.a beside AESXCL's SDK (spike\build.ps1
# first), and its tests: NappBuilder's forms made by nformc -ax (NappBuilder's aesxcl branch), compsc on them.
#   .\build.ps1 [-NappBuilder D:\claudelocal\wt\NappBuilder-ax] [-Run]
param(
    [string]$NappBuilder = 'D:\claudelocal\wt\NappBuilder-ax',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [switch]$Run
)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Split-Path -Parent $here
$sdk = Join-Path $repo 'spike\out\sdk'
$out = Join-Path $repo 'spike\out\gx'
$inc = Join-Path $out 'include'
New-Item -ItemType Directory -Force $out, "$inc\ncomp", "$out\obj", "$out\forms" | Out-Null
$clang = Join-Path $Llvm 'bin\clang.exe'
$nformc = Join-Path $NappBuilder 'out\mingw\x64\Release\bin\nformc.exe'
if (-not (Test-Path $nformc)) { throw "no nformc -ax: build NappBuilder's aesxcl branch first ($nformc)" }
# the descriptors' headers beside gx's ncomprt.h: ncomp.h (AESXCL's copy), ncompc.h (NappBuilder's, generated)
Copy-Item "$repo\aesxcl\desc\ncomp.h" "$inc\ncomp" -Force
Copy-Item "$NappBuilder\src\ncomp\ncompc.h" "$inc\ncomp" -Force
Copy-Item "$here\include\ncomp\ncomprt.h", "$here\include\gx" "$inc" -Recurse -Force -ErrorAction SilentlyContinue
Copy-Item "$here\include\ncomp\ncomprt.h" "$inc\ncomp" -Force
New-Item -ItemType Directory -Force "$inc\osapp" | Out-Null      # NAppGUI's osmain() for NappBuilder's generated main
Copy-Item "$here\include\osapp\osmain.h" "$inc\osapp" -Force
$flags = @('--target=x86_64-w64-mingw32', '-O1', '-g', '-std=gnu11', '-Wall', "-I$inc", "-I$sdk\include")
$objs = @()
foreach ($f in Get-ChildItem "$here\*.c") {
    $o = Join-Path "$out\obj" ($f.BaseName + '.o')
    $log = & $clang @flags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($f.Name)" }
    if ($log.Trim()) { Write-Host $log }
    $objs += $o
}
& (Join-Path $Llvm 'bin\llvm-ar.exe') rcs "$out\libgx.a" @objs
if ($LASTEXITCODE) { throw 'llvm-ar failed' }
# gxBasic's GUI run time: gx\nb (NappBuilder's nbgui and nbbind on AESXCL) and NappBuilder's own nbdlg.c and
# ncdialog.c (CommonDialog, the system's dialogs: no NAppGUI in them), into libgxnb.a; with NappBuilder's
# libnbrt.a (NappBasic's run time, no NAppGUI either) a NappBasic program's forms run on AESXCL
New-Item -ItemType Directory -Force "$out\obj\nb" | Out-Null
$nbflags = $flags + @("-I$NappBuilder\src")
$nbobjs = @()
foreach ($f in @(Get-ChildItem "$here\nb\*.c") + @(Get-Item "$NappBuilder\src\nbgui\nbdlg.c", "$NappBuilder\src\ncomp\ncdialog.c")) {
    $o = Join-Path "$out\obj\nb" ($f.BaseName + '.o')
    $log = & $clang @nbflags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($f.Name)" }
    if ($log.Trim()) { Write-Host $log }
    $nbobjs += $o
}
& (Join-Path $Llvm 'bin\llvm-ar.exe') rcs "$out\libgxnb.a" @nbobjs
if ($LASTEXITCODE) { throw 'llvm-ar failed (libgxnb)' }
$libs = @("-L$out", '-lgx', "-L$sdk\lib", '-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static', '-limm32', '-lole32', '-loleaut32',
          '-luuid', '-lmsimg32', '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme', '-ldwmapi', '-lshell32')
# compsc: NappBuilder's comps.nform for AESXCL, NappBuilder's checks
& $nformc -ax -o "$out\forms" "$NappBuilder\tests\basic\gui\comps.nform" | Out-Null
if ($LASTEXITCODE) { throw 'nformc -ax failed: comps.nform' }
$log = & $clang @flags "-I$out\forms" -mconsole "$here\tests\compsc.c" "$out\forms\comps.c" @libs -o "$out\compsc.exe" 2>&1 | Out-String
if ($LASTEXITCODE) { Write-Host $log; throw 'compsc: not built' }
if ($log.Trim()) { Write-Host $log }
Copy-Item "$repo\spike\out\fonts" $out -Recurse -Force
Write-Host "built $out\libgx.a and compsc"
if ($Run) {
    Push-Location "$NappBuilder\tests\basic\gui"            # (its pictures: sun.png, moon.png, star.png)
    try { & "$out\compsc.exe" } finally { Pop-Location }
}