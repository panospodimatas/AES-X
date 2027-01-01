# test.py - AESXCL on Linux (A8 L3): its demos and the spike's hello in the VM, on Xvfb, played by AESW_INJECT
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\test.py [-only NAME,...] [-nobuild | -cross TARGET] [-desktop]
#
# linux\build.py first (the sources sent, everything built: -nobuild skips it; -cross TARGET, L7: linux\cross.py's
# programs for TARGET instead, built on Windows with the SDK's libaesxcl.so, sent as they are, their output and
# pictures to AXL_CROSS\TARGET\test).  Then on one Xvfb in the VM (no window
# manager), each case its program in out/demos with AXTRACE=1 and GEMTRACE=1 and its script as AESW_INJECT (the X11
# shell plays it, linux\aes_x11.c: test.ps1's steps, dlg:N and file:NAME answering the AES's own boxes as GemX's gate
# ax0 does), until it ends or its time; then every expected line must be among its output's lines (~TEXT: a line
# holding TEXT), none of the absent ones, no step unknown ("AESX11: step ...: not here").
# The cases are gate ax0's -- GemX's tests\qemu\ax0cases.py (AXL_GEMX's): spike\test.ps1 as GemX's own AES answers it,
# read, not changed -- and test.ps1's two of hello's (menus, popup-file-scrap) that ax0 has not.  Their output goes to
# AXL_TOP\out\test\NAME.out, their pictures (shot:, wshot:) to AXL_TOP\out\test\.  And L4's: the desktop's look
# (look-xsettings, look-kde).  L5's: Notepad (GemX's, out/apps) and a folder chosen, by GemX's file selector; with
# -desktop, the desktop portal's file chooser on the VM's own desktop (portal-open, portal-notepad, portal-folder).
import glob, io, os, re, shlex, sys, tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402

OUT = os.path.join(build.TOP, 'out', 'test')
DISPLAY = ':9'
DEMOS = '~/axl/out/demos'
# (A12) the emulated RISC-V machines (QEMU's TCG, no acceleration) run the programs some times slower than the
# others: the scripts' waits (wait:MS) and the cases' times made SLOW times as long; AXL_SLOW=N says so for any VM
SLOW = int(os.environ.get('AXL_SLOW', '0')) or 1
RUNENV = ''         # (-cross freebsd-x32, -arm32, -arm64, netbsd-x32, -arm32, -arm64: the sysroot's libraries, send_cross's)
STDBUF = 'B=$(command -v stdbuf || command -v gstdbuf); '  # (-cross netbsd-x32, -arm32: none, coreutils' gstdbuf
                    # preloads its 64-bit libstdbuf.so, which NetBSD's 32-bit loader refuses: the output as it is)

# ax0's programs as this build names them (linux\build.sh: out/demos/ax*)
EXES = {'FORM1.PRG': 'axform1', 'LISTS.PRG': 'axlists', 'BARS.PRG': 'axbars', 'VIEWS.PRG': 'axviews',
        'PAINT.PRG': 'axpaint', 'DATES.PRG': 'axdates', 'CANVAS.PRG': 'axcanvas', 'FONTS.PRG': 'axfonts',
        'LANG.PRG': 'axlang', 'TOOLS.PRG': 'axtools', 'DESC.PRG': 'axdesc', 'RSC.PRG': 'axrsc',
        'CPPDEMO.PRG': 'axcppdemo', 'LAYOUT.PRG': 'axlayout'}

