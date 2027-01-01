# test.py - AES-X A12: AESXCL on Atari TOS -- its demos and the spike's hello on a TT in Hatari (tos\hatari\run.py:
# EmuTOS, FreeMiNT, XaAES), played by AESW_INJECT (tos\inject_tos.c plays it in the program, as aes_x11.c on X11)
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I tos\test.py [-only NAME,...] [-nobuild] [-alone MACHINE]
#
# tos\build.py first (-nobuild skips it).  The cases are gate ax0's -- GemX's tests\qemu\ax0cases.py (AXL_GEMX's),
# read, not changed, as linux\test.py reads them -- but the C++ demo's (no C++ on the Atari yet: tos\build.py), and
# hello's two of spike\test.ps1's.  All in one boot of the Atari: D: has tos-m68k\out (the programs, lang\, rsc\) and
# the cases' files (the names files beside cfdemo.rsc, win.ini); D:\AUTORUN.TXT runs each case's program in turn with
# its script as AESW_INJECT and AXTRACE=1, waited for (its time AXL_SLOW times ax0's: the TT is a 68030 of 32 MHz,
# Hatari's, fast-forwarded); AXL_TOS_JOBS (4) Atari machines at once, the cases shared among them.  Then every
# expected line must be among its output's lines (~TEXT: a line holding TEXT), none of the absent ones, no step
# unknown ("AESTOS: step ...: not here").  Output and pictures in AXL_CROSS's tos-m68k\test.
# -alone MACHINE (tos\hatari\alone.py's: st480, falcon...): no MiNT (EmuTOS, or Atari's own TOS: tos104 ... tos404), a boot for each case, tos-m68k\test-MACHINE;
# AXL_ALONE_SECS (60) at most each.  A 68000 needs AXL_SLOW=14, and st480: the forms are higher than 400 lines.
import concurrent.futures
import importlib.util
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
GEMX = os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
OUTDIR = os.path.join(CTOP, 'tos-m68k', 'out')
TESTDIR = os.path.join(CTOP, 'tos-m68k', 'test')
SLOW = int(os.environ.get('AXL_SLOW', '3'))
CASE_S = 90
JOBS = int(os.environ.get('AXL_TOS_JOBS', '4'))    # (Hatari's at once: each its own machine, tos-m68k\\ttN)

# ax0's programs as tos\build.py names them (8.3)
EXES = {'FORM1.PRG': 'AXFORM1.PRG', 'LISTS.PRG': 'AXLISTS.PRG', 'BARS.PRG': 'AXBARS.PRG', 'VIEWS.PRG': 'AXVIEWS.PRG',
        'PAINT.PRG': 'AXPAINT.PRG', 'DATES.PRG': 'AXDATES.PRG', 'CANVAS.PRG': 'AXCANVAS.PRG',
        'FONTS.PRG': 'AXFONTS.PRG', 'LANG.PRG': 'AXLANG.PRG', 'TOOLS.PRG': 'AXTOOLS.PRG', 'DESC.PRG': 'AXDESC.PRG',
        'RSC.PRG': 'AXRSC.PRG', 'LAYOUT.PRG': 'AXLAYOUT.PRG', 'CODE.PRG': 'AXCODE.PRG'}

