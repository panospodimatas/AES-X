# AESXCL tests: hello.exe (a plain AES program) and form1.exe (an AESXCL form) driven by AESW_INJECT scripts,
# their output checked line by line.
# Run after build.ps1. The clipboard test puts text on the Windows clipboard; the text there before is put back.
#   .\test.ps1 [-Only name,...]          (only those cases)
#   .\test.ps1 -Arch x86|arm64           build.ps1 -Arch's programs (out-ARCH\); arm64's on Windows on ARM
param([string[]]$Only = @(), [ValidateSet('x64', 'x86', 'arm64')][string]$Arch = 'x64')
$ErrorActionPreference = 'Continue'
$out = Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) ($(if ($Arch -eq 'x64') { 'out' } else { "out-$Arch" }))
Set-Location $out
$failed = 0
# (the cases put text and pictures on the clipboard: the text there before is put back at the end)
$userclip = Get-Clipboard -Raw -ErrorAction SilentlyContinue

function Invoke-Case($name, $script, [string[]]$expect, $exe = 'hello.exe', $arg = $null, [string[]]$absent = @())
{
    if ($Only.Count -and $Only -notcontains $name) { return }
    $env:AESW_INJECT = $script
    $env:__COMPAT_LAYER = 'DpiUnaware'      # (the cases' places are a 100 % screen's, whatever this one's scaling is)
    $more = @{}; if ($arg) { $more.ArgumentList = $arg }
    $p = Start-Process ".\$exe" @more -PassThru -RedirectStandardError "$name.err" -RedirectStandardOutput "$name.out"
    $done = $p.WaitForExit(30000)
    if (-not $done) { $p.Kill() }
    Remove-Item Env:AESW_INJECT, Env:__COMPAT_LAYER -ErrorAction SilentlyContinue
    $got = @(Get-Content "$name.out")
    $missing = @($expect | Where-Object { $e = $_; -not ($got | Where-Object { $_ -eq $e -or ($e.StartsWith('~') -and $_.Contains($e.Substring(1))) }) })
    $missing += @($absent | Where-Object { $a = $_; $got | Where-Object { $_.Contains($a) } } | ForEach-Object { "(must not appear) $_" })
    if ($done -and $missing.Count -eq 0) {
        Write-Host "PASS $name"
    } else {
        Write-Host "FAIL $name (ended: $done)"
        $missing | ForEach-Object { Write-Host "   missing: $_" }
        $script:failed++
    }
}

# the menu bar, form_alert, a form_do dialog, an alert with three buttons, Quit
# (form_alert is the system's message box: dlg: presses its button -- 1 the first of one or two, 7 the second of three)
Invoke-Case 'menus' 'wait:900;dlg:1;menu:7;wait:1200;menu:12;wait:700;shot:t-dialog.png;key:1C0D;wait:500;dlg:7;menu:11;wait:1200;menu:15' @(
    'menu_bar: 1', 'alert: 1', 'dialog: exit object 5, text "AESXCL"', 'alert: 2', 'ended')

# menu_popup (Windows's own pop-up menu: its third item picked), the Open dialog, the scrap to the clipboard
$saved = Get-Clipboard -Raw -ErrorAction SilentlyContinue
Invoke-Case 'popup-file-scrap' 'wait:900;pick:2;menu:13;wait:900;file:win.ini;menu:10;wait:2500;menu:15' @(
    'popup: 1, item 12', 'fsel: button 1 path C:\Windows\*.ini file win.ini', 'ended')
# (the clipboard checks only with their cases: -Only without them leaves the clipboard alone)
function Test-Ran($name) { return -not $Only.Count -or $Only -contains $name }
if (Test-Ran 'popup-file-scrap') {
    $clip = Get-Clipboard -Raw -ErrorAction SilentlyContinue
    if ($clip -eq 'AESXCL scrap test') { Write-Host 'PASS scrap-to-clipboard' } else { Write-Host 'FAIL scrap-to-clipboard'; $failed++ }
    if ($null -ne $saved) { Set-Clipboard -Value $saved }
}