# test.ps1's hello cases (hello.c: spike's, in out/bin): menu_popup's third item, the file selector (its name given),
# the scrap written -- here SCRAP.TXT in the scrap folder, the clipboard's (aes_x11.c)
HELLO = [
    {'name': 'menus', 'exe': '../bin/hello', 'arg': [],
     'script': 'wait:900;dlg:1;menu:7;wait:1200;menu:12;wait:700;shot:t-dialog.png;key:1C0D;wait:500;dlg:7;menu:11;'
               'wait:1200;menu:15',
     'expect': ['menu_bar: 1', 'alert: 1', 'dialog: exit object 5, text "AESXCL"', 'alert: 2', 'ended'], 'absent': []},
    {'name': 'popup-file-scrap', 'exe': '../bin/hello', 'arg': [],
     'script': 'wait:900;pick:2;menu:13;wait:900;file:win.ini;menu:10;wait:2500;menu:15',
     'expect': ['popup: 1, item 12', '~fsel: button 1 path ', '~ file win.ini', 'ended',
                'AESX11: scrap file "AESXCL scrap test"'], 'absent': []},
]

# L4: the desktop's look (look_x11.c) -- XSettings's theme (xsettingsd's, on the Xvfb) dark at the start, then light
# while the program runs (the shell watches it: AP_THEME, AESXCL draws its forms anew); KDE's kdeglobals (Breeze Dark,
# an accent of its own) with XDG_CURRENT_DESKTOP=KDE
XS = "printf 'Net/ThemeName \"%s\"\\nGtk/FontName \"Cantarell 11\"\\n' > /tmp/axl-xs.conf"
KDEGLOBALS = ('[Colors:Button]\nBackgroundNormal=41,44,48\nForegroundNormal=252,252,252\n[Colors:Header]\n'
              'BackgroundNormal=46,51,56\n[Colors:Selection]\nBackgroundNormal=61,174,233\nForegroundNormal=252,252,252\n'
              '[Colors:View]\nBackgroundNormal=20,22,24\nForegroundNormal=252,252,252\n[Colors:Window]\n'
              'BackgroundNormal=32,35,38\nForegroundInactive=161,169,177\nForegroundNormal=252,252,252\n[General]\n'
              'AccentColor=233,100,61\nColorScheme=BreezeDark\nfont=Noto Sans,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1\n')
# (2026-12-11, AESBuilder's report) a dialog has no menu bar: lists -dialog's modal bsDialog form over the form with the
# main menu -- the form's window has the bar, the dialog's not (the shell's line), its client size as asked
DIALOG = [{'name': 'lists-dialog', 'exe': 'axlists', 'arg': ['-dialog'], 'absent': [],
           'script': 'wait:2200;wshot:t-dialog-menu.png;key:1C0D;wait:400;key:1011,4',
           'expect': ['~"AESXCL: lists, menus, a memo" menu bar yes', '~"About" menu bar no', 'dialog: 1, client 300x120',
                      'ended: 10 items, memo 20 lines']}]
LOOK = [
    {'name': 'look-xsettings', 'exe': 'CPPDEMO.PRG', 'arg': [], 'needs': 'xsettingsd',
     'pre': (XS % 'Adwaita-dark') + '; xsettingsd -c /tmp/axl-xs.conf >/dev/null 2>&1 & XS=$!; sleep 2; '
            '(sleep 3; ' + (XS % 'Adwaita') + '; kill -HUP $XS) & ',
     'post': 'kill $XS',
     'script': 'wait:1500;wshot:t-look-1.png;mshot:t-look-m1.png;pick:0;mbar:0;wait:2500;wshot:t-look-2.png;'
               'mshot:t-look-m2.png;pick:0;mbar:0;wait:300;close',
     'expect': ['AESX11: look adwaita-dark accent #3584e4 font 11 pt (xsettings:Adwaita-dark;Cantarell 11)',
                'AESX11: theme adwaita-light', 'AESXCL: theme adwaita-light', 'AESXCL: ended'], 'absent': []},
    {'name': 'look-kde', 'exe': 'CPPDEMO.PRG', 'arg': [],
     'pre': 'mkdir -p /tmp/axl-kde && printf %%s %s > /tmp/axl-kde/kdeglobals; ' % shlex.quote(KDEGLOBALS),
     'env': 'XDG_CONFIG_HOME=/tmp/axl-kde XDG_CURRENT_DESKTOP=KDE',
     'script': 'wait:1500;wshot:t-kde-1.png;mshot:t-kde-m1.png;pick:0;mbar:0;wait:300;close',
     'expect': ['~AESX11: look breeze-dark accent #e9643d font 10 pt (kdeglobals:BreezeDark;', 'AESXCL: ended'],
     'absent': []},
]

