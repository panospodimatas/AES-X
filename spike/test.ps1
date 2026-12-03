# AESXCL tests: hello.exe (a plain AES program) and form1.exe (an AESXCL form) driven by AESW_INJECT scripts,
# their output checked line by line.
# Run after build.ps1. The clipboard test puts text on the Windows clipboard; the text there before is put back.
$ErrorActionPreference = 'Continue'
$out = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'out'
Set-Location $out
$failed = 0

function Invoke-Case($name, $script, [string[]]$expect, $exe = 'hello.exe')
{
    $env:AESW_INJECT = $script
    $p = Start-Process ".\$exe" -PassThru -RedirectStandardError "$name.err" -RedirectStandardOutput "$name.out"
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
    'menu_bar: 1', 'alert: 1', 'dialog: exit object 5, text "AESXCL"', 'alert: 2', 'ended')

# menu_popup (the mouse moved onto its third item, then pressed), the Open dialog, the scrap to the clipboard
$saved = Get-Clipboard -Raw -ErrorAction SilentlyContinue
Invoke-Case 'popup-file-scrap' 'wait:900;menu:13;wait:700;movew:60,40;wait:200;movew:60,80;wait:300;press;wait:600;file:win.ini;menu:10;wait:2500;menu:15' @(
    'popup: 1, item 12', 'fsel: button 1 path C:\Windows\*.ini file win.ini', 'ended')
$clip = Get-Clipboard -Raw -ErrorAction SilentlyContinue
if ($clip -eq 'AESXCL scrap test') { Write-Host 'PASS scrap-to-clipboard' } else { Write-Host "FAIL scrap-to-clipboard: [$clip]"; $failed++ }
if ($null -ne $saved) { Set-Clipboard -Value $saved }

# AESXCL (A2): form1.exe, a C form.  Its controls' places (client coordinates) are form1.c's.
# Keys: Tab, typing into edit fields (OnChange), a radio, a check box with its grayed state, Alt+H (a caption's
# shortcut), a check box that disables a group, a modal form (Return: OK), Escape (the cancel button)
Invoke-Case 'form-keys' 'wait:1000;shot:t-form1.png;type:World;key:0F09;type:abc;clickw:36,194;clickw:226,134;wait:200;clickw:226,134;key:2368,8;clickw:226,162;wait:300;clickw:36,170;wait:300;shot:t-form1b.png;clickw:161,302;wait:800;shot:t-form2.png;type:Modal;key:1C0D;wait:500;key:011B' @(
    'enter: Edit1', 'change: Edit1 "World"', 'change: Edit2 3 characters', 'click: RadioButton3 checked 1',
    'click: CheckBox1 state 1', 'click: CheckBox1 state 2', 'click: ButtonHello -> "Hello, World (large, maybe bold)"',
    'click: CheckBox2 -> GroupBox1 enabled 0', 'modal: 1 "Modal"', 'change: Edit1 "Modal"', 'click: ButtonClose',
    'closequery', 'ended: Edit1 "Modal"') 'form1.exe'
# the edit field's keys: End, typing, Ctrl+A, Ctrl+C (the clipboard), Ctrl+V; the form grown: Anchors move the
# Close button with the corner (clicked at its new place)
$saved = Get-Clipboard -Raw -ErrorAction SilentlyContinue
Invoke-Case 'form-edit-anchors' 'wait:1000;key:4F00;type: two;key:1E01,4;key:2E03,4;key:4F00;type: three;key:1E01,4;key:2F16,4;wait:300;grow:100,60;wait:600;shot:t-form1c.png;clickw:479,362' @(
    'change: Edit1 "AESXCL two"', 'change: Edit1 "AESXCL two three"', 'resize: 540 x 390', 'click: ButtonClose',
    'ended: Edit1 "AESXCL two"') 'form1.exe'
$clip = Get-Clipboard -Raw -ErrorAction SilentlyContinue
if ($clip -eq 'AESXCL two') { Write-Host 'PASS edit-to-clipboard' } else { Write-Host "FAIL edit-to-clipboard: [$clip]"; $failed++ }
if ($null -ne $saved) { Set-Clipboard -Value $saved }
if ($failed) { Write-Host "$failed failed"; exit 1 }
Write-Host 'all passed'
