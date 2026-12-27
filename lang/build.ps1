# gxBasic and gxPascal: the compilers (BASIC and Object Pascal to C), their importers and their run-time libraries,
# plain C, built with llvm-mingw for Windows x64 into spike\out\lang (bin, lib).  Their GUI run time is gx's, on
# AESXCL (gx\build.ps1); the components' table is AESXCL's (aesxcl\ncomp).
#   .\build.ps1 [-Config Release|Debug]
param(
    [ValidateSet('Release', 'Debug')] [string]$Config = 'Release',
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64'
)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Split-Path -Parent $here
$out = Join-Path $repo 'spike\out\lang'
$src = "$here\src"
New-Item -ItemType Directory -Force "$out\obj", "$out\lib", "$out\bin" | Out-Null
$cc = "$Llvm\bin\x86_64-w64-mingw32-clang.exe"
$ar = "$Llvm\bin\llvm-ar.exe"
$cflags = @('-std=gnu11', '-Wall', '-Wno-unknown-pragmas', '-DUNICODE', '-D_UNICODE', "-I$src", "-I$repo\aesxcl")
if ($Config -eq 'Debug') { $cflags += @('-g', '-O0') } else { $cflags += @('-O2', '-DNDEBUG') }
$script:errors = 0

function Invoke-Tool([string] $exe, [string[]] $toolArgs) {
    $lines = & $exe @toolArgs 2>&1 | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    foreach ($s in $lines) {
        if ($s -match 'error') { Write-Host $s -ForegroundColor Red }
        elseif ($s -match 'warning') { Write-Host $s -ForegroundColor Yellow }
    }
    if ($code -ne 0) { $script:errors++; return $false }
    return $true
}

function Build-Objects([string] $name, [object[]] $sources, [string[]] $extra = @()) {
    $dir = "$out\obj\$name"
    New-Item -ItemType Directory -Force $dir | Out-Null
    $objs = @()
    foreach ($f in $sources) {
        $o = "$dir\$([System.IO.Path]::GetFileNameWithoutExtension($f)).o"
        if (Invoke-Tool $cc ($cflags + $extra + @('-c', $f, '-o', $o))) { $objs += $o }
    }
    return $objs
}

# (gxPascal group 4) lang\src\third's C with its own flags, as third.py lists it for the other targets: into libnprt.a
function Build-Third {
    $z = "$src\third\zlib-ng"
    $zsrc = @(Get-ChildItem "$z\*.c", "$z\arch\generic\*.c" | Where-Object Name -ne 'cpu_features.c' | ForEach-Object FullName) + "$src\third\zoffcheck.c"
    $objs = @(Build-Objects 'zlib' $zsrc @("-I$z", '-DZLIB_COMPAT', '-DDISABLE_RUNTIME_CPU_DETECTION', '-DWITH_ALL_FALLBACKS', '-w'))
    $objs += @(Build-Objects 'sqlite' @("$src\third\sqlite\sqlite3.c") @('-DSQLITE_THREADSAFE=1', '-DSQLITE_OMIT_LOAD_EXTENSION', '-w'))
    if ($objs.Count -ne $zsrc.Count + 1) { $script:errors++ }
    return $objs
}

function Build-Library([string] $name, [object[]] $sources, [object[]] $more = @()) {
    $objs = @(Build-Objects $name $sources)
    if ($objs.Count -ne $sources.Count) { return }
    $objs += $more
    Remove-Item -ErrorAction SilentlyContinue "$out\lib\lib$name.a"
    if (Invoke-Tool $ar (@('rcs', "$out\lib\lib$name.a") + $objs)) { Write-Host "built: lib$name.a" -ForegroundColor Cyan }
}

function Build-Program([string] $name, [object[]] $sources, [string[]] $libs) {
    $objs = @(Build-Objects $name $sources)
    if ($objs.Count -ne $sources.Count) { return }
    if (Invoke-Tool $cc (@('-o', "$out\bin\$name.exe") + $objs + @('-static', "-L$out\lib") + $libs + @('-lshell32', '-lole32'))) {
        Write-Host "built: $name.exe" -ForegroundColor Cyan
    }
}

function Sources([string] $dir) { return @(Get-ChildItem "$dir\*.c" | ForEach-Object FullName) }

$ncdesc = @("$repo\aesxcl\ncomp\ncdesc.c")
# the run times: gxBasic's (gxrt: gxPascal's programs link it too), gxPascal's (nprt), the BGI (C and Pascal)
Build-Library 'gxrt' (Sources "$src\gxrt")
Build-Library 'nprt' (Sources "$src\nprt") (Build-Third)    # (zlib-ng and SQLite in it: linked when used)
Build-Library 'bgi' (Sources "$src\bgi")
# gxPascal: the compiler as a library (the tool and the IDE link it), the tool, the Delphi and C header importers
Build-Library 'gxpascal' ((Sources "$src\gxpascal") + $ncdesc + @("$repo\aesxcl\form\xfm.c"))
Build-Program 'gxpascal' @("$here\tools\gxpascal\gxpascal.c") @('-lgxpascal')
Build-Program 'dfmimport' @("$here\tools\dfmimport\dfmimport.c") @('-lgxpascal')
Build-Program 'chimport' @("$here\tools\chimport\chimport.c") @('-lgxpascal')
# gxBasic: the compiler, the VB6 importer
$gxbasic = (Sources "$src\gxbasic") + $ncdesc + @("$repo\aesxcl\form\xfm.c")
Build-Program 'gxbasic' ($gxbasic + @("$here\tools\gxbasic\gxbasic.c")) @()
Build-Program 'vbimport' ($gxbasic + @("$here\tools\vbimport\vbimport.c")) @()
# (A12) gxlsp: both compilers' editor calls behind the Language Server Protocol, for AESBuilder and other editors
Build-Program 'gxlsp' ($gxbasic + @("$here\tools\gxlsp\gxlsp.c")) @('-lgxpascal')
# the components' C API (aesxcl\ncomp\ncompc.h) and gxPascal's units' classes are ncompgen's, from the table
Build-Program 'ncompgen' ($ncdesc + @("$here\tools\ncompgen\ncompgen.c")) @()
if (Test-Path "$out\bin\ncompgen.exe") {
    & "$out\bin\ncompgen.exe" -check "$repo\aesxcl\ncomp\ncompc.h"
    if ($LASTEXITCODE) { Write-Host 'ncompc.h is not the descriptors'' (ncompgen -o aesxcl\ncomp\ncompc.h)' -ForegroundColor Red; $script:errors++ }
    & "$out\bin\ncompgen.exe" -checkpascal "$here\rtl"
    if ($LASTEXITCODE) { Write-Host 'rtl''s classes are not the descriptors'' (ncompgen -pascal lang\rtl)' -ForegroundColor Red; $script:errors++ }
}
if ($script:errors) { Write-Host "lang: $($script:errors) failed" -ForegroundColor Red; exit 1 }
Write-Host "lang: built in $out" -ForegroundColor Green