# L5: GemX's Notepad (out/apps/Notepad.gbx) -- typed into, saved (Ctrl+S), a file opened (Ctrl+O), ended (Ctrl+Q) --
# and a folder chosen (the web's axfolder), by GemX's file selector (no desktop: the portal's not asked)
NP = '../apps/Notepad.gbx/Notepad'
APPS = [
    {'name': 'notepad', 'exe': NP, 'arg': [],
     'pre': 'rm -rf /tmp/axl-np && mkdir -p /tmp/axl-np && cp ~/axl/out/apps/Notepad.gbx/lang/strings.msg /tmp/axl-np/; ',
     'env': 'HOME=/tmp/axl-np',
     'script': 'wait:2000;clickw:200,100;type:GemX linux;key:1C0D;type:line two;wait:300;file:web.txt;key:1F13,4;'
               'wait:1500;file:strings.msg;key:180F,4;wait:1500;wshot:t-notepad.png;key:1011,4',
     'expect': ['~NOTEPAD: ready', 'AESXCL: dialog NotepadForm.SaveDialog save', 'NOTEPAD: saved /tmp/axl-np/web.txt, 19 bytes',
                '~NOTEPAD: opened /tmp/axl-np/strings.msg, ', 'NOTEPAD: ended'], 'absent': []},
    {'name': 'folder', 'exe': 'axfolder', 'arg': [],
     'pre': 'rm -rf pick && mkdir pick && touch pick/a.txt; ',
     'script': 'wait:1500;file:pick;clickw:60,74;wait:1500;close',
     'expect': ['AESXCL: dialog Form1.FolderDialog1 folder', 'folder: /home/gate/axdemos/pick', 'folder: 1 files: a.txt',
                'folder: wrote NOTE.TXT'], 'absent': []},
    # (A13 V6) demo\print.c: a PDF of its pages, AESXCL's own print dialog, Return its OK
    {'name': 'print', 'exe': 'axprint', 'arg': [], 'script': 'wait:3000;wshot:t-print.png;key:1C0D;wait:1000',
     'expect': ['printers: ok', 'setup: ok', 'job: ok', 'page 1: ok', 'page 2: ok', "form's image: ok",
                "job's end: ok", 'file: ok', 'thrown away: ok', 'canvas: ok', "canvas's page: ok", 'dialog: 1 PDF file, pages 2 2-5, copies 3, orientation 2, paper 9, 2970x2100', 'ended'], 'absent': ['FAIL']},
    # demo\order.c (test.ps1's): letters at the same moment as a menu's item, its shortcut, the closer
    {'name': 'order', 'exe': 'axorder', 'arg': [],
     'script': 'wait:900;menu:6;&type:ab;wait:300;type:c;&menu:6;wait:300;type:d;&key:1F13,4;wait:300;type:ef;&close',
     'expect': ['save: ""', 'save: "abc"', 'save: "abcd"', 'close: "abcdef"', 'ended'], 'absent': ['save: "ab"']},
    # (its printers CUPS's: an lpstat and an lp of the test's own, that say what they are told)
    {'name': 'print-lp', 'exe': 'axprint', 'arg': ['Office'],
     'pre': r"""rm -rf bin lp.txt; mkdir bin; printf '#!/bin/sh\n[ "$1" = -e ] && { echo Home; echo Office; }\n"""
            r"""[ "$1" = -d ] && echo "system default destination: Home"\nexit 0\n' > bin/lpstat; """
            r"""printf '#!/bin/sh\nfor f; do :; done\nset -- "$@"\necho "lp: $*" | sed "s,-- .*,FILE," > lp.txt\n"""
            r"""head -c 8 "$f" >> lp.txt; echo >> lp.txt\n' > bin/lp; chmod +x bin/lp bin/lpstat; export PATH=$PWD/bin:$PATH; """,
     'script': 'wait:3000',
     'expect': ['printer: Home, the default', 'printer: Office', 'printer: PDF file', 'setup: 1, 2970x2100', 'cancelled: 1', 'printed: 1',
                'lp: -d Office -n 2 -t A job -o media=A4 -o sides=two-sided-long-edge FILE', '%PDF-1.4', 'ended'], 'absent': ['FAIL']},
]

