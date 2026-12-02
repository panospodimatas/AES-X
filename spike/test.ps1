# AESVCL spike tests: hello.exe driven by AESW_INJECT scripts, its output checked line by line.
# Run after build.ps1. The clipboard test puts text on the Windows clipboard; the text there before is put back.
$ErrorActionPreference = 'Continue'
$out = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'out'
Set-Location $out
$failed = 0

function Invoke-Case($name, $script, [string[]]$expect)
{
    $env:AESW_INJECT = $script
    $p = Start-Process .\hello.exe -PassThru -RedirectStandardError "$name.err" -RedirectStandardOutput "$name.out"
    $done = $p.WaitForExit(30000)
    if (-not $done) { $p.Kill() }
    Remove-Item Env:AESW_INJECT
    $got = @(Get-Content "$name.out")
    $missing = @($expect | Where-Object { $got -notcontains $_ })
    if ($done -and $missing.Count -eq 0) {
        Write-Host "PASS $name"
    } else {
        Write-Host "FAIL $name (ended: $done)"
        $missing | ForEach-Object { Write-Host "   missing: $_" }
        $script:failed++
    }
}

# the menu bar, form_alert, a form_do dialog, an alert with three buttons, Quit
Invoke-Case 'menus' 'wait:900;menu:7;wait:700;shot:t-alert.png;key:1C0D;wait:500;menu:12;wait:700;shot:t-dialog.png;key:1C0D;wait:500;menu:11;wait:600;key:1C0D;wait:400;menu:15' @(
    'menu_bar: 1', 'alert: 1', 'dialog: exit object 5, text "AESVCL"', 'alert: 2', 'ended')

# menu_popup (the mouse moved onto its third item, then pressed), the Open dialog, the scrap to the clipboard
$saved = Get-Clipboard -Raw -ErrorAction SilentlyContinue
Invoke-Case 'popup-file-scrap' 'wait:900;menu:13;wait:700;movew:60,40;wait:200;movew:60,80;wait:300;press;wait:600;file:win.ini;menu:10;wait:2500;menu:15' @(
    'popup: 1, item 12', 'fsel: button 1 path C:\Windows\*.ini file win.ini', 'ended')
$clip = Get-Clipboard -Raw -ErrorAction SilentlyContinue
if ($clip -eq 'AESVCL scrap test') { Write-Host 'PASS scrap-to-clipboard' } else { Write-Host "FAIL scrap-to-clipboard: [$clip]"; $failed++ }
if ($null -ne $saved) { Set-Clipboard -Value $saved }

if ($failed) { Write-Host "$failed failed"; exit 1 }
Write-Host 'all passed'