# AESXCL (A2): form1.exe, a C form.  Its controls' places (client coordinates) are form1.c's.
# Keys: Tab, typing into edit fields (OnChange), a radio, a check box with its grayed state, Alt+H (a caption's
# shortcut), a check box that disables a group, a modal form (Return: OK), Escape (the cancel button)
Invoke-Case 'form-keys' 'wait:1000;shot:t-form1.png;type:World;key:0F09;type:abc;clickw:36,194;clickw:226,134;wait:200;clickw:226,134;key:2368,8;clickw:226,162;wait:300;clickw:36,170;wait:300;shot:t-form1b.png;clickw:161,302;wait:800;shot:t-form2.png;type:Modal;key:1C0D;wait:500;key:011B' @(
    'enter: Edit1', 'change: Edit1 "World"', 'change: Edit2 3 characters', 'click: RadioButton3 checked 1',
    'click: CheckBox1 state 2', 'click: CheckBox1 state 1', 'click: ButtonHello -> "Hello, World (large, bold)"',
    'click: CheckBox2 -> GroupBox1 enabled 0', 'modal: 1 "Modal"', 'change: Edit1 "Modal"', 'click: ButtonClose',
    'closequery', 'ended: Edit1 "Modal"') 'form1.exe'
# the edit field's keys: End, typing, Ctrl+A, Ctrl+C (the clipboard), Ctrl+V; the form grown: Anchors move the
# Close button with the corner (clicked at its new place)
$saved = Get-Clipboard -Raw -ErrorAction SilentlyContinue
Invoke-Case 'form-edit-anchors' 'wait:1000;key:4F00;type: two;key:1E01,4;key:2E03,4;key:4F00;type: three;key:1E01,4;key:2F16,4;wait:300;grow:100,60;wait:600;shot:t-form1c.png;clickw:479,362' @(
    'change: Edit1 "AESXCL two"', 'change: Edit1 "AESXCL two three"', 'resize: 540 x 390', 'click: ButtonClose',
    'ended: Edit1 "AESXCL two"') 'form1.exe'
$clip2 = Get-Clipboard -Raw -ErrorAction SilentlyContinue

# A3a: lists.exe -- the timer, the list box (a click, the arrows, End), the check list box's box, the drop-down
# list (opened, Down, Return), the editable combo box (typed, Down), the scroll bar (its arrow, its track), the
# memo (Ctrl+End, typed, Return and a character: the VCL counts no empty last line), the pop-up menu on the right button, the main menu (an item, a submenu's item
# as the shell numbers it), the shortcuts (Ctrl+N, F1, Ctrl+Q)
# (the drop-down lists AESXCL draws, as it does everywhere else: Windows's own take no key of the AES)
$env:AESXCL_DRAWN = '1'
Invoke-Case 'lists-menus' 'wait:1300;shot:t-lists.png;clickw:60,22;key:5000;key:5000;key:4F00;clickw:199,22;clickw:450,27;wait:400;key:5000;key:1C0D;wait:300;clickw:400,63;type:Fo;key:5000;clickw:530,100;wait:200;clickw:460,100;wait:200;clickw:100,200;key:4F00,4;type:!;key:1C0D;type:x;pick:0;rclickw:90,60;wait:600;menu:7;wait:200;menu:30;wait:200;key:310E,4;key:3B00;wait:200;key:1011,4' @(
    'timer: tick 3', 'list: index 0 "Kiwi"', 'list: index 2 "Banana"', 'list: index 9 "Lemon"', 'check: 0 1',
    'combo1: 1 "Green"', 'combo2: "Fo" index -1', 'combo2: "One" index 0', 'scroll: 1', 'scroll: 11',
    'memo: 20 lines', 'memo: 21 lines', 'popup: Sort', 'menu: New', 'menu: One', 'menu: About', 'menu: Exit',
    'ended: 10 items, memo 21 lines') 'lists.exe'
# a drop-down list (opened by F4) closed by a press held on its row: that press's release is the list's, not a new
# click on what lies under the row (ComboBox2's button, whose list would take the Down and Return)
Invoke-Case 'combo-press' 'wait:1300;clickw:450,27;wait:300;key:011B;wait:300;key:3E00;wait:300;downw:530,70;wait:300;upw:530,70;wait:500;key:5000;key:1C0D;wait:300;key:1011,4' @(
    'combo1: 1 "Green"', 'combo1: 2 "Blue"', 'ended: 10 items, memo 20 lines') 'lists.exe' $null @('combo2:')