# -desktop: the same on the VM's desktop (its session's display and D-Bus: Xfce's), the dialogs the desktop portal's
# (xdg-desktop-portal-gtk's GTK file chooser), answered as a person does (xdotool: the location typed, Return); the
# desktop's pictures in /tmp/axl-portal-*.png
ANSWER = (r"""answer() { W=$(timeout 75 xdotool search --sync --onlyvisible --name "$1" | head -1); [ -z "$W" ] && return; """
          r"""sleep 1.5; import -window root "/tmp/axl-portal-$3.png"; xdotool windowactivate --sync $W; """
          r"""xdotool key --window $W ctrl+l; sleep 0.4; xdotool key ctrl+a; xdotool type --delay 30 "$2"; sleep 0.5; """
          r"""xdotool key Return; sleep 1; W=$(xdotool search --onlyvisible --name "$1" | head -1); """
          r"""[ -n "$W" ] && { xdotool windowactivate --sync $W; xdotool key Return; }; }; """)
DESKTOP = [
    {'name': 'portal-open', 'exe': 'DATES.PRG', 'arg': [], 'desktop': True,
     'pre': ANSWER + "printf '[ax0]\\nfile=win.ini\\n' > win.ini; (answer 'Open a settings file' $PWD/win.ini open) & ",
     'script': 'wait:1500;clickw:295,121;wait:1500;close',
     'expect': ['~AESX11: portal open "Open a settings file" (parent x11:', 'AESX11: portal answer 0 /home/gate/axdemos/win.ini',
                'open: /home/gate/axdemos/win.ini (filter 1)'], 'absent': []},
    {'name': 'portal-notepad', 'exe': NP, 'arg': [], 'desktop': True,
     'pre': ANSWER + 'rm -rf /tmp/axl-np && mkdir -p /tmp/axl-np && cp ~/axl/out/apps/Notepad.gbx/lang/strings.msg '
            "/tmp/axl-np/; (answer 'Save as' /tmp/axl-np/portal.txt save; answer Open /tmp/axl-np/strings.msg open) & ",
     'script': 'wait:2000;clickw:200,100;type:via the portal;wait:300;key:1F13,4;wait:500;key:180F,4;wait:1500;'
               'wshot:t-portal-notepad.png;key:1011,4',
     'expect': ['AESX11: portal answer 0 /tmp/axl-np/portal.txt', 'NOTEPAD: saved /tmp/axl-np/portal.txt, 14 bytes',
                'AESX11: portal answer 0 /tmp/axl-np/strings.msg', '~NOTEPAD: opened /tmp/axl-np/strings.msg, ',
                'NOTEPAD: ended'], 'absent': []},
    {'name': 'portal-folder', 'exe': 'axfolder', 'arg': [], 'desktop': True,
     'pre': ANSWER + "rm -rf pick && mkdir pick && touch pick/a.txt; (answer 'Choose a folder' $PWD/pick/ folder) & ",
     'script': 'wait:1500;clickw:60,74;wait:1500;close',
     'expect': ['AESX11: portal answer 0 /home/gate/axdemos/pick', 'folder: /home/gate/axdemos/pick',
                'folder: 1 files: a.txt', 'folder: wrote NOTE.TXT'], 'absent': []},
]
# the desktop session's display, D-Bus and desktop (its xfce4-session's, any desktop's session process; its environment
# Linux's /proc/PID/environ, FreeBSD's procstat -e)
SESSION = ('P=$(pgrep -u "$(id -u)" -x xfce4-session || pgrep -u "$(id -u)" -x gnome-session-binary || '
           'pgrep -u "$(id -u)" -x plasmashell); P=$(echo $P | cut -d" " -f1); [ -z "$P" ] && { echo "exit 99"; exit; }; '
           'export $({ [ -r /proc/$P/environ ] && tr "\\0" "\\n" < /proc/$P/environ || procstat -e $P | tail -1 | tr " " "\\n"; } | grep -E "^(DBUS_SESSION_BUS_ADDRESS|DISPLAY|XAUTHORITY|'
           'XDG_CURRENT_DESKTOP)=" | xargs); ')


