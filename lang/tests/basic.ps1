<#
  gxBasic's tests (Windows x64; lang\build.ps1 first):
   1. Every tests\basic\<name>.bas with a <name>.out: gxbasic, clang with libgxrt, run; its output must be the
      .out. A line "' modules: a.bas b.cls" adds modules; "' locale: el-GR" runs it in that locale (else en-US);
      "' only: linux" (or web, gemx) leaves it out here.
   2. Every tests\basic\errors\<name>.bas: "' error: <line>: <text>" must not compile, gxbasic saying so at that
      line; "' runtime: <text>" must stop with that error (exit 1); "' stderr: <text>" print it to stderr (exit 0);
      (A13) "' warning: <line>: <text>" lines must compile, gxbasic warning so at each line (its C not built: a
      form's needs gx\'s libraries). "' modules: a.frm" adds modules, from errors\ (a form's .xfm beside it).
  Programs with forms: gx\basic.ps1 (gxBasic's forms on AESXCL).
    .\basic.ps1 [-Only name,...]
#>
param(
    [string]$Llvm = 'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64',
    [string[]]$Only = @()
)
$ErrorActionPreference = 'Continue'
$Root = Split-Path -Parent $PSScriptRoot
$repo = Split-Path -Parent $Root
$out = "$repo\spike\out\lang"
$work = "$out\tests\basic"
$gxbasic = "$out\bin\gxbasic.exe"
$cc = "$Llvm\bin\x86_64-w64-mingw32-clang.exe"
if (-not (Test-Path $gxbasic) -or -not (Test-Path "$out\lib\libgxrt.a")) { Write-Host 'basic: lang\build.ps1 first' -ForegroundColor Red; exit 1 }
New-Item -ItemType Directory -Force $work | Out-Null
$env:GXRT_LEAKS = '1'                     # (what a program leaves unreleased: on stderr)

function Invoke-Native([string] $exe, [string[]] $toolArgs) {
    $text = & $exe @toolArgs 2>&1 | ForEach-Object { "$_" }
    return [pscustomobject]@{ Code = $LASTEXITCODE; Text = @($text) }
}
function Get-Lines([string[]] $text) { return @($text | ForEach-Object { $_ -split "`n" } | ForEach-Object { $_.TrimEnd() }) }
function Get-Skip([string[]] $files) {
    $text = ($files | ForEach-Object { Get-Content -Raw -Encoding UTF8 $_ }) -join "`n"
    if ($text -match "(?m)^' only: (windows|linux|web|gemx)" -and $Matches[1] -ne 'windows') { return "$($Matches[1]) only" }
    return $null
}

# gxbasic, then clang: $null when it built, else the messages
function Build-Basic([string] $name, [string[]] $sources) {
    $dir = "$work\$name"
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    New-Item -ItemType Directory -Force $dir | Out-Null
    $r = Invoke-Native $gxbasic (@('-o', $dir) + $sources)
    if ($r.Code -ne 0) { return $r.Text }
    $c = @(Get-ChildItem "$dir\*.c" | ForEach-Object FullName)
    $r = Invoke-Native $cc (@('-std=gnu11', '-O1', '-fno-strict-aliasing', "-I$Root\src", '-o', "$dir\$name.exe") + $c + @("-L$out\lib", '-lgxrt'))
    if ($r.Code -ne 0) { return @('clang:') + $r.Text }
    return $null
}

function Test-Wanted([string] $name) { return -not $Only.Count -or $Only -contains $name }

$fails = 0
foreach ($bas in Get-ChildItem "$Root\tests\basic\*.bas") {
    $expected = [System.IO.Path]::ChangeExtension($bas.FullName, '.out')
    $name = $bas.BaseName
    if (-not (Test-Path $expected) -or -not (Test-Wanted $name)) { continue }
    $sources = @($bas.FullName)
    $m = Select-String -Path $bas.FullName -Pattern "^' modules: (.*)$" | Select-Object -First 1
    if ($m) { $sources += @($m.Matches[0].Groups[1].Value -split '\s+' | Where-Object { $_ } | ForEach-Object { "$Root\tests\basic\$_" }) }
    $skip = Get-Skip $sources
    if ($skip) { "basic: $name ($skip)"; continue }
    $err = Build-Basic $name $sources
    if ($err) { "basic: $name does not build"; $err | Select-Object -First 10; $fails++; continue }
    $loc = Select-String -Path $bas.FullName -Pattern "^' locale: (\S+)" | Select-Object -First 1
    $env:GXRT_LOCALE = if ($loc) { $loc.Matches[0].Groups[1].Value } else { 'en-US' }
    $r = Invoke-Native "$work\$name\$name.exe" @()
    $got = @(Get-Lines $r.Text)
    $want = Get-Lines (Get-Content -Encoding UTF8 $expected)
    if ($r.Code -ne 0 -or ($got -join "`n") -ne ($want -join "`n")) {
        "basic: $name FAIL (exit $($r.Code))"
        Compare-Object $want $got | Select-Object -First 10 | ForEach-Object { "  $($_.SideIndicator) $($_.InputObject)" }
        $fails++
    }
    else { "basic: $name" }
}

$env:GXRT_LOCALE = 'en-US'
foreach ($bas in Get-ChildItem "$Root\tests\basic\errors\*.bas") {
    $name = $bas.BaseName
    if (-not (Test-Wanted $name)) { continue }
    $first = (Get-Content -Encoding UTF8 $bas.FullName -TotalCount 1)
    $mods = @(Select-String -Path $bas.FullName -Pattern "^' modules: (.*)$" | Select-Object -First 1 | ForEach-Object {
        $_.Matches[0].Groups[1].Value -split '\s+' | Where-Object { $_ } | ForEach-Object { "$Root\tests\basic\errors\$_" } })
    if ($first -match "^' warning: ") {
        $warns = @(Get-Content -Encoding UTF8 $bas.FullName | Where-Object { $_ -match "^' warning: (\d+): (.*)$" })
        $wdir = "$work\warn-$name"
        New-Item -ItemType Directory -Force $wdir | Out-Null
        $r = Invoke-Native $gxbasic (@('-o', $wdir, $bas.FullName) + $mods)
        $missing = @($warns | Where-Object { $_ -match "^' warning: (\d+): (.*)$" | Out-Null; $l = $Matches[1]; $t = $Matches[2]
            -not ($r.Text | Where-Object { $_ -match ":${l}:\d+: warning: " -and $_.Contains($t) }) })
        $extra = @($r.Text | Where-Object { $_ -match ': warning: ' }).Count - $warns.Count
        if ($r.Code -ne 0 -or $missing.Count -or $extra -ne 0) { "basic: errors\$name FAIL"; $missing | ForEach-Object { "  missing $_" }; $r.Text | Select-Object -First 8; $fails++ }
        else { "basic: errors\$name" }
    }
    elseif ($first -match "^' error: (\d+): (.*)$") {
        $line = $Matches[1]; $text = $Matches[2]
        $r = Invoke-Native $gxbasic (@('-o', $env:TEMP, $bas.FullName) + $mods)
        $hit = $r.Text | Where-Object { $_ -match ":${line}:\d+: error: " -and $_.Contains($text) }
        if ($r.Code -eq 0 -or -not $hit) { "basic: errors\$name FAIL"; $r.Text | Select-Object -First 5; $fails++ }
        else { "basic: errors\$name" }
    }
    elseif ($first -match "^' (runtime|stderr): (.*)$") {
        $kind = $Matches[1]; $text = $Matches[2]
        $skip = Get-Skip @($bas.FullName)
        if ($skip) { "basic: errors\$name ($skip)"; continue }
        $err = Build-Basic "err-$name" @($bas.FullName)
        if ($err) { "basic: errors\$name does not build"; $err | Select-Object -First 10; $fails++; continue }
        $r = Invoke-Native "$work\err-$name\err-$name.exe" @()
        $code = if ($kind -eq 'runtime') { 1 } else { 0 }
        if ($r.Code -ne $code -or -not ($r.Text | Where-Object { $_.Contains($text) })) {
            "basic: errors\$name FAIL (exit $($r.Code))"; $r.Text | Select-Object -First 5; $fails++
        }
        else { "basic: errors\$name" }
    }
    else { "basic: errors\$name has no ' error/runtime/stderr line"; $fails++ }
}
Write-Host ("basic: {0} failed" -f $fails) -ForegroundColor $(if ($fails) { 'Red' } else { 'Green' })
exit $fails