# the editable combo box's Return and Escape: its list dropped (F4, Down), Return only takes the item; closed,
# Return clicks the default button (OK) and Escape the cancel one (Close), as in a TEdit
Invoke-Case 'combo-keys' 'wait:1300;clickw:400,63;key:3E00;wait:400;key:5000;key:1C0D;wait:300;key:1C0D;wait:300;key:011B' @(
    'combo2: "Two" index 1', 'ok: click 1', 'ended: 10 items, memo 20 lines') 'lists.exe' $null @('ok: click 2')
Remove-Item Env:AESXCL_DRAWN
# the same with Windows's own lists: opened by a click, Down, Return; typed, F4, Down; Return in the list takes the item
# only, the next clicks OK
Invoke-Case 'combo-native' 'wait:1300;clickw:450,27;wait:400;nkey:28,0,5000;nkey:0D,0,1C0D;wait:300;nkey:73,0,3E00;wait:300;nkey:28,0,5000;nkey:0D,0,1C0D;wait:300;clickw:400,63;wait:200;ntype:Fo;wait:200;nkey:73,0,3E00;wait:300;nkey:28,0,5000;nkey:28,0,5000;nkey:0D,0,1C0D;wait:300;nkey:0D,0,1C0D;wait:300;nkey:1B,0,011B' @(
    'combo1: 0 "Red"', 'combo1: 1 "Green"', 'combo2: "Two" index 1', 'ok: click 1', 'ended: 10 items, memo 20 lines') 'lists.exe' $null @('ok: click 2')

# The AI view: form1.exe -ai drives the form by names alone (ax_act_json) and describes it (ax_describe); a
# password's text never appears; a disabled group's radio refuses; an unknown control is an error
Invoke-Case 'ai-view' '' @(
    'change: Edit1 "Mentor"', 'click: CheckBox1 state 2', 'click: ButtonHello -> "Hello, Mentor (small, maybe bold)"',
    'act 5: {"ok":false,"error":"no such control"}', '~act 7: {"ok":false,"error":"the control takes nothing now',
    '~"name":"Edit1","class":"TEdit","text":"Mentor"', '~"name":"Edit2","class":"TEdit","textLength":6,"password":true',
    '~"name":"RadioButton1","class":"TRadioButton","caption":"Small","accelerator":"s","checked":true',
    '~"aes":{"object":13,"type":"G_BUTTON"}', 'ended: Edit1 "Mentor"') 'form1.exe' '-ai' @('secret')
# A3b: bars.exe -- the track bar (its channel, Right), the up-down (its halves, Up in its edit field), the progress
# bar (Step), Ctrl+Tab to the second page, the tab control (Right twice), the splitter dragged 60 pixels
Invoke-Case 'bars-tabs' 'wait:1200;clickw:370,56;key:4D00;clickw:250,135;wait:150;clickw:250,148;wait:150;clickw:200,141;key:4800;clickw:330,142;key:0F09,4;wait:300;shot:t-bars2.png;clickw:193,54;key:4D00;key:4D00;downw:161,200;wait:250;movew:191,200;wait:250;movew:221,200;wait:400;upw:221,200;wait:300;close' @(
    'track: 2', 'progress: 10', 'track: 3', 'updown: 1', 'updown: 0', 'progress: 25', 'page: 1 SheetTabs', 'tab: 1',
    'tab: 2', 'splitter: 220', 'ended: track 3, progress 25, updown 1, page 1, tab 2, left 220') 'bars.exe'
# the splitter found by eye (AESBuilder's request, 2026-12-11): the sizing pointer over it, the program's again off it
# (AXTRACE's lines: the pointer itself is not in a screen shot); its grip in t-split.png
$env:AXTRACE = '1'
Invoke-Case 'bars-pointer' 'wait:1200;movew:300,200;wait:300;movew:161,200;wait:400;shot:t-split.png;movew:300,200;wait:400;close' @(
    '~AESXCL: pointer across', "~AESXCL: pointer the program's") 'bars.exe'
# a dialog has no menu bar (AESBuilder's report, 2026-12-11): lists.exe -dialog's modal bsDialog form over the form with
# the main menu -- the form's window has the bar, the dialog's not (AXTRACE's lines: GetMenu), its client size as asked
Invoke-Case 'lists-dialog' 'wait:2200;wshot:t-dialog-menu.png;key:1C0D;wait:400;key:1011,4' @(
    '~AESXCL: form Form1 menu bar yes', '~AESXCL: form Dialog1 menu bar no', 'dialog: 1, client 300x120',
    'ended: 10 items, memo 20 lines') 'lists.exe' '-dialog'