# (L8) where X's and the packages' programs are on the BSDs (an SSH command reads no .profile): NetBSD's X in
# /usr/X11R7/bin, pkgsrc's in /usr/pkg/bin (stdbuf there is coreutils' gstdbuf; with neither, the program's
# output as it is), FreeBSD's ports' in /usr/local/bin
PATHS = 'PATH=$PATH:/usr/X11R7/bin:/usr/pkg/bin:/usr/local/bin; '


def ssh(cmd, data=None, timeout=None):
    try:
        r = build.subprocess.run(build.SSH + [PATHS + cmd], input=data, capture_output=True, timeout=timeout)
    except build.subprocess.TimeoutExpired:
        return -1, 'test: no answer from the VM in %d s\n' % timeout
    return r.returncode, r.stdout.decode('utf-8', 'replace') + r.stderr.decode('utf-8', 'replace')


# A13: a check box with AllowGrayed goes off, grayed, on, as Delphi's (gate ax0's form-keys as before: GemX's own says so
# once its pin has it)
GRAYED = {'click: CheckBox1 state 1': 'click: CheckBox1 state 2', 'click: CheckBox1 state 2': 'click: CheckBox1 state 1',
          'click: ButtonHello -> "Hello, World (large, maybe bold)"': 'click: ButtonHello -> "Hello, World (large, bold)"'}


def grayed(c, expect):
    """a case's expected lines in the order of now"""
    return [GRAYED.get(e, e) for e in expect] if c['name'] == 'form-keys' and 'maybe bold' in ''.join(expect) else expect


def ax_cases():
    d = os.path.join(build.GEMX, 'tests', 'qemu')
    if not os.path.exists(os.path.join(d, 'ax0cases.py')):
        sys.exit('test: no %s (AXL_GEMX)' % os.path.join(d, 'ax0cases.py'))
    sys.path.insert(0, d)
    try:
        import ax0cases
    finally:
        sys.path.remove(d)
    got = [dict(c) for c in ax0cases.CASES if c['exe'] in EXES]
    for c in got:       # (A13 V7: the descriptors since TScrollBar, TLine, TDataControl and TUserControl; GemX's says so once its pin has them)
        c['expect'] = [e.replace('62 components (0 not made), 675 members:', '66 components (0 not made), 716 members:')
                       for e in c['expect']]
        c['expect'] = grayed(c, c['expect'])
    return got


def names_files():
    """cfdemo.rsc's names files as test.ps1 makes them (ORCS's readers' layouts): .HRD, .DEF, .DFN (ax0.py's)"""
    names = [(0, -1, 2, 'MENUTREE'), (1, -1, 3, 'ABOUT'), (2, -1, 3, 'OBJDIAL'), (2, 4, 0, 'RADIO1'),
             (2, 5, 0, 'RADIO2'), (2, 7, 0, 'CHECKBUT'), (2, 8, 0, 'EXITBUT'), (2, 14, 0, 'EDIT1')]
    out = {}
    b = bytearray((0, 1, 0, 1, 0, 1, 0, 0))
    for tree, ob, kind, name in names:
        k = 5 if ob >= 0 else 1 if kind == 2 else 0
        b += bytes((k, 0, 0, tree, 0, max(ob, 0))) + name.encode('ascii') + b'\0'
    out['hrd'] = bytes(b + bytes((6, 0, 0, 0, 0, 0, 0)))
    for fmt in ('def', 'dfn'):
        b = bytearray()
        for tree, ob, kind, name in names:
            t = ob < 0
            if fmt == 'def':
                r = (0, len(names), 0, 0, 0 if t else tree, tree if t else ob, 0 if t else 1, kind if t else 0)
            else:
                r = (len(names), 0, tree if t else ob, 0 if t else tree, kind if t else 0, 0 if t else 1)
            b += bytes(r) + name.encode('ascii')[:8].ljust(8, b'\0')
        out[fmt] = bytes(b)
    return out