# spike\test.ps1's hello cases (linux\test.py's): menu_popup's third item, the file selector (its name given)
HELLO = [
    {'name': 'menus', 'exe': 'HELLO.PRG', 'arg': [],
     'script': 'wait:900;dlg:1;menu:7;wait:1200;menu:12;wait:700;shot:t-dialog.png;key:1C0D;wait:500;dlg:7;menu:11;'
               'wait:1200;menu:15',
     'expect': ['menu_bar: 1', 'alert: 1', 'dialog: exit object 5, text "AESXCL"', 'alert: 2', 'ended'], 'absent': []},
    {'name': 'popup-file', 'exe': 'HELLO.PRG', 'arg': [],
     'script': 'wait:900;pick:2;menu:13;wait:900;file:win.ini;menu:10;wait:2500;menu:15',
     'expect': ['popup: 1, item 12', '~fsel: button 1 path ', '~ file win.ini', 'ended'], 'absent': []},
    # (A13 V6) demo\print.c: a PDF of its pages, AESXCL's own print dialog, Return its OK
    {'name': 'print', 'exe': 'AXPRINT.PRG', 'arg': [], 'script': 'wait:6000;key:1C0D;wait:1500',
     'expect': ['printers: ok', 'setup: ok', 'job: ok', 'page 1: ok', 'page 2: ok', "form's image: ok",
                "job's end: ok", 'file: ok', 'thrown away: ok', 'canvas: ok', "canvas's page: ok", 'dialog: 1 PDF file, pages 2 2-5, copies 3, orientation 2, paper 9, 2970x2100', 'ended'], 'absent': ['FAIL']},
    # demo\order.c (test.ps1's): letters at the same moment as a menu's item, its shortcut, the closer; then keys in the
    # keyboard's own buffer and the messages in the AES's (no script's order there)
    {'name': 'order', 'exe': 'AXORDER.PRG', 'arg': [],
     'script': 'wait:900;menu:6;&type:ab;wait:300;type:c;&menu:6;wait:300;type:d;&key:1F13,4;wait:300;type:ef;&close',
     'expect': ['save: ""', 'save: "abc"', 'save: "abcd"', 'close: "abcdef"', 'ended'], 'absent': ['save: "ab"']},
    {'name': 'order-real', 'exe': 'AXORDER.PRG', 'arg': ['-real'], 'script': 'wait:12000',
     'expect': ['save: "abc"', 'close: "abcdef"', 'ended'], 'absent': ['save: ""']},
    # what is seen: a memo's text (a control's own tree in its form's), its frame, a combo box's
    {'name': 'seen', 'exe': 'AXLISTS.PRG', 'arg': [],
     'script': 'wait:3000;inkw:20,156,40,12;inkw:12,170,8,4;inkw:364,24,8,4;wait:300;key:1011,4',
     'expect': ['AESTOS: inkw 20,156: drawn', 'AESTOS: inkw 12,170: drawn', 'AESTOS: inkw 364,24: drawn'], 'absent': []},
]
# a pop-up and a bar's submenu on an AES before 3.30 (tos\menu_tos.c), by the mouse and by the keys
OLD_MENUS = [
    {'name': 'old-menus', 'exe': 'AXLISTS.PRG', 'arg': [],
     'script': 'wait:2500;rclickw:60,60;wait:900;movew:80,72;wait:500;movew:80,92;wait:600;press;wait:900;'
               'rclickw:60,60;wait:600;movew:300,200;wait:500;press;wait:600;'
               'menu:8;wait:900;key:5000;key:5000;wait:400;key:1C0D;wait:900;menu:8;wait:600;key:011B;wait:600;key:1011,4',
     'expect': ['popup: Clear', 'menu: Two', 'menu: Exit', '~ended: '], 'absent': ['menu: One', 'popup: Sort']}]


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


# where a case's clicks fall on the Atari: TCodeEdit's autocompletion list where the ST's 8x16 font puts it (its rows 16
# pixels from the window's work area's 21st: putchar's, then sizeof's), not where GemX's Fira Code does; the window's
# slider where the Atari's narrower window has it
PLACES = {'code-complete-mouse': (('clickw:300,105', 'clickw:240,45'), ('clickw:300,128', 'clickw:240,92')),
          # the window's vertical slider's track clicked: the AES's own part, its WM_ARROWED (a page down) played
          'code-wbar': (('clickw:648,300', 'arrowed:1'),)}


# A13: a check box with AllowGrayed goes off, grayed, on, as Delphi's (gate ax0's form-keys as before: GemX's own says so
# once its pin has it)
GRAYED = {'click: CheckBox1 state 1': 'click: CheckBox1 state 2', 'click: CheckBox1 state 2': 'click: CheckBox1 state 1',
          'click: ButtonHello -> "Hello, World (large, maybe bold)"': 'click: ButtonHello -> "Hello, World (large, bold)"'}


def grayed(c, expect):
    """a case's expected lines in the order of now"""
    return [GRAYED.get(e, e) for e in expect] if c['name'] == 'form-keys' and 'maybe bold' in ''.join(expect) else expect


