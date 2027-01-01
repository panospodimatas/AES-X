<#
  gxPascal's tests (Windows x64; lang\build.ps1 first):

    .\pascal.ps1 [-Config Debug] [-Only <regex>]
  -Only runs only the programs and error tests (sections 1 and 2) whose names match it.

  1. Every tests\pascal\<name>.pas with a <name>.out: gxpascal makes its C (units are found beside it), clang
     builds it with nprt and gxrt (-fwrapv, -fno-strict-aliasing, warnings on), and what it prints must be <name>.out (line ends'
     blanks aside). GXRT_LEAKS=1 is set, so a string the program loses shows on stderr and fails the test.
  2. Every tests\pascal\errors\<name>.pas says in its first line what must happen:
       // error: <line>: <text>     gxpascal refuses it with that message at that line
       // runtime: <text>           it builds, then stops with that on stderr
  4c. C headers, tests\pascal\cheader: chimport makes a unit, a program uses it with the library's C.
  4d. Turbo Pascal's world (tests\pascal\tv: Free Vision, Objects, Crt, Dos) without a console.
  4e. The BGI (tests\pascal\graph: the Graph unit, <graphics.h>, Free Pascal's graph demos) without a window,
      each frame a checksum in <name>.screen.
  Programs with forms (tests\pascal\gui), IDE projects and Delphi imports come back with gxPascal's forms on
  AESXCL (.xfm). Programs run in spike\out\lang\tests\pascal\<name>, so the files they make stay there.
#>
param(
    [ValidateSet('Release', 'Debug')] [string] $Config = 'Release',
    [string] $LLVM = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [string] $Only = '',
    # what -Only never runs (4 on): with -Only parts at the same time, the whole suite
    [switch] $Rest,
    # only the programs with forms that have an "{ inject: STEPS }" line: shown, the AES's test script their user (it
    # takes the mouse and the keyboard); without -User they are left out
    [switch] $User
)

$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot
$Out = "$(Split-Path $Root)\spike\out\lang"
$Arch = 'x64'
$cc = "$LLVM\bin\x86_64-w64-mingw32-clang.exe"
$gxpascal = "$Out\bin\gxpascal.exe"
$work = "$Out\tests\pascal"
$env:GXRT_LEAKS = '1'
$env:GXRT_LOCALE = 'en-US'
$fails = 0
$count = 0
$defines = @('-D', 'WINDOWS', '-D', 'MSWINDOWS', '-D', 'CPU64')
$syslibs = @('-lshlwapi', '-lcomctl32', '-lole32', '-loleaut32', '-luuid', '-lcomdlg32', '-lshell32', '-lgdi32', '-luser32', '-lwinmm')

function Invoke-Native([string] $exe, [string[]] $toolArgs) {
    $ErrorActionPreference = 'Continue'
    $text = & $exe @toolArgs 2>&1 | ForEach-Object { "$_" }
    return [pscustomobject]@{ Code = $LASTEXITCODE; Text = @($text) }
}

# Lines without their ends' blanks, the last empty ones dropped
function Get-Lines([string[]] $lines) {
    $l = @($lines | ForEach-Object { $_.TrimEnd() })
    while ($l.Count -gt 0 -and $l[-1] -eq '') { $l = @($l | Select-Object -First ($l.Count - 1)) }
    return , $l
}

# gxpascal, then clang: the program's path, or $null and the messages
function Build-Pascal([string] $src, [string] $dir) {
    $name = [System.IO.Path]::GetFileNameWithoutExtension($src)
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
    New-Item -ItemType Directory -Force "$dir\gen" | Out-Null
    $r = Invoke-Native $gxpascal (@('-o', "$dir\gen", '-I', "$Root\rtl") + $defines + @($src))
    if ($r.Code -ne 0) { return [pscustomobject]@{ Exe = $null; Text = $r.Text; Stage = 'gxpascal' } }
    $cfiles = @(Get-ChildItem "$dir\gen\*.c" | ForEach-Object FullName)
    $exe = "$dir\$name.exe"
    $r = Invoke-Native $cc (@('-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality', '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-Wno-incompatible-pointer-types-discards-qualifiers', "-I$Root\src", "-I$dir\gen") + $cfiles + @("-L$Out\lib", '-lnprt', '-lgxrt') + $syslibs + @('-o', $exe))
    if ($r.Code -ne 0) { return [pscustomobject]@{ Exe = $null; Text = $r.Text; Stage = 'clang' } }
    $warn = @($r.Text | Where-Object { $_ -match 'warning:' })
    return [pscustomobject]@{ Exe = $exe; Text = $warn; Stage = '' }
}

function Fail([string] $name, [string] $why, [string[]] $text) {
    $script:fails++
    Write-Host "FAIL $name : $why" -ForegroundColor Red
    $text | Select-Object -First 20 | ForEach-Object { Write-Host "    $_" }
}

if (-not (Test-Path $gxpascal) -or -not (Test-Path "$Out\lib\libnprt.a")) { Write-Host 'pascal: lang\build.ps1 first' -ForegroundColor Red; exit 1 }

# 1. programs and what they print
foreach ($src in Get-ChildItem "$Root\tests\pascal\*.pas") {
    if ($Rest -or $User -or ($Only -and $src.BaseName -notmatch $Only)) { continue }
    $expected = [System.IO.Path]::ChangeExtension($src.FullName, '.out')
    if (-not (Test-Path $expected)) { continue }
    $count++
    $dir = "$work\$($src.BaseName)"
    $b = Build-Pascal $src.FullName $dir
    if ($b.Exe -eq $null) { Fail $src.Name "$($b.Stage) failed" $b.Text; continue }
    if ($b.Text.Count -gt 0) { Fail $src.Name 'warnings in the C' $b.Text; continue }
    # a first line "{ locale: el-GR }" runs it in that locale
    $first = Get-Content $src.FullName -TotalCount 1
    if ($first -match 'locale:\s*([A-Za-z-]+)') { $env:GXRT_LOCALE = $Matches[1] }
    Push-Location $dir
    $ErrorActionPreference = 'Continue'
    $stdout = & $b.Exe 2> "$dir\stderr.txt" | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    Pop-Location
    $env:GXRT_LOCALE = 'en-US'
    $stderr = @(Get-Content "$dir\stderr.txt" -ErrorAction SilentlyContinue)
    $got = Get-Lines @($stdout)
    $want = Get-Lines @(Get-Content -Encoding UTF8 $expected)
    if ($code -ne 0) { Fail $src.Name "exit code $code" ($stderr + $got); continue }
    if ($stderr.Count -gt 0) { Fail $src.Name 'stderr' $stderr; continue }
    if (($got -join "`n") -ne ($want -join "`n")) {
        $diff = @()
        for ($i = 0; $i -lt [Math]::Max($got.Count, $want.Count); $i++) {
            if ($got[$i] -ne $want[$i]) { $diff += "line $($i + 1): want '$($want[$i])' got '$($got[$i])'" }
        }
        Fail $src.Name 'output' $diff
        continue
    }
}

# 2. errors
foreach ($src in Get-ChildItem "$Root\tests\pascal\errors\*.pas") {
    if ($Rest -or $User -or ($Only -and $src.BaseName -notmatch $Only)) { continue }
    $count++
    $first = (Get-Content $src.FullName -TotalCount 1)
    $dir = "$work\errors\$($src.BaseName)"
    if ($first -match '^//\s*error:\s*(\d+):\s*(.+)$') {
        $line = $Matches[1]
        $text = $Matches[2].Trim()
        $b = Build-Pascal $src.FullName $dir
        if ($b.Exe -ne $null) { Fail $src.Name 'compiled, should not' @(); continue }
        $hit = @($b.Text | Where-Object { $_ -match (':' + $line + ':\d+: error: ') -and $_.Contains($text) })
        if ($hit.Count -eq 0) { Fail $src.Name "no '$line`: $text'" $b.Text }
    }
    elseif ($first -match '^//\s*runtime:\s*(.+)$') {
        $text = $Matches[1].Trim()
        $b = Build-Pascal $src.FullName $dir
        if ($b.Exe -eq $null) { Fail $src.Name "$($b.Stage) failed" $b.Text; continue }
        Push-Location $dir
        $ErrorActionPreference = 'Continue'
        & $b.Exe 2> "$dir\stderr.txt" | Out-Null
        $code = $LASTEXITCODE
        $ErrorActionPreference = 'Stop'
        Pop-Location
        $stderr = @(Get-Content "$dir\stderr.txt" -ErrorAction SilentlyContinue)
        if ($code -eq 0 -or -not (($stderr -join "`n").Contains($text))) { Fail $src.Name "exit $code, stderr not '$text'" $stderr }
    }
    else { Fail $src.Name 'first line says nothing' @() }
}

# 3. programs with forms (tests\pascal\gui\<name>.dpr, their units' forms .xfm): built as in 1 with gxPascal's forms on
#    AESXCL (spike\out\gx: libgxpgui, libgxbasic, libgx; gx\build.ps1 first) and the SDK, run with no window
#    (GXRT_GUI_HIDDEN=1, or the first line's "hidden: <ms>": the loop runs that long, timers tick); a first line
#    "// error: <line>: <text>" as in 2
$gx = "$(Split-Path $Root)\spike\out\gx"
$sdk = "$(Split-Path $Root)\spike\out\sdk"
$guilibs = @("-L$gx", '-lgxpgui', '-lgxbasic', '-lgx', "-L$Out\lib", '-lnprt', '-lgxrt', "-L$sdk\lib", '-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static',
    '-limm32', '-lmsimg32', '-lpthread', '-luxtheme', '-ldwmapi') + $syslibs
$cwarn = @('-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality', '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-Wno-incompatible-pointer-types-discards-qualifiers')

function Invoke-Gui([string] $exe, [string] $dir, [string] $hidden) {
    $env:GXRT_GUI_HIDDEN = $hidden
    Push-Location $dir
    $ErrorActionPreference = 'Continue'
    # (cmd's redirection: PowerShell's own makes each stderr line an error record)
    $stdout = cmd /c "`"$exe`" 2>`"$dir\stderr.txt`"" | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    Pop-Location
    $env:GXRT_GUI_HIDDEN = $null
    # (AESXCL's theme note aside)
    $stderr = @(Get-Content "$dir\stderr.txt" -ErrorAction SilentlyContinue | Where-Object { $_ -ne '' -and $_ -notmatch '^(theme: |AESW: wshot )' })
    return [pscustomobject]@{ Code = $code; Out = (Get-Lines @($stdout)); Err = $stderr }
}

# gxpascal over a GUI program, then clang with the forms' libraries: the program's path, or $null and the messages
function Build-Gui([string] $src, [string] $dir, [string[]] $more = @()) {
    $name = [System.IO.Path]::GetFileNameWithoutExtension($src)
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
    New-Item -ItemType Directory -Force "$dir\gen" | Out-Null
    $r = Invoke-Native $gxpascal (@('-o', "$dir\gen", '-I', "$Root\rtl") + $more + $defines + @($src))
    if ($r.Code -ne 0) { return [pscustomobject]@{ Exe = $null; Text = $r.Text; Stage = 'gxpascal' } }
    $cfiles = @(Get-ChildItem "$dir\gen\*.c" | ForEach-Object FullName)
    $exe = "$dir\$name.exe"
    $r = Invoke-Native $cc ($cwarn + @("-I$Root\src", "-I$dir\gen") + $cfiles + $guilibs + @('-o', $exe))
    if ($r.Code -ne 0) { return [pscustomobject]@{ Exe = $null; Text = $r.Text; Stage = 'clang' } }
    return [pscustomobject]@{ Exe = $exe; Text = @($r.Text | Where-Object { $_ -match 'warning:' }); Stage = '' }
}

$guitests = @(Get-ChildItem "$Root\tests\pascal\gui\*.dpr" -ErrorAction SilentlyContinue)
if ($guitests.Count -gt 0 -and -not (Test-Path "$gx\libgxpgui.a")) { Write-Host "no $gx\libgxpgui.a (gx\build.ps1)" -ForegroundColor Red; exit 1 }
foreach ($src in $guitests) {
    if ($Rest -or ($Only -and $src.BaseName -notmatch $Only)) { continue }
    $expected = [System.IO.Path]::ChangeExtension($src.FullName, '.out')
    $first = Get-Content $src.FullName -TotalCount 1
    $inject = [regex]::Match((Get-Content $src.FullName -TotalCount 2)[1], '^\{ inject: (.+?) \}').Groups[1].Value
    if ($User -ne [bool]$inject) { continue }
    $wanterr = $first -match '^//\s*error:\s*(\d+):\s*(.+)$'
    if (-not $wanterr -and -not (Test-Path $expected)) { continue }
    $count++
    $dir = "$work\gui\$($src.BaseName)"
    $b = Build-Gui $src.FullName $dir
    if ($wanterr) {
        $line = $Matches[1]
        $text = $Matches[2].Trim()
        if ($b.Exe -ne $null) { Fail $src.Name 'compiled, should not' @(); continue }
        $hit = @($b.Text | Where-Object { $_ -match (':' + $line + ':\d+: error: ') -and $_.Contains($text) })
        if ($hit.Count -eq 0) { Fail $src.Name "no '$line`: $text'" $b.Text }
        continue
    }
    if ($b.Exe -eq $null) { Fail $src.Name "$($b.Stage) failed" $b.Text; continue }
    if ($b.Text.Count -gt 0) { Fail $src.Name 'warnings in the C' $b.Text; continue }
    # (the script's places are a 100 % screen's: Windows runs it as on one)
    # ("{ drawn too": once more without Windows's own controls, as it is on every other system)
    foreach ($drawn in @(if ($inject -and (Select-String -Path $src.FullName -SimpleMatch '{ drawn too' -Quiet)) { '', '1' } else { '' })) {
    if ($inject) { $env:AESW_INJECT = $inject; $env:__COMPAT_LAYER = 'DpiUnaware' }
    $env:AESXCL_DRAWN = $drawn
    $g = Invoke-Gui $b.Exe $dir $(if ($inject) { '' } elseif ($first -match 'hidden:\s*(\d+)') { $Matches[1] } else { '1' })
    $env:AESW_INJECT = $env:__COMPAT_LAYER = $env:AESXCL_DRAWN = $null
    $want = Get-Lines @(Get-Content -Encoding UTF8 $expected)
    if ($g.Code -ne 0) { Fail $src.Name "exit code $($g.Code)" ($g.Err + $g.Out); continue }
    if ($g.Err.Count -gt 0) { Fail $src.Name 'stderr' $g.Err; continue }
    if (($g.Out -join "`n") -ne ($want -join "`n")) {
        $diff = @()
        for ($i = 0; $i -lt [Math]::Max($g.Out.Count, $want.Count); $i++) {
            if ($g.Out[$i] -ne $want[$i]) { $diff += "line $($i + 1): want '$($want[$i])' got '$($g.Out[$i])'" }
        }
        Fail $src.Name "output$(if ($drawn) { ' (drawn)' })" $diff
    }
    }
}

if ($Only -or $User) {
    Write-Host ("pascal ($Arch $Config, only '$Only'): {0} tests, {1} failed" -f $count, $fails) -ForegroundColor $(if ($fails) { 'Red' } else { 'Green' })
    exit $fails
}

# 4. projects (tests\pascal\projects\<name>\<name>.dpr with a <name>.out): built as in 3 (a project's units in its
#    folders: -I each), run hidden; what they print must be <name>.out
#    and the examples with forms (examples\pascal-*\ with an .xfm): they build, and run hidden without a word
$projects = @(Get-ChildItem "$Root\tests\pascal\projects\*\*.dpr" -ErrorAction SilentlyContinue | Where-Object { Test-Path ([System.IO.Path]::ChangeExtension($_.FullName, '.out')) })
$projects += @(Get-ChildItem "$Root\examples\pascal-*\*.dpr" -ErrorAction SilentlyContinue | Where-Object { Test-Path "$($_.Directory.FullName)\*.xfm" })
foreach ($dpr in $projects) {
    $count++
    $name = "$($dpr.Directory.Parent.Name)\$($dpr.Directory.Name)"
    $dir = "$work\projects\$($dpr.Directory.Name)"
    $inc = @(Get-ChildItem -Directory -Recurse $dpr.Directory.FullName | ForEach-Object { '-I'; $_.FullName })
    $b = Build-Gui $dpr.FullName $dir ($inc + @('-T', 'x64'))
    if ($b.Exe -eq $null) { Fail $name "$($b.Stage) failed" $b.Text; continue }
    if ($b.Text.Count -gt 0) { Fail $name 'warnings in the C' $b.Text; continue }
    $g = Invoke-Gui $b.Exe $dir '1'
    $outfile = [System.IO.Path]::ChangeExtension($dpr.FullName, '.out')
    $want = if (Test-Path $outfile) { Get-Lines @(Get-Content -Encoding UTF8 $outfile) } else { , @() }
    if ($g.Code -ne 0) { Fail $name "exit code $($g.Code)" ($g.Err + $g.Out); continue }
    if ($g.Err.Count -gt 0) { Fail $name 'stderr' $g.Err; continue }
    if (($g.Out -join "`n") -ne ($want -join "`n")) { Fail $name 'output' (@('want:') + $want + @('got:') + $g.Out) }
}

# 4b. Delphi projects, tests\pascal\delphi\<name>\<Name>.dpr: dfmimport makes them gxPascal's; its notes must be
#     <Name>.notes and each file of want\ the one it made, then it builds as in 3 and runs hidden (5 s, so timers
#     tick), printing <Name>.out
$dfmimport = "$Out\bin\dfmimport.exe"
foreach ($dpr in @(Get-ChildItem "$Root\tests\pascal\delphi\*\*.dpr" -ErrorAction SilentlyContinue)) {
    $count++
    $name = "delphi\$($dpr.Directory.Name)"
    $dir = "$work\delphi\$($dpr.Directory.Name)"
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
    New-Item -ItemType Directory -Force "$dir\src" | Out-Null
    $r = Invoke-Native $dfmimport @('-o', "$dir\src", $dpr.FullName)
    if ($r.Code -ne 0) { Fail $name 'dfmimport failed' $r.Text; continue }
    $notes = @($r.Text | Where-Object { $_ -like 'note: *' })
    $wantnotes = @(Get-Content -Encoding UTF8 ([System.IO.Path]::ChangeExtension($dpr.FullName, '.notes')) | Where-Object { $_ })
    if (($notes -join "`n") -ne ($wantnotes -join "`n")) { Fail $name 'notes' (@('want:') + $wantnotes + @('got:') + $notes); continue }
    $bad = @(Get-ChildItem "$($dpr.Directory.FullName)\want\*" -ErrorAction SilentlyContinue | Where-Object {
            -not (Test-Path "$dir\src\$($_.Name)") -or ((Get-Content -Raw -Encoding UTF8 "$dir\src\$($_.Name)") -replace "`r", '') -ne ((Get-Content -Raw -Encoding UTF8 $_.FullName) -replace "`r", '') })
    if ($bad.Count -gt 0) { Fail $name "not as in want\: $($bad.Name -join ', ')" @(); continue }
    $made = Get-ChildItem "$dir\src\*.dpr" | Select-Object -First 1
    $b = Build-Gui $made.FullName "$dir\build"
    if ($b.Exe -eq $null) { Fail $name "$($b.Stage) failed" $b.Text; continue }
    if ($b.Text.Count -gt 0) { Fail $name 'warnings in the C' $b.Text; continue }
    $g = Invoke-Gui $b.Exe "$dir\build" '5000'
    $want = Get-Lines @(Get-Content -Encoding UTF8 ([System.IO.Path]::ChangeExtension($dpr.FullName, '.out')))
    if ($g.Code -ne 0) { Fail $name "exit code $($g.Code)" ($g.Err + $g.Out); continue }
    if ($g.Err.Count -gt 0) { Fail $name 'stderr' $g.Err; continue }
    if (($g.Out -join "`n") -ne ($want -join "`n")) { Fail $name 'output' (@('want:') + $want + @('got:') + $g.Out) }
}

# 4c. C headers, tests\pascal\cheader\<name>\<name>.h: chimport makes its unit (clang x64 reads it);
#     its notes must be <name>.notes and the unit want\<name>.pas, then <name>test.pas beside it
#     builds with the unit and the library's <name>.c, and prints <name>test.out
$chimport = "$Out\bin\chimport.exe"
foreach ($h in @(Get-ChildItem "$Root\tests\pascal\cheader\*\*.h" -ErrorAction SilentlyContinue | Where-Object { $_.BaseName -eq $_.Directory.Name })) {
    $count++
    $base = $h.BaseName
    $name = "cheader\$base"
    $dir = "$work\cheader\$base"
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
    New-Item -ItemType Directory -Force "$dir\gen" | Out-Null
    $r = Invoke-Native $chimport @('-clang', "$LLVM\bin\x86_64-w64-mingw32-clang.exe", '-o', "$dir\$base.pas", $h.FullName)
    if ($r.Code -ne 0) { Fail $name 'chimport failed' $r.Text; continue }
    $notes = @($r.Text | Where-Object { $_ -like 'note: *' -or $_ -like 'clang: *' })
    $wantnotes = @(Get-Content -Encoding UTF8 "$($h.Directory.FullName)\$base.notes" | Where-Object { $_ })
    if (($notes -join "`n") -ne ($wantnotes -join "`n")) { Fail $name 'notes' (@('want:') + $wantnotes + @('got:') + $notes); continue }
    if (((Get-Content -Raw -Encoding UTF8 "$dir\$base.pas") -replace "`r", '') -ne ((Get-Content -Raw -Encoding UTF8 "$($h.Directory.FullName)\want\$base.pas") -replace "`r", '')) { Fail $name "$base.pas is not as want\$base.pas" @(); continue }
    $prog = "$($h.Directory.FullName)\$($base)test.pas"
    $r = Invoke-Native $gxpascal (@('-o', "$dir\gen", '-I', "$Root\rtl", '-I', $dir) + $defines + @($prog))
    if ($r.Code -ne 0) { Fail $name 'gxpascal failed' $r.Text; continue }
    $cfiles = @(Get-ChildItem "$dir\gen\*.c" | ForEach-Object FullName) + @(Get-ChildItem "$($h.Directory.FullName)\*.c" | ForEach-Object FullName)
    $exe = "$dir\$($base)test.exe"
    $r = Invoke-Native $cc (@('-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality', '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-Wno-incompatible-pointer-types-discards-qualifiers', "-I$Root\src", "-I$dir\gen") + $cfiles + @("-L$Out\lib", '-lnprt', '-lgxrt') + $syslibs + @('-o', $exe))
    if ($r.Code -ne 0) { Fail $name 'clang failed' $r.Text; continue }
    $ErrorActionPreference = 'Continue'
    $got = Get-Lines @(& $exe 2>&1 | ForEach-Object { "$_" })
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    $want = Get-Lines @(Get-Content -Encoding UTF8 "$($h.Directory.FullName)\$($base)test.out")
    if ($code -ne 0) { Fail $name "exit code $code" $got; continue }
    if (($got -join "`n") -ne ($want -join "`n")) { Fail $name 'output' (@('want:') + $want + @('got:') + $got) }
}

# 4d. Turbo Pascal's world: tv\*.pas and Free Pascal's Free Vision example (third_party\fpc\examples),
#     with Free Pascal's Objects and Free Vision units (-F) and the Video, Keyboard, Mouse, Crt and Dos
#     units; run without a console (NPCON_TEST), keys from <name>.keys; what they print against
#     <name>.out, the screens they leave against <name>.screen (a clock's time as HH:MM:SS)
$fpc = "$Root\third_party\fpc"
$tvprogs = @(Get-ChildItem "$Root\tests\pascal\tv\*.pas" -ErrorAction SilentlyContinue)
$tvprogs += @(Get-ChildItem "$fpc\examples\*.pas" -ErrorAction SilentlyContinue | Where-Object { Test-Path "$Root\tests\pascal\tv\$($_.BaseName).keys" })
foreach ($src in $tvprogs) {
    $count++
    $base = $src.BaseName
    $name = "tv\$base"
    $dir = "$work\tv\$base"
    $exp = "$Root\tests\pascal\tv\$base"
    Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
    New-Item -ItemType Directory -Force "$dir\gen" | Out-Null
    # Free Pascal's own examples are in its mode (tv\*.pas say theirs)
    $mode = if ($src.DirectoryName -eq "$fpc\examples") { @('-M', 'fpc') } else { @() }
    $r = Invoke-Native $gxpascal (@('-o', "$dir\gen", '-T', $Arch) + $mode + @('-I', "$Root\rtl", '-F', "$fpc\objects", '-F', "$fpc\fv", '-I', "$fpc\rtl-console", $src.FullName))
    if ($r.Code -ne 0) { Fail $name 'gxpascal failed' $r.Text; continue }
    $cfiles = @(Get-ChildItem "$dir\gen\*.c" | ForEach-Object FullName)
    $exe = "$dir\$base.exe"
    $r = Invoke-Native $cc (@('-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality', '-Wno-unused-but-set-variable', '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-Wno-incompatible-pointer-types-discards-qualifiers', "-I$Root\src", "-I$dir\gen") + $cfiles + @("-L$Out\lib", '-lnprt', '-lgxrt') + $syslibs + @('-o', $exe))
    if ($r.Code -ne 0) { Fail $name 'clang failed' $r.Text; continue }
    $warn = @($r.Text | Where-Object { $_ -match 'warning:' })
    if ($warn.Count -gt 0) { Fail $name 'warnings in the C' $warn; continue }
    $env:NPCON_TEST = "$dir\screen.txt"
    $env:NPCON_KEYS = if (Test-Path "$exp.keys") { (Get-Content -Raw "$exp.keys").Trim() } else { '' }
    Push-Location $dir
    $ErrorActionPreference = 'Continue'
    $stdout = & $exe 2> "$dir\stderr.txt" | ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
    Pop-Location
    $env:NPCON_TEST = $null
    $env:NPCON_KEYS = $null
    $stderr = @(Get-Content "$dir\stderr.txt" -ErrorAction SilentlyContinue)
    if ($code -ne 0) { Fail $name "exit code $code" ($stderr + $stdout); continue }
    if ($stderr.Count -gt 0) { Fail $name 'stderr' $stderr; continue }
    if (Test-Path "$exp.out") {
        $got = Get-Lines @($stdout)
        $want = Get-Lines @(Get-Content -Encoding UTF8 "$exp.out")
        if (($got -join "`n") -ne ($want -join "`n")) { Fail $name 'output' (@('want:') + $want + @('got:') + $got); continue }
    }
    if (Test-Path "$exp.screen") {
        $got = Get-Lines @(Get-Content -Encoding UTF8 "$dir\screen.txt" -ErrorAction SilentlyContinue | ForEach-Object { $_ -replace '\d\d:\d\d:\d\d', 'HH:MM:SS' })
        $want = Get-Lines @(Get-Content -Encoding UTF8 "$exp.screen")
        if (($got -join "`n") -ne ($want -join "`n")) {
            $diff = @()
            for ($i = 0; $i -lt [Math]::Max($got.Count, $want.Count); $i++) {
                if ($got[$i] -ne $want[$i]) { $diff += "line $($i + 1): want '$($want[$i])' got '$($got[$i])'" }
            }
            Fail $name 'screen' $diff
            continue
        }
    }
}

# 4e. The BGI (libbgi): graph\*.pas with the Graph unit, graph\*.c with <graphics.h>, and Free
#     Pascal's graph demos (third_party\fpc\demo\graph) that have a graph\<name>.screen; run without a
#     window (NPCON_TEST): keys from <name>.keys, gxpascal's extra flags from <name>.flags (-U, -D);
#     what they print against <name>.out, their frames (a checksum each: at a "dump" key and at
#     CloseGraph) and screens against <name>.screen. A frame that differs: NPBGI_PNG=<prefix> writes them
if (Test-Path "$Out\lib\libbgi.a") {
    $gdir = "$Root\tests\pascal\graph"
    $gprogs = @(Get-ChildItem "$gdir\*.pas", "$gdir\*.c" -ErrorAction SilentlyContinue)
    $gprogs += @(Get-ChildItem "$fpc\demo\graph\*.pp" -ErrorAction SilentlyContinue | Where-Object { Test-Path "$gdir\$($_.BaseName).screen" })
    foreach ($src in $gprogs) {
        $count++
        $base = $src.BaseName
        $name = "graph\$base"
        $dir = "$work\graph\$base"
        $exp = "$gdir\$base"
        Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $dir
        New-Item -ItemType Directory -Force "$dir\gen" | Out-Null
        $exe = "$dir\$base.exe"
        $warnflags = @('-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality', '-Wno-unused-but-set-variable', '-Werror=incompatible-pointer-types', '-Werror=int-conversion', '-Wno-incompatible-pointer-types-discards-qualifiers')
        if ($src.Extension -eq '.c') {
            $r = Invoke-Native $cc (@('-std=gnu11', '-O1') + $warnflags + @("-I$Root\src\bgi", $src.FullName, "-L$Out\lib", '-lbgi') + $syslibs + @('-o', $exe))
        } else {
            $flags = if (Test-Path "$exp.flags") { @((Get-Content -Raw "$exp.flags").Trim() -split '\s+') } else { @() }
            $mode = if ($src.DirectoryName -eq "$fpc\demo\graph") { @('-M', 'fpc') } else { @() }
            $r = Invoke-Native $gxpascal (@('-o', "$dir\gen", '-T', $Arch) + $mode + $flags + @('-I', "$Root\rtl", '-F', "$fpc\objects", '-F', "$fpc\fv", '-I', "$fpc\rtl-console", $src.FullName))
            if ($r.Code -ne 0) { Fail $name 'gxpascal failed' $r.Text; continue }
            $cfiles = @(Get-ChildItem "$dir\gen\*.c" | ForEach-Object FullName)
            $r = Invoke-Native $cc (@('-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing') + $warnflags + @("-I$Root\src", "-I$dir\gen") + $cfiles + @("-L$Out\lib", '-lnprt', '-lgxrt', '-lbgi') + $syslibs + @('-o', $exe))
        }
        if ($r.Code -ne 0) { Fail $name 'clang failed' $r.Text; continue }
        $warn = @($r.Text | Where-Object { $_ -match 'warning:' })
        if ($warn.Count -gt 0) { Fail $name 'warnings in the C' $warn; continue }
        # the demos' data files beside them (the program runs in its folder)
        if ($src.DirectoryName -eq "$fpc\demo\graph") { Copy-Item "$fpc\demo\graph\*" $dir -Exclude '*.pp', '*.inc' -ErrorAction SilentlyContinue }
        $env:NPCON_TEST = "$dir\screen.txt"
        $env:NPCON_KEYS = if (Test-Path "$exp.keys") { (Get-Content -Raw "$exp.keys").Trim() } else { '' }
        Push-Location $dir
        $ErrorActionPreference = 'Continue'
        # an empty line in: a ReadLn at the end (mandel's) ends
        $stdout = '' | & $exe 2> "$dir\stderr.txt" | ForEach-Object { "$_" }
        $code = $LASTEXITCODE
        $ErrorActionPreference = 'Stop'
        Pop-Location
        $env:NPCON_TEST = $null
        $env:NPCON_KEYS = $null
        $stderr = @(Get-Content "$dir\stderr.txt" -ErrorAction SilentlyContinue)
        if ($code -ne 0) { Fail $name "exit code $code" ($stderr + $stdout); continue }
        if ($stderr.Count -gt 0) { Fail $name 'stderr' $stderr; continue }
        if (Test-Path "$exp.out") {
            $got = Get-Lines @($stdout)
            $want = Get-Lines @(Get-Content -Encoding UTF8 "$exp.out")
            if (($got -join "`n") -ne ($want -join "`n")) { Fail $name 'output' (@('want:') + $want + @('got:') + $got); continue }
        }
        if (Test-Path "$exp.screen") {
            $got = Get-Lines @(Get-Content -Encoding UTF8 "$dir\screen.txt" -ErrorAction SilentlyContinue | ForEach-Object { $_ -replace '\d\d:\d\d:\d\d', 'HH:MM:SS' })
            $want = Get-Lines @(Get-Content -Encoding UTF8 "$exp.screen")
            if (($got -join "`n") -ne ($want -join "`n")) {
                $diff = @()
                for ($i = 0; $i -lt [Math]::Max($got.Count, $want.Count); $i++) {
                    if ($got[$i] -ne $want[$i]) { $diff += "line $($i + 1): want '$($want[$i])' got '$($got[$i])'" }
                }
                Fail $name 'screen (frames: NPBGI_PNG)' $diff
                continue
            }
        }
    }
}

Write-Host ("pascal (x64 $Config): {0} tests, {1} failed" -f $count, $fails) -ForegroundColor $(if ($fails) { 'Red' } else { 'Green' })
exit $fails