def setup():
    """the files the cases read, in out/demos: the names files beside cfdemo.rsc, win.ini (file:win.ini's)"""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w') as t:
        def add(name, data):
            i = tarfile.TarInfo(name)
            i.size = len(data)
            t.addfile(i, io.BytesIO(data))
        cfdemo = open(os.path.join(build.REPO, 'spike', 'testdata', 'rsc', 'cfdemo.rsc'), 'rb').read()
        for fmt, data in names_files().items():
            add('rscnames/%s/names.rsc' % fmt, cfdemo)
            add('rscnames/%s/names.%s' % (fmt, fmt), data)
        add('win.ini', b'[ax0]\nfile=win.ini\n')
    r, out = ssh('cd %s && tar xf -' % DEMOS, buf.getvalue(), 60)
    if r:
        sys.exit('test: the files not put in: ' + out)
    r, home = ssh('cd %s && pwd -P' % DEMOS, timeout=30)   # (its real path, the programs' getcwd(): FreeBSD's /home is /usr/home)
    return home.strip()


def run_case(case, home):
    name = case['name']
    exe = EXES.get(case['exe'], case['exe'])
    args = ' '.join(shlex.quote(a) for a in case['arg'])
    log = '~/axl/out/test/%s.out' % name
    script = re.sub(r'\bwait:(\d+)', lambda m: 'wait:%d' % (int(m.group(1)) * SLOW), case['script'])
    cmd = (STDBUF + 'mkdir -p ~/axl/out/test && cd %s && rm -f t-*.png && rm -rf ~/.cache/AESXCL/scrap && '
           '%s%s%s%sAXTRACE=1 GEMTRACE=1 AESW_INJECT=%s timeout %d ${B:+$B -oL} ./%s %s >%s 2>&1; '
           'echo "exit $?"; %s; cat %s; f=~/.cache/AESXCL/scrap/SCRAP.TXT; [ -f $f ] && echo "AESX11: scrap file \\"$(cat $f)\\""'
           % (DEMOS, SESSION if case.get('desktop') else 'export DISPLAY=%s; unset DBUS_SESSION_BUS_ADDRESS; ' % DISPLAY,
              case.get('pre', ''), case.get('env', '') + ' ' if case.get('env') else '', RUNENV,
              shlex.quote(script), 90 * SLOW, exe, args, log, case.get('post', 'true'), log))
    r, out = ssh(cmd, timeout=60 + 90 * SLOW)
    m = re.match(r'exit (\d+)\n', out)
    code = int(m.group(1)) if m else -1
    text = out[m.end():] if m else out
    lines = text.splitlines()
    io.open(os.path.join(OUT, name + '.out'), 'w', encoding='utf-8').write(text)
    # (ax0's folder, ~/axdemos, is out/demos here)
    expect = [e.replace('/home/gate/axdemos/', home + '/') for e in case['expect']]

    def has(want):
        if want.startswith('~'):
            return any(want[1:] in l for l in lines)
        return want in lines
    missing = [e for e in expect if not has(e)]
    present = [a for a in case['absent'] if any(a in l for l in lines)]
    unknown = [l for l in lines if re.match(r'AESX11: step .*: not here', l)]
    why = []
    if code == 124:
        why.append('did not end in %d s' % (90 * SLOW))
    elif code == 99:
        why.append('no desktop session in the VM')
    elif code > 128 or code < 0:
        why.append('exit %d' % code)
    if missing:
        why.append('missing: ' + ' | '.join(missing))
    if present:
        why.append('present: ' + ' | '.join(present))
    if unknown:
        why.append(' | '.join(unknown))
    ok = not why
    print('%s %s%s' % ('PASS' if ok else 'FAIL', name, '' if ok else '  (' + '; '.join(why) + ')'), flush=True)
    if not ok:
        print('    ' + '\n    '.join(lines[-15:]), flush=True)
    return ok