Remove-Item Env:AXTRACE
# A3c: views.exe -- the tree (its button, a row, Right twice, Left twice), the list view (a row, Down, Space on its
# check box, a column's header), the grid (a cell, typed into, Return), the header control (a section, its edge
# dragged 40 pixels)
Invoke-Case 'views' 'wait:1200;clickw:17,21;wait:200;clickw:60,43;key:4D00;key:4D00;key:4B00;key:4B00;clickw:316,88;key:5000;key:3920;clickw:418,20;wait:200;clickw:366,256;type:42;key:1C0D;clickw:150,360;wait:200;downw:107,360;wait:250;movew:127,360;wait:250;movew:147,360;wait:400;upw:147,360;wait:300;close' @(
    'expanded: Documents', 'tree: Letters', 'expanded: Letters', 'tree: a.txt', 'collapsed: Letters',
    'list: index 2 "song.mp3" 111 KB', 'list: index 3 "report.odt" 148 KB', 'check: 3 1', 'column: 1', 'cell: 2,2',
    'set: 2,2 "42"', 'section: 1', 'resize: 0 140',
    'ended: node "Letters", item 3, cell 2,2 "42", section 0 width 140') 'views.exe'
# ... and by the AI view: a node by its path, a node collapsed, a list view's row by its caption, a cell typed into
Invoke-Case 'views-ai' '' @(
    'tree: Holiday', 'collapsed: Pictures', 'tree: Pictures', 'list: index 4 "data.csv" 185 KB', 'set: 2,3 "from the AI"',
    'act 4: {"ok":false,"error":"no such value"}', '~"selected":"Pictures"', '~{"caption":"data.csv","subItems":["185 KB","Table"],"selected":true}',
    '~["3","","from the AI"', '~"class":"TTreeView"') 'views.exe' '-ai'
# B1: code.exe -- TCodeEdit (Scintilla in the AES window): a click into it (its focus), typing, Return (Scintilla's
# own keys), Ctrl+S, F3, Ctrl+G and Ctrl+Q from inside it (the AES's: the menu's shortcuts), the file saved
[IO.File]::WriteAllText("$out\t-code.c", "int x;`nint main(void) { return x; }`n")
Invoke-Case 'code-edit' 'wait:1200;nclickw:200,8;wait:300;ntype:// hi;nkey:0D,0,1C0D;wait:300;nkey:53,4,1F13;wait:400;nkey:72,0,3D00;wait:300;nkey:47,4,2207;wait:300;wshot:t-code.png;nkey:51,4,1011' @(
    'loaded: 3 lines, language 1', 'enter: Code1', 'change: 3 lines', 'status: 1:12 modified', 'change: 4 lines',
    'status: 2:1 modified', 'menu: Save', 'saved: t-code.c', 'find: 1 at 3:9', 'status: 4:1', 'menu: Exit',
    'ai: Code1 text ok', 'ended: 4 lines, 2 changes, modified 0, first line "int x;// hi"') 'code.exe' 't-code.c'
if ((Get-Content "$out\t-code.c" -TotalCount 1) -eq 'int x;// hi') { Write-Host 'PASS code-saved' } else { Write-Host 'FAIL code-saved'; $failed++ }
# B14a: TCodeEdit's colour schemes (View > Next colours, Ctrl+L: each built-in one, then the theme's again) and its font
# (View > Font, Ctrl+T: Courier New 12, then the system's Consolas 10 again), each read back from Scintilla
Invoke-Case 'code-look' 'wait:1200;nkey:4C,4,260C;wait:200;wshot:t-paper.png;nkey:4C,4,260C;wait:200;wshot:t-night.png;nkey:4C,4,260C;wait:200;nkey:4C,4,260C;wait:200;wshot:t-phosphor.png;nkey:4C,4,260C;wait:200;nkey:4C,4,260C;wait:200;nkey:4C,4,260C;wait:200;nkey:54,4,1414;wait:300;wshot:t-font.png;nkey:54,4,1414;wait:200;nkey:51,4,1011' @(
    '~colors: paper ground ffffff keyword 1a3fd0 font Consolas 10', '~colors: night ground 1b1d23 keyword 6aa5e0 font Consolas 10',
    '~colors: atari ground ffffff keyword 000000', '~colors: phosphor ground 050d06 keyword a8ffc4',
    '~colors: amber ground 100a00 keyword ffe0a0', '~colors: high-contrast ground 000000 keyword ffff00',
    '~colors: (theme) ground', '~font: (theme) ground', '~font Courier New 12', '~font Consolas 10', 'menu: Exit') 'code.exe'