def ax_cases():
    p = os.path.join(GEMX, 'tests', 'qemu', 'ax0cases.py')
    if not os.path.exists(p):
        sys.exit('test: no %s (AXL_GEMX)' % p)
    cases = [dict(c, exe=EXES[c['exe']]) for c in load('ax0cases', p).CASES if c['exe'] in EXES]
    for c in cases:         # (A13 V7: the descriptors now, linux\test.py's)
        c['expect'] = [e.replace('62 components (0 not made), 675 members:', '66 components (0 not made), 716 members:')
                       for e in c['expect']]
        c['expect'] = grayed(c, c['expect'])
        for old, new in PLACES.get(c['name'], ()):
            if old not in c['script']:
                sys.exit('test: %s: no %s in its script (ax0cases.py changed: tos\\test.py PLACES)' % (c['name'], old))
            c['script'] = c['script'].replace(old, new)
    return cases


def files(d):
    """the cases' files in D: -- the names files beside cfdemo.rsc (linux\\test.py's), win.ini"""
    cfdemo = open(os.path.join(REPO, 'spike', 'testdata', 'rsc', 'cfdemo.rsc'), 'rb').read()
    for fmt, data in names_files().items():
        os.makedirs(os.path.join(d, 'rscnames', fmt), exist_ok=True)
        open(os.path.join(d, 'rscnames', fmt, 'names.rsc'), 'wb').write(cfdemo)
        open(os.path.join(d, 'rscnames', fmt, 'names.' + fmt), 'wb').write(data)
    open(os.path.join(d, 'win.ini'), 'wb').write(b'[ax0]\r\nfile=win.ini\r\n')
    open(os.path.join(d, 't-code.c'), 'wb').write(b'int x;\nint main(void) { return x; }\n')   # (code-edit's: test.ps1's)


def names_files():
    """cfdemo.rsc's names files as test.ps1 makes them (ORCS's readers' layouts): .HRD, .DEF, .DFN (linux\\test.py's)"""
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


def tos_path(p):
    """ax0's folder (/home/gate/axdemos/: the programs') as the Atari's, D:"""
    return p.replace('/home/gate/axdemos/', '/d/')    # (MiNTLib's paths: Unix's, a drive a folder)


def check(case, text, code):
    lines = text.replace('\r', '').splitlines()
    expect = [tos_path(e) for e in case['expect']]

    def has(want):
        if want.startswith('~'):
            return any(want[1:].lower() in l.lower() for l in lines)
        return want in lines
    missing = [e for e in expect if not has(e)]
    present = [a for a in case['absent'] if any(a in l for l in lines)]
    unknown = [l for l in lines if re.match(r'AESTOS: step .*: not here', l)]
    why = []
    if code == -1:
        why.append('did not end in %d s' % (CASE_S * SLOW))
    elif code is None:
        why.append('not run')
    elif code < -1 or code > 128:
        why.append('exit %d' % code)
    if missing:
        why.append('missing: ' + ' | '.join(missing))
    if present:
        why.append('present: ' + ' | '.join(present))
    if unknown:
        why.append(' | '.join(unknown))
    ok = not why
    print('%s %s%s' % ('PASS' if ok else 'FAIL', case['name'], '' if ok else '  (' + '; '.join(why) + ')'),
          flush=True)
    if not ok:
        print('    ' + '\n    '.join(lines[-12:]), flush=True)
    return ok


def alone(cases, stage, machine):
    """-alone MACHINE: the cases on EmuTOS without MiNT (tos\\hatari\\alone.py: st, stmed, falcon, tt), a boot each"""
    al = load('alone', os.path.join(HERE, 'hatari', 'alone.py'))

    def one(c):
        script = re.sub(r'\bwait:(\d+)', lambda m: 'wait:%d' % (int(m.group(1)) * SLOW), c['script'])
        code, text, _, note = al.run(os.path.join(TESTDIR, c['name']), machine, ['AXTRACE=1', 'AESW_INJECT=' + script],
                                     c['exe'], ' '.join(c['arg']), [os.path.join(stage, f) for f in os.listdir(stage)
                                                                    if not f.endswith('.PRG') or f == c['exe']],
                                     int(os.environ.get('AXL_ALONE_SECS', '150')))
        return c, text + ('\n' + note if note else ''), code
    passed = 0
    with concurrent.futures.ThreadPoolExecutor(JOBS) as ex:
        for c, text, code in ex.map(one, cases):
            passed += check(c, text, code)
    print('test: %s, no MiNT: %d of %d passed (%s)' % (machine, passed, len(cases), TESTDIR), flush=True)
    return 0 if passed == len(cases) else 1


