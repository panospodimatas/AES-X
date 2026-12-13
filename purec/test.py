# test.py - AES-X's Pure C track: the Pure C programs purec\build.py made, run on Windows, driven by AESW_INJECT
# scripts (spike\test.ps1's), their lines checked
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I purec\test.py [name ...]          (after purec\build.py; names: flytest flyshow pctest purecheck)
#
#   flytest    FlyDials' FLYTEST (unchanged): two flying alerts, Return on each (their default buttons)
#   flyshow    FlyDials' FLYSHOW (unchanged): its resource FLYTEST.RSC, an alert, a dialog with a JazzSelect
#              pop-up, ended by its default button
#   pctest     purec\tests\pctest.c: the AES's and VDI's int bindings, libtos's GEMDOS, BIOS and XBIOS
#   purecheck  purecheck over purec\tests\checkme.c (what it must find, line and kind), FlyDials' FLYTEST (nothing)
#              and its FLYSHOW as it is (the long that keeps an ob_spec, which purec\build.py ports)
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
OUT = os.path.join(REPO, 'spike', 'out', 'purec')
TESTS = os.path.join(OUT, 'tests')
FLYTESTS = os.path.join(os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX'), 'third_party', 'flydials', 'test')

CASES = {
    'flytest': ('FLYTEST.EXE', [], 'wait:1200;key:1C0D;wait:900;key:1C0D', [
        'FLYTEST: first alert 1', 'FLYTEST: second alert 0', 'FLYTEST done, 0']),
    'flyshow': ('FLYSHOW.EXE', [], 'wait:1200;key:1C0D;wait:1200;shot:t-flyshow.png;key:1C0D', [
        'FLYSHOW: alert 2', '~FLYSHOW: exit 3, sector size', 'FLYSHOW done']),
    # (dlg: in pctest's event wait before its alert: the script runs in the program's AES calls)
    'pctest': ('PCTEST.EXE', ['one', 'two'], 'dlg:1', [
        'PCTEST: appl_init ok', 'PCTEST: graf_handle ok', 'PCTEST: v_opnvwk ok, a size', 'PCTEST: vqt_extent ok',
        'PCTEST: desktop ok', 'PCTEST: desktop GRECT same', 'PCTEST: evnt_timer ok', 'PCTEST: Sversion 2000',
        'PCTEST: Dgetdrv ok', 'PCTEST: Fcreate ok', 'PCTEST: Fwrite 12', 'PCTEST: Fread 12 "Hello, TOS!"',
        'PCTEST: Fseek 12', 'PCTEST: Fdatime ok', 'PCTEST: Fopen missing -33', 'PCTEST: Fsfirst PCTEST.TMP 12',
        'PCTEST: Fsnext -49', 'PCTEST: Frename 0', 'PCTEST: Fattrib 1', 'PCTEST: Fdelete read-only -36',
        'PCTEST: Fdelete 0', 'PCTEST: Dcreate 0', 'PCTEST: Dgetpath ok', 'PCTEST: Ddelete 0',
        'PCTEST: Malloc ok, largest ok', 'PCTEST: Mfree 0', 'PCTEST: Tgetdate ok', 'PCTEST: Random 24 bits',
        'PCTEST: Kbshift ok', 'PCTEST: Supexec 42', 'PCTEST: Super 0', 'PCTEST: Getrez 2', 'PCTEST: Physbase none',
        'PCTEST: Getcookie -1', 'PCTEST: Keytbl us', 'PCTEST: Floprd -32', 'PCTEST: cmdline 7 "one two"',
        'PCTEST: itoa -123, stricmp 0, max 7', 'PCTEST: Pexec 3', 'PCTEST: form_alert 1', 'PCTEST done']),
}


def run_case(name):
    exe, args, script, expect = CASES[name]
    env = dict(os.environ, AESW_INJECT=script)
    try:
        r = subprocess.run([os.path.join(TESTS, exe)] + args, cwd=TESTS, env=env, capture_output=True, text=True,
                           errors='replace', timeout=60)
        got, ended = r.stdout.splitlines(), True
    except subprocess.TimeoutExpired as e:
        out = e.stdout or ''
        got, ended = (out.decode('utf-8', 'replace') if isinstance(out, bytes) else out).splitlines(), False
    missing = [e for e in expect if not any(g == e or (e.startswith('~') and e[1:] in g) for g in got)]
    if ended and not missing:
        print('PASS ' + name, flush=True)
        return True
    print('FAIL %s (ended: %s)' % (name, ended), flush=True)
    for m in missing:
        print('   missing: ' + m)
    for g in got:
        print('   got: ' + g)
    return False


def findings(src):
    """purecheck's (line, kind) list for SRC, and its exit code"""
    r = subprocess.run([os.path.join(OUT, 'bin', 'purecheck.exe'), src], capture_output=True, text=True,
                       errors='replace')
    got = []
    for l in r.stdout.splitlines():
        if l.startswith(src + ':'):
            n, kind = l[len(src) + 1:].split(': ', 2)[:2]
            got.append((int(n), kind))
    return sorted(got), r.returncode


def purecheck():
    """checkme.c's findings, line and kind, exactly; FLYTEST none; FLYSHOW its one"""
    src = os.path.join(HERE, 'tests', 'checkme.c')
    cases = [(src, sorted((n, l.split('/* want: ', 1)[1].split(' */')[0])
                          for n, l in enumerate(open(src, encoding='utf-8'), 1) if '/* want: ' in l)),
             (os.path.join(FLYTESTS, 'flytest.c'), []),
             (os.path.join(FLYTESTS, 'flyshow.c'), [(52, 'pointer-in-long')])]
    ok = True
    for path, want in cases:
        got, rc = findings(path)
        if got != want or rc != (1 if want else 0):
            ok = False
            print('FAIL purecheck %s (rc %d)' % (os.path.basename(path), rc), flush=True)
            for w in want:
                if w not in got:
                    print('   missing: line %d %s' % w)
            for g in got:
                if g not in want:
                    print('   not wanted: line %d %s' % g)
    if ok:
        print('PASS purecheck (%d findings in checkme.c, FLYTEST clean, FLYSHOW\'s one long)' % len(cases[0][1]),
              flush=True)
    return ok


def main(argv):
    names = argv or list(CASES) + ['purecheck']
    failed = 0
    for n in names:
        if n == 'purecheck':
            failed += not purecheck()
        elif n in CASES:
            failed += not run_case(n)
        else:
            sys.exit('purec test: no case ' + n)
    for f in os.listdir(TESTS):
        if f.upper().startswith('PCTEST') and not f.upper().endswith('.EXE'):
            p = os.path.join(TESTS, f)
            if os.path.isfile(p):
                os.chmod(p, 0o666)
                os.remove(p)
    print('purec: %d of %d passed' % (len(names) - failed, len(names)), flush=True)
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main(sys.argv[1:])