# Scintilla's autocompletion list and call tip (AESBuilder's code help): the list at the end of the first line (End; Edit >
# Complete, Ctrl+J), Down twice, Return puts "puts"; the call tip (Ctrl+K) closed by Escape; the list again closed by
# Escape
Invoke-Case 'code-complete' 'wait:1200;nclickw:200,8;wait:300;nkey:23,0,4F00;wait:200;nkey:4A,4,240A;wait:400;wshot:t-complete.png;nkey:28,0,5000;nkey:28,0,5000;wait:200;nkey:0D,0,1C0D;wait:300;nkey:4B,4,250B;wait:400;wshot:t-tip.png;nkey:1B,0,011B;wait:300;nkey:4A,4,240A;wait:300;nkey:1B,0,011B;wait:300;nkey:51,4,1011' @(
    'autoc: shown 1', 'autoc: completed, line "/* a C sample */puts"', 'tip: shown 1', 'autoc: cancelled', 'menu: Exit',
    'ended: 9 lines, 1 changes, modified 1, first line "/* a C sample */puts"') 'code.exe'
# TPaintBox (for AESBuilder's designer): pressed (it takes the focus: TabStop), dragged, let go; Right as OnKeyDown
Invoke-Case 'paint-box' 'wait:1000;downw:60,60;wait:100;movew:100,90;wait:200;movew:140,120;wait:200;upw:140,120;wait:300;key:4D00;wait:200;wshot:t-paint.png;close' @(
    'down: 0 0 40,40 focused 1', 'up: 0 0 120,100 from 40,40', 'key: 4D00 0', 'ended: square 121,100, painted often') 'paint.exe'
# A3d: dates.exe -- the calendar (a day, Right, PgDn), the date picker (Up on the year, the month typed "05"), the
# time picker (Down), the colour box (dropped, Down, Return), Windows's Open, Colour and message dialogs
# (answered by file:, dlg:), Windows's find dialog (filled, Find Next, Cancel: find:), the input query, the action (Ctrl+S while
# disabled does nothing; enabled by its OnUpdate once the box is ticked: Ctrl+S, then its button)
# (the picker AESXCL draws: where its parts are; Windows's own: lang\tests\pascal\gui\natdates)
$env:AESXCL_DRAWN = '1'
Invoke-Case 'dates-dialogs' 'wait:1200;clickw:158,65;key:4D00;key:5100;clickw:275,19;key:4800;key:4D00;type:05;clickw:275,51;key:5000;clickw:330,83;wait:400;key:5000;key:1C0D;wait:300;file:win.ini;clickw:295,121;wait:2500;dlg:1;clickw:375,121;wait:1500;dlg:6;clickw:375,153;wait:1500;clickw:295,153;wait:600;find:1152,needle;find:1;wait:300;find:2;wait:300;clickw:295,185;wait:600;type:Mentor;key:1C0D;wait:400;key:1F13,4;clickw:432,182;wait:400;key:1F13,4;clickw:464,153;wait:300;close' @(
    'calendar: 2026-12-04', 'calendar: 2026-12-05', 'calendar: 2027-01-05', 'picker: 2027-12-03', 'picker: 2027-05-03',
    'time: 13:30:00', 'color: #800000 Maroon', 'open: C:\Windows\win.ini (filter 1)', 'colordlg: 1 #FF0000',
    'message: 6', 'find: needle 1', 'input: 1 "Mentor"', 'action: save 1', 'action: save 2',
    'ended: calendar 2027-01-05, time 13:30, colour Maroon, saves 2') 'dates.exe' $null @('action: save 3')