def shots():
    """the cases' pictures (t-*.png, out/demos's) to AXL_TOP\\out\\test"""
    r = build.subprocess.run(build.SSH + ['cd %s && tar cf - t-*.png 2>/dev/null' % DEMOS], capture_output=True)
    if r.stdout:
        with tarfile.open(fileobj=io.BytesIO(r.stdout)) as t:
            t.extractall(OUT, filter='data')


def send_cross(name):
    """-cross NAME (L7): linux\\cross.py's programs, built on Windows with the SDK's libaesxcl.so (AXL_CROSS\\NAME\\out),
    sent to the VM as its ~/axl/out -- nothing built there"""
    import cross
    top = os.path.join(cross.CTOP, name, 'out')
    if not os.path.isdir(top):
        sys.exit('test: no %s (py -I linux\\cross.py %s)' % (top, name))
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w') as tar:
        for root, _, fs in os.walk(top):
            for f in fs:
                p = os.path.join(root, f)
                data = open(p, 'rb').read()
                info = tarfile.TarInfo(os.path.relpath(p, top).replace(os.sep, '/'))
                info.size = len(data)
                info.mode = 0o755 if data[:4] == b'\x7fELF' else 0o644
                tar.addfile(info, io.BytesIO(data))
    r, out = ssh('rm -rf ~/axl && mkdir -p ~/axl/out && tar xf - -C ~/axl/out', buf.getvalue(), 300)
    if r:
        sys.exit('test: could not send %s to the VM: %s' % (top, out))
    send_libs(name)
    return os.path.join(cross.CTOP, name, 'test')


