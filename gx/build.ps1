# gx (A5): gxBasic's and gxPascal's GUI run time on AESXCL -- gx\*.c into spike\out\gx\libgx.a beside AESXCL's SDK
# (spike\build.ps1 first), gx\nb into libgxnb.a (gxBasic's forms), and its test compsc.
# The forms are nformc -ax's tables for now (the last of NappBuilder here: its aesxcl branch's nformc, until the
# forms are .xfm).
#   .\build.ps1 [-NappBuilder D:\claudelocal\wt\NappBuilder-ax] [-Run]
param(
    [string]$NappBuilder = 'D:\claudelocal\wt\NappBuilder-ax',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [switch]$Run
)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Split-Path -Parent $here
$lang = Join-Path $repo 'lang'
$sdk = Join-Path $repo 'spike\out\sdk'
$out = Join-Path $repo 'spike\out\gx'
$inc = Join-Path $out 'include'
New-Item -ItemType Directory -Force $out, "$inc\ncomp", "$out\obj", "$out\forms" | Out-Null
$clang = Join-Path $Llvm 'bin\clang.exe'
$nformc = Join-Path $NappBuilder 'out\mingw\x64\Release\bin\nformc.exe'
if (-not (Test-Path $nformc)) { throw "no nformc -ax: build NappBuilder's aesxcl branch first ($nformc)" }
# the components' headers (aesxcl\ncomp: the table's ncomp.h, ncompgen's ncompc.h) beside gx's ncomprt.h
Copy-Item "$repo\aesxcl\ncomp\ncomp.h", "$repo\aesxcl\ncomp\ncompc.h" "$inc\ncomp" -Force
Copy-Item "$here\include\gx" "$inc" -Recurse -Force -ErrorAction SilentlyContinue
Copy-Item "$here\include\ncomp\ncomprt.h" "$inc\ncomp" -Force
New-Item -ItemType Directory -Force "$inc\osapp" | Out-Null      # osmain() for the compilers' generated main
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
# gxBasic's forms: gx\nb (forms, controls, events, VB6's drawing and lists, CommonDialog) and lang's ncdialog.c (the
# system's dialogs), into libgxnb.a; with lang's libnbrt.a (gxBasic's run time) a gxBasic program's forms run on AESXCL
New-Item -ItemType Directory -Force "$out\obj\nb" | Out-Null
$nbflags = $flags + @("-I$lang\src")
$nbobjs = @()
foreach ($f in @(Get-ChildItem "$here\nb\*.c") + @(Get-Item "$lang\src\ncomp\ncdialog.c")) {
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
# compsc: gxBasic's test form comps.nform as a C form, the components' members checked
& $nformc -ax -o "$out\forms" "$lang\tests\basic\gui\comps.nform" | Out-Null
if ($LASTEXITCODE) { throw 'nformc -ax failed: comps.nform' }
$log = & $clang @flags "-I$out\forms" -mconsole "$here\tests\compsc.c" "$out\forms\comps.c" @libs -o "$out\compsc.exe" 2>&1 | Out-String
if ($LASTEXITCODE) { Write-Host $log; throw 'compsc: not built' }
if ($log.Trim()) { Write-Host $log }
Copy-Item "$repo\spike\out\fonts" $out -Recurse -Force
Write-Host "built $out\libgx.a, libgxnb.a and compsc"
if ($Run) {
    Push-Location "$lang\tests\basic\gui"                   # (its pictures)
    try { & "$out\compsc.exe" } finally { Pop-Location }
}