Remove-Item Env:AESXCL_DRAWN
# A6a: canvas.exe -- a bitmap's pixels by TCanvas's rules (lines, shapes, pen and copy modes, alpha, a gradient, a
# clip, a PNG saved and read, text measured, wrapped and clipped), an image's canvas, a paint box and a draw grid's
# cells painted (Done prints whether they were)
Invoke-Case 'canvas' 'wait:1500;wshot:t-canvas.png;clickw:530,374;wait:500' @(
    'new white: ok', 'outside: ok', 'line last pixel out: ok', 'rectangle: ok', 'pen mode xor: ok', 'dotted: ok',
    'ellipse: ok', 'polygon: ok', 'alpha: ok', 'gradient: ok', 'clip: ok', 'copy mode invert: ok', 'stretch draw: ok',
    'png saved and read: ok', 'text measured: ok', 'text drawn: ok', 'text wrapped: ok', 'text clipped: ok',
    'image picture: ok', 'painted: yes; cells: yes, fixed yes, selected yes', 'ended') 'canvas.exe' $null @('FAIL')
# A6b: fonts.exe -- a form's Font its controls take, labels, a button, a check box, a group box in fonts of their own
# (sizes measured in them), colours, an edit's TextHint and Alignment, a label's WordWrap, the members read back,
# and hints: the mouse resting on the button, then on the memo, shows their tool tips
Invoke-Case 'fonts' 'wait:1200;wshot:t-fonts.png;movew:80,120;wait:1400;movew:300,250;wait:1400;clickw:300,335;wait:300;clickw:460,336;wait:400' @(
    'label sized by its font: ok', 'parent font: ok', 'own font: ok', 'own colour: ok', "group's font to its label: ok", 'word wrap: ok', 'check box font: ok', 'form colour: ok',
    'member Color: ok', 'member Font: ok', 'member TextHint, Alignment: ok', 'member Hint: ok', 'member Font.Style: ok',
    'tip: Button1 "A button in a font of its own|its long hint"', "tip: Memo1 ""The memo's hint""", 'deep: clicked', 'ended') 'fonts.exe' $null @('FAIL')
# A6d: lang.exe -- a pack folder as GemX's apps keep theirs (strings.msg, po\el.po, po\de.po), the system's language
# from LANG (el_GR: the el pack), a fuzzy and a wrong format not used, a .xfm form in Greek as it loads, then German,
# English and the system's again while it runs (its words, a list's items with its index, OnLanguageChange's)
Invoke-Case 'lang' 'wait:400;wshot:t-lang-el.png;wait:700;wshot:t-lang-de.png;wait:2400' @(
    'system language: ok', 'pack read: ok', 'words: ok', 'fuzzy not used: ok', 'formats: ok', 'added: ok', 'el: form: ok',
    'el: items: ok', 'de: form: ok', 'de: items, index kept: ok', 'de: in code: ok', 'de: words: ok', 'en: form: ok',
    'en: in code: ok', 'en: own words: ok', 'system again: ok', 'ended') 'lang.exe' $null @('FAIL')
# A13 V6: print.exe -- two pages and the form's picture into a PDF, a job thrown away, AESXCL's own print dialog, Return
# its OK
Invoke-Case 'print' 'wait:3000;wshot:t-print.png;key:1C0D;wait:600' @(
    "printers: ok", "setup: ok", "job: ok", "page 1: ok", "page 2: ok", "form's image: ok",
    "job's end: ok", "file: ok", "thrown away: ok", "canvas: ok", "canvas's page: ok", "dialog: 1 PDF file, pages 2 2-5, copies 3, orientation 2, paper 9, 2970x2100", "ended") 'print.exe' $null @('FAIL')
# order.exe -- letters typed at the same moment as a menu's item, its shortcut and the closer: all of them in the edit
# when Save's and the form's close handler run; an item chosen before letters runs before them
Invoke-Case 'order' 'wait:900;menu:6;&type:ab;wait:300;type:c;&menu:6;wait:300;type:d;&key:1F13,4;wait:300;type:ef;&close' @(
    'save: ""', 'save: "abc"', 'save: "abcd"', 'close: "abcdef"', 'ended') 'order.exe' $null @('save: "ab"')
# A3e: tools.exe -- the tool bar (a button; Bold, a check button, down and up; Center of a group of three),
# speed buttons in a group, the bitmap buttons (OK by a click and by Return as the default; Close closes)
Invoke-Case 'tools' 'wait:1200;clickw:13,14;clickw:90,14;wait:150;clickw:90,14;wait:150;clickw:167,14;wait:150;clickw:60,73;wait:150;clickw:150,73;wait:150;clickw:60,114;wait:150;key:1C0D;wait:200;clickw:150,114;wait:300' @(
    'tool: New', 'tool: Bold down 1', 'tool: Bold down 0', 'align: Center 1', 'speed: Speed 1', 'speed: Two 1',
    'bitbtn: OK', 'ended: bold 0, left 0, center 1, speed 0 1, image 64x48') 'tools.exe'
