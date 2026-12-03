# rename-gxrt: gxBasic's run time's API from NappBasic's nb_ names to gx_ (the user, 2026-12-03), once, on a tree:
#   nb_x -> gx_x, NB..._ -> GX..._ (NB_GET, NBV_LONG, NBE_CLICK, NBRT_LEAKS), NBVar/NBStr/NBForm... -> GxVar/GxStr/
#   GxForm..., nbbool -> gxbool, nbrt -> gxrt (the folder, gxrt.h, gxrt.inl, libgxrt, the leak message), the run
#   time's nbapp.c... -> gxapp.c..., the program's nbprog.h and nbmain.c -> gxprog.h and gxprog_main.c.
# It changes lang\ (not lang\third_party) and gx\ of the repository it is in, or -Root's: the AES Everywhere session
# ran it on a3; a branch with work of its own runs it too, then merges a3 (the same lines changed the same way).
#   .\rename-gxrt.ps1 [-Root <repository>]
param([string]$Root = '')
$ErrorActionPreference = 'Stop'
if (-not $Root) { $Root = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)) }
$utf8 = New-Object System.Text.UTF8Encoding($false)
# the run time's folder and files
$rt = "$Root\lang\src\nbrt"
if (Test-Path $rt) {
    Push-Location $Root
    git mv lang/src/nbrt lang/src/gxrt
    foreach ($f in Get-ChildItem "$Root\lang\src\gxrt" -File | Where-Object { $_.Name -like 'nb*' }) {
        git mv "lang/src/gxrt/$($f.Name)" "lang/src/gxrt/gx$($f.Name.Substring(2))"
    }
    Pop-Location
}
$rules = @(
    @('libnbrt', 'libgxrt'), @('-lnbrt', '-lgxrt'),
    @('\bnbrt\b', 'gxrt'),
    @('\bnb(app|arr|coll|conv|date|dll|err|file|fmt|loc|obj|rt|str|var)\.(c|h|inl)\b', 'gx$1.$2'),
    @('\bnbprog\.h\b', 'gxprog.h'), @('\bnbmain\.c\b', 'gxprog_main.c'),
    @('\bnb_', 'gx_'), @('(%[a-z])nb_', '${1}gx_'), @('(%[a-z])NB([A-Z][a-z])', '${1}Gx$2'), @('(%[a-z])NB([A-Z]*_)', '${1}GX$2'),
    @('\bNB([A-Z]*_)', 'GX$1'),
    @('\bNB([A-Z][a-z][A-Za-z0-9]*)', 'Gx$1'),
    @('\bnbbool\b', 'gxbool'),
    @('\b_nb([a-z])', '_gx$1'),
    @('\bnb(form|formdef|ctldef|evtdef|class|obj|var|str|arr|array|app|kind|event|coll|date)_([st])\b', 'gx$1_$2'))
$n = 0
foreach ($dir in "$Root\lang", "$Root\gx") {
    foreach ($f in Get-ChildItem $dir -Recurse -File) {
        if ($f.FullName -like "$Root\lang\third_party\*" -or $f.Name -eq 'rename-gxrt.ps1') { continue }
        $bytes = [IO.File]::ReadAllBytes($f.FullName)
        if ($bytes -contains 0) { continue }
        $t = $utf8.GetString($bytes)
        $u = $t
        foreach ($r in $rules) { $u = [regex]::Replace($u, $r[0], $r[1]) }
        if ($u -ne $t) { [IO.File]::WriteAllText($f.FullName, $u, $utf8); $n++ }
    }
}
"rename-gxrt: $n files changed"
