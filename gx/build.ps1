# gx (A5): gxBasic's and gxPascal's GUI run time on AESXCL -- gx\*.c into spike\out\gx\libgx.a beside AESXCL's SDK
# (spike\build.ps1 first), gx\basic into libgxbasic.a (gxBasic's forms), gx\pascal into libgxpgui.a (gxPascal's
# Forms ... Graphics units' C side, on gx\basic's binding), and its test compsc (the components' API
# on lang\tests\basic\gui\comps.xfm).
#   .\build.ps1 [-Run]
param(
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
Remove-Item -ErrorAction SilentlyContinue "$out\libgx.a", "$out\libgxbasic.a"      # (fresh: no member of a file gone)
Remove-Item -ErrorAction SilentlyContinue "$out\obj\pascal\*.o"
& (Join-Path $Llvm 'bin\llvm-ar.exe') rcs "$out\libgx.a" @objs
if ($LASTEXITCODE) { throw 'llvm-ar failed' }
# gxBasic's forms: gx\basic (forms, controls, events, VB6's drawing and lists, CommonDialog) and lang's ncdialog.c (the
# system's dialogs), into libgxbasic.a; with lang's libgxrt.a (gxBasic's run time) a gxBasic program's forms run on AESXCL
New-Item -ItemType Directory -Force "$out\obj\basic" | Out-Null
$basicflags = @("-I$lang\src") + $flags      # (the sources' headers before the SDK's copies of them)
$basicobjs = @()
foreach ($f in @(Get-ChildItem "$here\basic\*.c") + @(Get-Item "$lang\src\ncomp\ncdialog.c")) {
    $o = Join-Path "$out\obj\basic" ($f.BaseName + '.o')
    $log = & $clang @basicflags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($f.Name)" }
    if ($log.Trim()) { Write-Host $log }
    $basicobjs += $o
}
& (Join-Path $Llvm 'bin\llvm-ar.exe') rcs "$out\libgxbasic.a" @basicobjs
if ($LASTEXITCODE) { throw 'llvm-ar failed (libgxbasic)' }
# gxPascal's forms: gx\pascal (the Forms, Controls ... Graphics units' npg_* and npc_*, on gx\basic's binding) into
# libgxpgui.a; a gxPascal GUI program links it with libgxbasic.a, libgx.a, lang's libnprt.a and libgxrt.a
New-Item -ItemType Directory -Force "$out\obj\pascal" | Out-Null
$pascalobjs = @()
foreach ($f in Get-ChildItem "$here\pascal\*.c") {
    $o = Join-Path "$out\obj\pascal" ($f.BaseName + '.o')
    $log = & $clang @basicflags -c $f.FullName -o $o 2>&1 | Out-String
    if ($LASTEXITCODE) { Write-Host $log; throw "compile failed: $($f.Name)" }
    if ($log.Trim()) { Write-Host $log }
    $pascalobjs += $o
}
Remove-Item -ErrorAction SilentlyContinue "$out\libgxpgui.a"
& (Join-Path $Llvm 'bin\llvm-ar.exe') rcs "$out\libgxpgui.a" @pascalobjs
if ($LASTEXITCODE) { throw 'llvm-ar failed (libgxpgui)' }
$libs = @("-L$out", '-lgx', "-L$sdk\lib", '-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static', '-limm32', '-lole32', '-loleaut32',
          '-luuid', '-lmsimg32', '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme', '-ldwmapi', '-lshell32')
# compsc: gxBasic's test form comps.xfm loaded, the components' members checked through ncompc.h
$log = & $clang @flags -mconsole "$here\tests\compsc.c" @libs -o "$out\compsc.exe" 2>&1 | Out-String
if ($LASTEXITCODE) { Write-Host $log; throw 'compsc: not built' }
if ($log.Trim()) { Write-Host $log }
Copy-Item "$repo\spike\out\fonts" $out -Recurse -Force
# the SDK's compilers (A5e): lang's tools and run times, gx's libraries, the headers their C includes, gxPascal's units
# and Free Pascal's Objects/Free Vision, and bin\gxbasic.cmd, bin\gxpascal.cmd (doc\sdk.md)
$langout = "$repo\spike\out\lang"
if (Test-Path "$langout\bin\gxpascal.exe") {
    New-Item -ItemType Directory -Force "$sdk\include\gxrt", "$sdk\include\nprt", "$sdk\include\osapp", "$sdk\include\ncomp", "$sdk\pascal\fpc" | Out-Null
    Copy-Item "$langout\bin\gxbasic.exe", "$langout\bin\gxpascal.exe", "$langout\bin\vbimport.exe", "$langout\bin\dfmimport.exe", "$langout\bin\chimport.exe", "$langout\bin\gxlsp.exe" "$sdk\bin" -Force
    Copy-Item "$langout\lib\libgxrt.a", "$langout\lib\libnprt.a", "$langout\lib\libbgi.a", "$out\libgx.a", "$out\libgxbasic.a", "$out\libgxpgui.a" "$sdk\lib" -Force
    Copy-Item "$lang\src\gxrt\gxrt.h", "$lang\src\gxrt\gxrt.inl" "$sdk\include\gxrt" -Force
    Copy-Item "$lang\src\nprt\nprt.h" "$sdk\include\nprt" -Force
    Copy-Item "$lang\src\bgi\graphics.h" "$sdk\include" -Force
    Copy-Item "$inc\osapp\osmain.h" "$sdk\include\osapp" -Force
    Copy-Item "$inc\ncomp\*.h" "$sdk\include\ncomp" -Force
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue "$sdk\pascal\rtl"
    Copy-Item "$lang\rtl" "$sdk\pascal\rtl" -Recurse -Force
    foreach ($d in 'objects', 'fv', 'rtl-console') {
        Remove-Item -Recurse -Force -ErrorAction SilentlyContinue "$sdk\pascal\fpc\$d"
        Copy-Item "$lang\third_party\fpc\$d" "$sdk\pascal\fpc\$d" -Recurse -Force
    }
    foreach ($c in 'gxbasic', 'gxpascal') {
        $cmd = (Get-Content "$repo\sdk\$c.cmd" -Raw).Replace('@LLVM@', $Llvm).Replace("`r`n", "`n").Replace("`n", "`r`n")   # cmd.exe's labels want CRLF
        Set-Content "$sdk\bin\$c.cmd" $cmd -NoNewline -Encoding ascii
    }
    Write-Host "SDK: gxbasic.cmd, gxpascal.cmd and their libraries in $sdk"
    # gxAda stays in its own folder (lang\doc\gxada.md); the SDK gets the command that finds it
    $gxada = if ($env:AESXCL_GXADA) { $env:AESXCL_GXADA } else { 'D:\claudelocal\gxada\sdk' }
    if (Test-Path "$gxada\bin\gxada.exe") {
        $cmd = (Get-Content "$repo\sdk\gxada.cmd" -Raw).Replace('@GXADA@', $gxada).Replace("`r`n", "`n").Replace("`n", "`r`n")
        Set-Content "$sdk\bin\gxada.cmd" $cmd -NoNewline -Encoding ascii
    }
}
else { Write-Host "SDK: no compilers (lang\build.ps1 first)" -ForegroundColor Yellow }
Write-Host "built $out\libgx.a, libgxbasic.a, libgxpgui.a and compsc"
if ($Run) {
    Push-Location "$lang\tests\basic\gui"                   # (its pictures)
    try { & "$out\compsc.exe" comps.xfm } finally { Pop-Location }
}