# the descriptors: every component of NappBuilder's table made by its class name, every member set, read back
# and called by name (desc.c prints the coverage; kept: nothing shows it yet, A6)
Invoke-Case 'descriptors' 'wait:2500;wshot:t-desc.png;close' @(
    '~total: 66 components (0 not made), 716 members:', '~missing 0, bad 0, readonly 0, differs 0',
    '~TRadioGroup            TRadioGroup    11 members: ok 11', '~TSelectDirectoryDialog TSelectDirectoryDialog  5 members: ok 4',
    'indexed: set ok, bad index ok') 'desc.exe'
# A3r: GEM resources as forms (testdata\rsc: CF-Lib's, WinDom's and FlyDials' demos as GemX carries them, ORCS's
# fo_al from rscview), named by the editor's names file: a C header, ORCS's .RSO, none
$rsc = '..\testdata\rsc'
Invoke-Case 'rsc-list' '' @('rsc: 8 trees, names from cfdemo.h', 'tree 0 MENUTREE menu', 'tree 2 OBJDIAL dialog',
    'tree 7 PDLGICON dialog') 'rsc.exe' @("$rsc\cfdemo.rsc", '-list')
Invoke-Case 'rsc-rso' '' @('rsc: 3 trees, names from fo_al.rso', 'tree 0 F_ALERT dialog', 'tree 2 ICONS2 dialog') 'rsc.exe' @("$rsc\fo_al.rsc", '-list')
Invoke-Case 'rsc-windom' '' @('rsc: 22 trees, names from wddemo.h', 'tree 0 MENU1 menu', 'tree 8 CONFIGURE dialog') 'rsc.exe' @("$rsc\wddemo.rsc", '-list')
Invoke-Case 'rsc-noname' '' @('rsc: 2 trees, names from (none)', 'tree 0 - dialog') 'rsc.exe' @("$rsc\flytest.rsc", '-list')
# a dialog run by the editor's names (the AI view's acts), its menu tree its menu bar; how it closed
Invoke-Case 'rsc-dialog' 'wait:1500;wshot:t-rsc.png' @('click CHECKBUT (obj 7)', 'click RADIO2 (obj 5)', 'click EXITBUT (obj 8)',
    'closed: modal result 108, exit object 8 EXITBUT', 'state RADIO1 checked 0', 'state RADIO2 checked 1', 'state CHECKBUT checked 1',
    'state EDIT1 text "Hello" max 8', '~"name":"CHECKBUT","class":"TCheckBox"', '~"rscObject":7') 'rsc.exe' @("$rsc\cfdemo.rsc", 'OBJDIAL',
    '-menu', 'MENUTREE', '-ai', '-act', 'CHECKBUT:click', '-act', 'RADIO2:click', '-act', 'EDIT1:set_text:Hello', '-act', 'EXITBUT:click')
# the binary names files, made here as their editors write them (ORCS's readers' layouts): .HRD, .DEF, .DFN
function Get-Bytes8([string]$s) { $b = [byte[]]::new(8); $a = [Text.Encoding]::ASCII.GetBytes($s); [Array]::Copy($a, $b, [Math]::Min(8, $a.Length)); $b }
$names = @(@(0, -1, 2, 'MENUTREE'), @(1, -1, 3, 'ABOUT'), @(2, -1, 3, 'OBJDIAL'), @(2, 4, 0, 'RADIO1'), @(2, 5, 0, 'RADIO2'),
           @(2, 7, 0, 'CHECKBUT'), @(2, 8, 0, 'EXITBUT'), @(2, 14, 0, 'EDIT1'))
