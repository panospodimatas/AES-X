# gx (A5c): gxBasic's forms on AESXCL -- lang\tests\basic\gui programs and lang\tests\basic\vb6 projects, as
# NappBuilder's basic.ps1 ran them: gxbasic (each form its .xfm), clang, linked with gx's run time (libgxbasic,
# libgx), lang's libgxrt and AESXCL; run with GXRT_GUI_HIDDEN (no window) and their output compared with their .out.
# lang\build.ps1 and build.ps1 first.
#   .\basic.ps1 [-Only name,...]
param(
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [string[]]$Only = @()
)
$ErrorActionPreference = 'Continue'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Split-Path -Parent $here
$sdk = Join-Path $repo 'spike\out\sdk'
$out = Join-Path $repo 'spike\out\gx'
$work = Join-Path $out 'basic'
$langout = "$repo\spike\out\lang"
$tests = "$repo\lang\tests\basic"
$gxbasic = "$langout\bin\gxbasic.exe"
$vbimport = "$langout\bin\vbimport.exe"
foreach ($f in $gxbasic, "$langout\lib\libgxrt.a", "$out\libgxbasic.a") { if (-not (Test-Path $f)) { throw "missing $f (lang\build.ps1, then gx\build.ps1)" } }
$clang = Join-Path $Llvm 'bin\clang.exe'
$flags = @('--target=x86_64-w64-mingw32', '-std=gnu11', '-O1', '-fno-strict-aliasing', '-w', "-I$out\include", "-I$sdk\include", "-I$repo\lang\src")
$libs = @("-L$out", '-lgxbasic', '-lgx', "-L$langout\lib", '-lgxrt', "-L$sdk\lib", '-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static',
          '-limm32', '-lole32', '-loleaut32', '-luuid', '-lmsimg32', '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme',
          '-ldwmapi', '-lshell32', '-lshlwapi', '-lwinmm', '-mwindows')

function Invoke-Native([string] $exe, [string[]] $toolArgs) {
    $text = & $exe @toolArgs 2>&1 | ForEach-Object { "$_" }
    return [pscustomobject]@{ Code = $LASTEXITCODE; Text = @($text) }
}
function Get-Lines([string[]] $text) { return @($text | ForEach-Object { $_ -split "`n" } | ForEach-Object { $_.TrimEnd() }) }
function Remove-TrailingEmpty([string[]] $lines) {
    $n = $lines.Count
    while ($n -gt 0 -and $lines[$n - 1] -eq '') { $n-- }
    if ($n -eq 0) { return @() }
    return @($lines[0..($n - 1)])
}

# A program with forms (each .frm's form the .xfm beside it): gxbasic, clang; $null or what went wrong
function Build-Gui([string] $name, [string] $dir, [string[]] $sources) {
    $r = Invoke-Native $gxbasic (@('-o', $dir) + $sources)
    if ($r.Code -ne 0) { return @('gxbasic:') + $r.Text }
    $c = @(Get-ChildItem "$dir\*.c" | ForEach-Object FullName)
    $r = Invoke-Native $clang ($flags + @("-I$dir") + $c + @('-o', "$dir\$name.exe") + $libs)
    if ($r.Code -ne 0) { return @('clang:') + ($r.Text | Select-Object -First 20) }
    return $null
}

# Run hidden (1, or the milliseconds its loop may run), its output against the .out; (A13) a case with an
# "' inject: STEPS" line runs shown instead, the AES's test script (spike\aes_win.c's AESW_INJECT) its user, and with
# a "' trace: WORD" line AESXCL's trace lines of that word (AXTRACE) are in its output
function Test-Gui([string] $what, [string] $exe, [string] $expected, [string] $hidden, [string] $inject = '', [string] $trace = '') {
    $env:AXPRINT_OWN = '1'          # (AESXCL's own print dialog: Windows's waits for a person)
    # (its clicks are at places of a 100 % screen: Windows runs it as on one, whatever this one's scaling is)
    if ($inject) { $env:AESW_INJECT = $inject; $env:__COMPAT_LAYER = 'DpiUnaware'; $hidden = $null }
    $env:GXRT_GUI_HIDDEN = $hidden
    $env:GXRT_LOCALE = 'en-US'
    $env:GXRT_LEAKS = '1'                # (what a program leaves unreleased: on stderr, as the other platforms' runs)
    if ($trace) { $env:AXTRACE = '1' }
    $p = Start-Process -FilePath $exe -NoNewWindow -PassThru -RedirectStandardOutput "$exe.out.txt" -RedirectStandardError "$exe.err.txt"
    $null = $p.Handle                       # (else PowerShell never gives its ExitCode)
    $done = $p.WaitForExit(60000)
    $env:GXRT_GUI_HIDDEN = $null
    $env:GXRT_LEAKS = $null
    $env:AESW_INJECT = $null
    $env:__COMPAT_LAYER = $null
    $env:AXTRACE = $null
    if (-not $done) { $p.Kill(); return "basic: $what FAIL (did not end in 60 s)" }
    # (AESXCL's theme note aside)
    $got = @(Get-Lines (Get-Content -Encoding UTF8 "$exe.out.txt")) + @(Get-Content -Encoding UTF8 "$exe.err.txt" | Where-Object { $_ -notmatch '^(theme|AESW): ' })
    if ($trace) { $got = @($got | Where-Object { $_ -notmatch '^AESXCL: ' -or $_ -match "^AESXCL: $trace " }) }
    $want = Get-Lines (Get-Content -Encoding UTF8 $expected)
    $got = Remove-TrailingEmpty $got
    $want = Remove-TrailingEmpty $want
    if ($p.ExitCode -ne 0 -or ($got -join "`n") -ne ($want -join "`n")) {
        "basic: $what FAIL (exit $($p.ExitCode))"
        Compare-Object $want $got | Select-Object -First 12 | ForEach-Object { "  $($_.SideIndicator) $($_.InputObject)" }
        return
    }
    "basic: $what"
}