def send_libs(name):
    """the sysroot's libraries a cross-built program needs and the VM lacks, sent to it (below); RUNENV and STDBUF
    set for them.  (A11: linux\\gxtest.py's programs too)"""
    global RUNENV, STDBUF
    import cross
    # The GUI libraries (cairo, X11...) the sysroot's, sent beside the programs, where the VM has not its own: the 32-bit
    # programs on a 64-bit FreeBSD (its own 32-bit base in /usr/lib32; ~/axl/lib32 by LD_32_LIBRARY_PATH, ld-elf32.so.1's)
    # and FreeBSD arm64 (its VM has only the tests' tools, Xvfb's, not cairo: ~/axl/lib by LD_LIBRARY_PATH); (L8) the
    # 32-bit programs on a 64-bit NetBSD (its own 32-bit base in /usr/lib/i386 or /usr/lib/eabihf, no 32-bit X: X's,
    # pkgsrc's and GCC's C++ library the sysroot's, ~/axl/lib32 by LD_LIBRARY_PATH), and the 32-bit set's own base
    # libraries the programs load: netbsd-x32's, the amd64 system's 32-bit ones (/usr/lib/i386) are built for a 16-byte
    # stack (SSE: libc's arc4random_initialize), the i386 set's X (fontconfig) for 4, and fontconfig's expat crashed
    # there (one i386 system's libraries together, as on NetBSD i386); netbsd-arm32's, the arm64 image has no 32-bit
    # base (its loader, the earmv7hf set's, in the VM's /emul/netbsd32/libexec: its README.txt)
    local = ['usr/local/lib']
    netbsd = ['usr/X11R7/lib', 'usr/pkg/lib', 'usr/lib/libstdc++.so.*']
    netbsd32 = netbsd + ['usr/lib/lib%s.so.*' % l for l in ('bz2', 'c', 'expat', 'gcc_s', 'intl', 'm', 'pthread', 'rt', 'z')]
    sent = {'freebsd-x32': ('LD_32_LIBRARY_PATH=$HOME/axl/lib32', local),
            'freebsd-arm32': ('LD_32_LIBRARY_PATH=$HOME/axl/lib32', local),
            'freebsd-arm64': ('LD_LIBRARY_PATH=$HOME/axl/lib', local),
            'netbsd-x32': ('LD_LIBRARY_PATH=$HOME/axl/lib32', netbsd32),
            'netbsd-arm32': ('LD_LIBRARY_PATH=$HOME/axl/lib32', netbsd32),
            'netbsd-arm64': ('LD_LIBRARY_PATH=$HOME/axl/lib', netbsd),
            # (A12) RISC-V: no packages in the VMs (FreeBSD has none for riscv64; NetBSD's riscv32 none in pkgsrc): the
            # sysroot's, cairo-cross.py's for FreeBSD and NetBSD riscv32, pkgsrc's for NetBSD riscv64
            'freebsd-riscv64': ('LD_LIBRARY_PATH=$HOME/axl/lib', local),
            'netbsd-riscv64': ('LD_LIBRARY_PATH=$HOME/axl/lib', netbsd),
            'netbsd-riscv32': ('LD_LIBRARY_PATH=$HOME/axl/lib', netbsd)}
    if name in sent:
        env, dirs = sent[name]
        to = env.split('=')[1].replace('$HOME', '~')
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode='w') as tar:
            for d in dirs:
                pat = os.path.join(cross.SYSROOTS, name, *d.split('/'))
                for p in sorted(glob.glob(pat if '*' in d else os.path.join(pat, '*'))):
                    f = os.path.basename(p)
                    if '.so.' in f and os.path.isfile(p):
                        tar.add(p, f)
        r, out = ssh('mkdir -p %s && tar xf - -C %s' % (to, to), buf.getvalue(), 300)
        if r:
            sys.exit('test: could not send the sysroot\'s libraries: ' + out)
        RUNENV = env + ' '
        if name in ('netbsd-x32', 'netbsd-arm32'):
            STDBUF = 'B=; '


def main(argv):
    global OUT, SLOW
    only = None
    if '-only' in argv:
        only = argv[argv.index('-only') + 1].split(',')
    if '-cross' in argv:
        if 'riscv' in argv[argv.index('-cross') + 1] and 'AXL_SLOW' not in os.environ:
            SLOW = 3
        OUT = send_cross(argv[argv.index('-cross') + 1])
    elif '-nobuild' not in argv:
        build.build()
    os.makedirs(OUT, exist_ok=True)
    home = setup()
    ssh('pkill -x Xvfb; (Xvfb %s -screen 0 1024x768x24 -nolisten tcp >/dev/null 2>&1 &); sleep 1' % DISPLAY, timeout=30)
    cases = HELLO + ax_cases() + DIALOG + LOOK + APPS + (DESKTOP if '-desktop' in argv else [])
    failed, skipped = [], []
    try:
        for c in cases:
            if only and c['name'] not in only:
                continue
            # a tool the VM has not, nor its packages (NetBSD, L8: xsettingsd, neither in its base nor in pkgsrc)
            if c.get('needs') and ssh('command -v %s' % c['needs'], timeout=30)[0]:
                print('SKIP %s  (no %s in the VM)' % (c['name'], c['needs']))
                skipped.append(c['name'])
                continue
            if not run_case(c, home):
                failed.append(c['name'])
            shots()
    finally:
        ssh('pkill -x Xvfb', timeout=30)
    print(('all passed' if not failed else '%d failed: %s' % (len(failed), ' '.join(failed))) +
          (' (%d skipped: %s)' % (len(skipped), ' '.join(skipped)) if skipped else ''))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
