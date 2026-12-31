# gx (A5e): the SDK's compiler commands, as a user or an IDE runs them -- bin\gxpascal.cmd and bin\gxbasic.cmd build
# programs from a copy in a folder whose name has spaces, and the programs run hidden (GXRT_GUI_HIDDEN=1) printing
# their .out.  spike\build.ps1, lang\build.ps1 and gx\build.ps1 first.
#   .\sdktest.ps1
$ErrorActionPreference = 'Continue'
$repo = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$bin = "$repo\spike\out\sdk\bin"
$tests = "$repo\lang\tests"
$work = "$repo\spike\out\gx\sdk test"
Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $work | Out-Null
$fails = 0

function Get-Lines([string[]] $text) {
    $l = @($text | ForEach-Object { $_.TrimEnd() })
    while ($l.Count -gt 0 -and $l[-1] -eq '') { $l = @($l | Select-Object -First ($l.Count - 1)) }
    return , $l
}

# a command line through cmd; then the program, its output against the .out
function Test-Build([string] $what, [string] $cmdline, [string] $exe, [string] $expected, [string] $hidden = '1') {
    $out = cmd /c "$cmdline 2>&1"
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exe)) { "sdk: $what FAIL (build)"; $out | Select-Object -First 15; $script:fails++; return }
    $env:GXRT_GUI_HIDDEN = $hidden
    $env:GXRT_LOCALE = 'en-US'
    $got = Get-Lines @(cmd /c "`"$exe`" 2>nul")
    $env:GXRT_GUI_HIDDEN = $null
    $env:GXRT_LOCALE = $null
    $want = Get-Lines @(Get-Content -Encoding UTF8 $expected)
    if (($got -join "`n") -ne ($want -join "`n")) { "sdk: $what FAIL (output)"; @('want:') + $want + @('got:') + $got | Select-Object -First 30; $script:fails++ }
    else { "sdk: $what" }
}

# gxPascal: a program with a form, a console program, a project with a unit in a folder of its own
Copy-Item -Recurse "$tests\pascal\gui" "$work\pascal gui"
Test-Build 'gxpascal login' "`"$bin\gxpascal.cmd`" `"$work\pascal gui\login.dpr`"" "$work\pascal gui\login.exe" "$tests\pascal\gui\login.out"
if (-not (Test-Path "$work\pascal gui\fonts\UNIFONT.OTF")) { 'sdk: gxpascal login FAIL (no fonts\UNIFONT.OTF beside it)'; $fails++ }
New-Item -ItemType Directory -Force "$work\pascal console" | Out-Null
Copy-Item "$tests\pascal\advrecords.pas" "$work\pascal console"
Test-Build 'gxpascal console' "`"$bin\gxpascal.cmd`" -o `"$work\pascal console\adv rec.exe`" `"$work\pascal console\advrecords.pas`"" "$work\pascal console\adv rec.exe" "$tests\pascal\advrecords.out"
Copy-Item -Recurse "$tests\pascal\projects\hello" "$work\hello project"
Test-Build 'gxpascal project -I' "`"$bin\gxpascal.cmd`" -I `"$work\hello project\lib`" `"$work\hello project\hello.dpr`"" "$work\hello project\hello.exe" "$tests\pascal\projects\hello\hello.out"
# gxBasic: a program with a form (Sub Main in a module), and one whose form unloads itself in Form_Load
Copy-Item -Recurse "$tests\basic\gui" "$work\basic gui"
Test-Build 'gxbasic newform' "`"$bin\gxbasic.cmd`" `"$work\basic gui\newform.bas`" `"$work\basic gui\login.frm`"" "$work\basic gui\newform.exe" "$tests\basic\gui\newform.out"
Test-Build 'gxbasic unloadtest' "`"$bin\gxbasic.cmd`" `"$work\basic gui\unloadtest.bas`" `"$work\basic gui\unloadform.frm`"" "$work\basic gui\unloadtest.exe" "$tests\basic\gui\unloadtest.out"
# (A13 V7) one with user controls (.ctl)
Test-Build 'gxbasic uctest' "`"$bin\gxbasic.cmd`" `"$work\basic gui\uctest.bas`" `"$work\basic gui\uchost.frm`" `"$work\basic gui\meter.ctl`" `"$work\basic gui\pair.ctl`"" "$work\basic gui\uctest.exe" "$tests\basic\gui\uctest.out" 2000
# aesxcl-cc: a C program; a panel's OnResize, by the program and by the user (the AES's test script)
Copy-Item "$repo\gx\tests\resize.c" $work
Test-Build 'aesxcl-cc resize' "`"$bin\aesxcl-cc.cmd`" `"$work\resize.c`" -Wall -Werror -mconsole -o `"$work\resize.exe`"" "$work\resize.exe" "$repo\gx\tests\resize.out"
$env:AESW_INJECT = 'wait:500;downw:82,100;wait:250;movew:92,100;wait:250;movew:102,100;wait:400;upw:102,100;wait:300;grow:40,20;wait:400;close'
$env:__COMPAT_LAYER = 'DpiUnaware'      # (places of a 100 % screen, whatever this one's scaling is)
$got = Get-Lines @(cmd /c "`"$work\resize.exe`" -user 2>nul")
$env:AESW_INJECT = $null
$env:__COMPAT_LAYER = $null
if (($got -join "`n") -ne ((Get-Lines @(Get-Content "$repo\gx\tests\resize-user.out")) -join "`n")) { 'sdk: aesxcl-cc resize -user FAIL'; $got; $fails++ } else { 'sdk: aesxcl-cc resize -user' }
# a status bar in the window's frame: its sliders above it, the sizer in it; sized by the user at the end
Copy-Item "$repo\gx\tests\statusframe.c" $work
$out = cmd /c "`"$bin\aesxcl-cc.cmd`" `"$work\statusframe.c`" -Wall -Werror -mconsole -o `"$work\statusframe.exe`" 2>&1"
$env:AESW_INJECT = 'wait:2600;grow:60,40;wait:500;close'
$got = Get-Lines @(cmd /c "`"$work\statusframe.exe`" 2>nul")
$env:AESW_INJECT = $null
if (($got -join "`n") -ne ((Get-Lines @(Get-Content "$repo\gx\tests\statusframe.out")) -join "`n")) { 'sdk: aesxcl-cc statusframe FAIL'; $out; $got; $fails++ } else { 'sdk: aesxcl-cc statusframe' }
# an error: file:line:col: error:, exit 1
Set-Content "$work\bad.dpr" "program Bad;`r`nbegin`r`n  Foo;`r`nend.`r`n"
$out = cmd /c "`"$bin\gxpascal.cmd`" `"$work\bad.dpr`" 2>&1"
if ($LASTEXITCODE -ne 1 -or -not ($out -match 'bad\.dpr:3:\d+: error:')) { 'sdk: gxpascal error FAIL'; $out; $fails++ } else { 'sdk: gxpascal error' }
"sdk: $fails failed"
exit $fails