$fails = 0
$cases = @()
foreach ($bas in Get-ChildItem "$tests\gui\*.bas") {
    $expected = [System.IO.Path]::ChangeExtension($bas.FullName, '.out')
    if (Test-Path $expected) { $cases += [pscustomobject]@{ Name = $bas.BaseName; What = "gui\$($bas.BaseName)"; Bas = $bas; Expected = $expected; Vbp = $null } }
}
foreach ($vbp in Get-ChildItem "$tests\vb6\*\*.vbp") {
    $expected = "$($vbp.DirectoryName)\$($vbp.BaseName).out"
    if (Test-Path $expected) { $cases += [pscustomobject]@{ Name = $vbp.BaseName; What = "vb6\$($vbp.BaseName)"; Bas = $null; Expected = $expected; Vbp = $vbp } }
}
foreach ($case in $cases) {
    if ($Only.Count -and $Only -notcontains $case.Name) { continue }
    $dir = "$work\$($case.Name)"
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    New-Item -ItemType Directory -Force $dir | Out-Null
    $hidden = '1'
    $inject = ''
    $trace = ''
    if ($case.Bas) {
        $sources = @($case.Bas.FullName)
        $m = Select-String -Path $case.Bas.FullName -Pattern "^' modules: (.*)$" | Select-Object -First 1
        if ($m) { $sources += @($m.Matches[0].Groups[1].Value -split '\s+' | Where-Object { $_ } | ForEach-Object { "$tests\gui\$_" }) }
        $h = Select-String -Path $case.Bas.FullName -Pattern "^' hidden: (\d+)" | Select-Object -First 1
        if ($h) { $hidden = $h.Matches[0].Groups[1].Value }
        $j = Select-String -Path $case.Bas.FullName -Pattern "^' inject: (.+)$" | Select-Object -First 1
        if ($j) { $inject = $j.Matches[0].Groups[1].Value.Trim() }
        $j = Select-String -Path $case.Bas.FullName -Pattern "^' trace: (\w+)" | Select-Object -First 1
        if ($j) { $trace = $j.Matches[0].Groups[1].Value }
    } else {
        $r = Invoke-Native $vbimport @('-o', $dir, $case.Vbp.FullName)
        if ($r.Code -ne 0) { "basic: $($case.What) FAIL (vbimport)"; $fails++; continue }
        $nproj = Get-ChildItem "$dir\*.nproj" | Select-Object -First 1
        $sources = @(Select-String -Path $nproj.FullName -Pattern '^\s*file "(.*)"' | ForEach-Object { "$dir\$($_.Matches[0].Groups[1].Value)" } | Where-Object { $_ -notlike '*.xfm' })
    }
    $err = Build-Gui $case.Name $dir $sources
    if (-not $case.Bas) {
        $h = $sources | ForEach-Object { Select-String -Path $_ -Pattern "^' hidden: (\d+)" } | Select-Object -First 1
        if ($h) { $hidden = $h.Matches[0].Groups[1].Value }
    }
    if ($err) { "basic: $($case.What) does not build"; $err | Select-Object -First 15; $fails++; continue }
    Push-Location $dir
    $lines = @(Test-Gui $case.What "$dir\$($case.Name).exe" $case.Expected $hidden $inject $trace)
    Pop-Location
    $lines
    if ($lines -match ' FAIL') { $fails++ }
}
Write-Host ("basic: {0} failed" -f $fails) -ForegroundColor $(if ($fails) { 'Red' } else { 'Green' })
exit $fails