def main(argv):
    global TESTDIR
    machine = argv[argv.index('-alone') + 1] if '-alone' in argv else None
    if machine:
        TESTDIR += '-' + machine
    only = argv[argv.index('-only') + 1].split(',') if '-only' in argv else None
    if '-nobuild' not in argv:
        r = subprocess.run([sys.executable, '-I', os.path.join(HERE, 'build.py'), 'all'])
        if r.returncode:
            sys.exit('test: tos\\build.py failed')
    old = OLD_MENUS if machine and re.match(r'tos[123]', machine) else []
    cases = [c for c in HELLO + old + ax_cases() if not only or c['name'] in only]
    if not cases:
        sys.exit('test: no cases')
    shutil.rmtree(TESTDIR, ignore_errors=True)
    os.makedirs(TESTDIR)
    stage = os.path.join(TESTDIR, 'd')
    shutil.copytree(OUTDIR, stage, ignore=shutil.ignore_patterns('AUTORUN.PRG'))
    files(stage)
    if machine:
        # (EmuTOS alone gives a program every second key of those that waited, with or without AESXCL: not order-real)
        return alone([c for c in cases if c['name'] != 'order-real' or machine.startswith('tos')], stage, machine)
    run = load('tosrun', os.path.join(HERE, 'hatari', 'run.py'))
    jobs = max(1, min(JOBS, len(cases)))
    groups = [cases[i::jobs] for i in range(jobs)]

    def one(i):
        """group I on machine I (tos-m68k\\ttI): its AUTORUN.TXT, its Hatari; {line: (case, its output dir)}"""
        lines, at = ['env AXTRACE=1'], {}
        for c in groups[i]:
            script = re.sub(r'\bwait:(\d+)', lambda m: 'wait:%d' % (int(m.group(1)) * SLOW), c['script'])
            lines.append('env AESW_INJECT=' + script)
            lines.append('run %d %s %s' % (CASE_S * SLOW, c['exe'], ' '.join(c['arg'])))
            at[len(lines)] = c
        d = os.path.join(TESTDIR, 'job%d' % i)
        os.makedirs(d)
        script = os.path.join(d, 'AUTORUN.TXT')
        with open(script, 'w', newline='\r\n') as f:
            f.write('\n'.join(lines) + '\n')
        got = os.path.join(d, 'got')
        run.run(script, got, [os.path.join(stage, f) for f in os.listdir(stage)],
                tt=os.path.join(CTOP, 'tos-m68k', 'tt%d' % i), timeout=120 + CASE_S * SLOW * len(groups[i]))
        return at, got
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        done = list(ex.map(one, range(jobs)))
    passed = 0
    for at, got in done:
        codes = {}
        if os.path.exists(os.path.join(got, 'RESULT.TXT')):
            for l in open(os.path.join(got, 'RESULT.TXT')):
                p = l.split()
                if len(p) >= 3:
                    codes[int(p[0])] = int(p[-1])
        for n, c in at.items():
            p = os.path.join(got, '%d.TXT' % n)
            text = open(p, encoding='utf-8', errors='replace').read() if os.path.exists(p) else ''
            open(os.path.join(TESTDIR, c['name'] + '.out'), 'w', encoding='utf-8').write(text)
            passed += check(c, text, codes.get(n))
        for f in os.listdir(got):
            if f.endswith('.png'):
                shutil.copyfile(os.path.join(got, f), os.path.join(TESTDIR, f))
    print('test: %d of %d passed (output and pictures in %s)' % (passed, len(cases), TESTDIR), flush=True)
    return 0 if passed == len(cases) else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