foreach ($fmt in 'hrd', 'def', 'dfn') {
    $dir = Join-Path $out "rscnames\$fmt"
    New-Item -ItemType Directory -Force $dir | Out-Null
    Copy-Item "$rsc\cfdemo.rsc" "$dir\names.rsc" -Force
    $ms = [IO.MemoryStream]::new()
    if ($fmt -eq 'hrd') {
        $ms.Write([byte[]](0, 1, 0, 1, 0, 1, 0, 0), 0, 8)
        foreach ($n in $names) {
            $kind = if ($n[1] -ge 0) { 5 } elseif ($n[2] -eq 2) { 1 } else { 0 }
            $ob = [Math]::Max($n[1], 0)
            $ms.Write([byte[]]($kind, 0, 0, $n[0], 0, $ob), 0, 6); $a = [Text.Encoding]::ASCII.GetBytes($n[3] + "`0"); $ms.Write($a, 0, $a.Length)
        }
        $ms.Write([byte[]](6, 0, 0, 0, 0, 0, 0), 0, 7)
    } else {
        foreach ($n in $names) {
            $tree = $n[1] -lt 0
            if ($fmt -eq 'def') { $r = [byte[]](0, $names.Count, 0, 0, $(if ($tree) { 0 } else { $n[0] }), $(if ($tree) { $n[0] } else { $n[1] }), $(if ($tree) { 0 } else { 1 }), $(if ($tree) { $n[2] } else { 0 })) }
            else { $r = [byte[]]($names.Count, 0, $(if ($tree) { $n[0] } else { $n[1] }), $(if ($tree) { 0 } else { $n[0] }), $(if ($tree) { $n[2] } else { 0 }), $(if ($tree) { 0 } else { 1 })) }
            $ms.Write($r, 0, $r.Length); $ms.Write((Get-Bytes8 $n[3]), 0, 8)
        }
    }
    [IO.File]::WriteAllBytes("$dir\names.$fmt", $ms.ToArray())
    Invoke-Case "rsc-$fmt" '' @("rsc: 8 trees, names from names.$fmt", 'tree 2 OBJDIAL dialog', 'click CHECKBUT (obj 7)',
        'closed: modal result 108, exit object 8 EXITBUT') 'rsc.exe' @("rscnames\$fmt\names.rsc", '-list', 'OBJDIAL', '-act', 'CHECKBUT:click', '-act', 'EXITBUT:click')
}
# A4: a C++Builder project (demo\cpp: Project1.cpp, Unit1.cpp/.h/.dfm) -- its form file loaded, its fields and
# handlers bound by name, a component made in code, closures, String, TStrings, the close event
Invoke-Case 'cpp-form' 'wait:1500;clickw:300,23;wait:300;clickw:40,56;wait:200;clickw:300,23;wait:300;clickw:380,320;wait:200;wshot:t-cpp.png;clickw:470,320' @(
    'bitmap: 0000FF FFFFFF FF0000 000000', 'clipboard picture: 1 20x20 FF0000', 'clipboard text: "C++ clipboard" 1 0', 'language changed: de', 'word: TXT_NO_SUCH_WORD', 'created: 28 components, list 4, combo "Hello", memo "Greetings appear here."', 'indexed: Cells "x" ItemText "new" Keys "First" Values "Grace"', 'greeted: Hello, World! x1 (from Button1)',
    'upper case: 1', 'greeted: HELLO, WORLD! x1 (from Button1)', 'cleared: 0 lines', 'closed: 2 greetings, memo 0 lines, repeat Once') 'cppdemo.exe'
# A5a: a grid layout (a .nform's): natural sizes, margins, the expanding column and row, alignments, a nested
# layout and a framed group, at the natural size and grown
Invoke-Case 'layout' 'wait:1200;wshot:t-layout.png;close' @(
    'natural: client 241x177', '  Name 71,10 160x23', '  Buttons 95,142 136x25', 'grown: client 341x217',
    '  Name 71,10 260x23', '  Group 71,68 260x106', '  Large 10,70 53x20', '  Buttons 195,182 136x25',
    'margins: ok', 'columns: ok', 'expanding column: ok', 'expanding row: ok', 'buttons on the right: ok',
    'nested row: ok', 'group: ok') 'layout.exe'
if (Test-Ran 'form-edit-anchors') {
    if ($clip2 -eq 'AESXCL two') { Write-Host 'PASS edit-to-clipboard' } else { Write-Host 'FAIL edit-to-clipboard'; $failed++ }
}
if ((Test-Ran 'popup-file-scrap') -or (Test-Ran 'form-edit-anchors')) {
    if ($null -ne $saved) { Set-Clipboard -Value $saved }
    if ($null -ne $userclip) { Set-Clipboard -Value $userclip }
}
if ($failed) { Write-Host "$failed failed"; exit 1 }
Write-Host 'all passed'
