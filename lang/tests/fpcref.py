"""fpcref.py - gxPascal against Free Pascal on a corpus of console programs.

    py -3 tests\\fpcref.py [-fpc DIR] [-corpus FILE] [-only NAME] [-jobs N] [-fpctests DIR]

Every program of the corpus is built twice: by Free Pascal (the reference, fpc -Px86_64
for Windows x64) and by gxPascal (gxpascal, then llvm-mingw's clang with nprt and gxrt,
as tests\\pascal.ps1 does). Both run with the same arguments and input, and what they
print and their exit codes must match (line ends' blanks aside; binary output byte for
byte). A program Free Pascal itself can't build or run is left out.

The corpus (tests\\fpcref\\corpus.txt) has a line per program:
    <name> | <source> | <arguments> | <input>
<source> and <input> start with $BG (the Benchmarks Game's sources), $FPC (Free Pascal's
source tree) or are relative to tests\\fpcref. <input> may be "<name>.out", what another
program of the corpus printed. A line "suite <dir>" adds every program in that folder of
Free Pascal's test suite whose header doesn't rule it out ({%norun}, {%fail}, another
target ...); those run with no arguments and pass when they agree with Free Pascal.

Neither corpus is in this tree (their licences differ); -bg and -fpcsrc say where they
are. Work goes to spike\\out\\lang\\fpcref; its report.txt lists every result, and the
refusals grouped by gxPascal's message; refused.txt has each refusal's, and
passed.txt every program that agrees (report.txt leaves the suite's out).
"""

import argparse
import concurrent.futures as cf
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.environ.get('USERPROFILE', '')


def args_parse():
    p = argparse.ArgumentParser()
    p.add_argument('-fpc', default=r'D:\claudelocal\fpc\3.2.2')
    p.add_argument('-bg', default=r'D:\claudelocal\ref\benchmarksgame')
    p.add_argument('-fpcsrc', default=r'D:\claudelocal\ref\fpc-3.2.2\fpc-3.2.2')
    p.add_argument('-llvm', default=os.path.join(HOME, r'claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64'))
    p.add_argument('-corpus', default=os.path.join(ROOT, r'tests\fpcref\corpus.txt'))
    p.add_argument('-config', default='Release')
    p.add_argument('-only', default=None, help='names matching this regular expression')
    p.add_argument('-jobs', type=int, default=max(2, (os.cpu_count() or 4) - 2))
    p.add_argument('-timeout', type=int, default=20)
    return p.parse_args()


A = args_parse()
OUT = os.path.join(os.path.dirname(ROOT), 'spike', 'out', 'lang', 'fpcref')
NPOUT = os.path.join(os.path.dirname(ROOT), 'spike', 'out', 'lang')    # (lang\\build.ps1's bin and lib)
GXPASCAL = os.path.join(NPOUT, 'bin', 'gxpascal.exe')
CC = os.path.join(A.llvm, 'bin', 'x86_64-w64-mingw32-clang.exe')
FPC = os.path.join(A.fpc, 'bin', 'i386-win32', 'fpc.exe')
SYSLIBS = ['-lshlwapi', '-lcomctl32', '-lole32', '-loleaut32', '-luuid', '-lcomdlg32',
           '-lshell32', '-lgdi32', '-luser32', '-lwinmm']
CFLAGS = ['-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-w']


def where(path):
    if path.startswith('$BG'):
        return A.bg + path[3:]
    if path.startswith('$FPC'):
        return A.fpcsrc + path[4:]
    return os.path.join(ROOT, 'tests', 'fpcref', path)


def run(cmd, cwd, stdin=None, timeout=None):
    try:
        r = subprocess.run(cmd, cwd=cwd, input=stdin, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, timeout=timeout or A.timeout)
        return r.returncode, r.stdout, r.stderr
    except subprocess.TimeoutExpired:
        return 'timeout', b'', b''
    except OSError as e:
        # a test that makes a library or a unit leaves no program Windows can start
        return 'oserror', b'', str(e).encode()


# Free Pascal's test headers: {%key=value} lines at the top
def header(src):
    h = {}
    with open(src, 'rb') as f:
        for raw in f.read(4000).decode('latin-1').splitlines():
            line = raw.strip()
            if not line:
                continue
            m = re.match(r'\{%\s*([a-zA-Z_]+)\s*(?:=\s*([^}]*))?\}', line)
            if not m:
                break
            h[m.group(1).lower()] = (m.group(2) or '').strip()
    return h


SKIP_KEYS = ('norun', 'fail', 'interactive', 'needlibrary', 'graph', 'recompile', 'needsdevice',
             'knowncompileerror', 'knownrunerror', 'files', 'delfiles', 'maxversion', 'version')


def suite_wanted(src):
    h = header(src)
    for k in SKIP_KEYS:
        if k in h:
            return None
    if 'target' in h and not re.search(r'win64|windows|win32', h['target'], re.I):
        return None
    if 'skiptarget' in h and re.search(r'win64|windows|\bwin32', h['skiptarget'], re.I):
        return None
    if 'cpu' in h and not re.search(r'x86_64', h['cpu'], re.I):
        return None
    if 'skipcpu' in h and re.search(r'x86_64', h['skipcpu'], re.I):
        return None
    return h


def corpus():
    items = []
    with open(A.corpus, encoding='utf-8') as f:
        for raw in f:
            line = raw.split('#', 1)[0].strip()
            if not line:
                continue
            if line.startswith('suite '):
                d = where(line[6:].strip())
                tag = os.path.basename(d)
                for fn in sorted(os.listdir(d)):
                    if not fn.lower().endswith(('.pp', '.pas')):
                        continue
                    src = os.path.join(d, fn)
                    h = suite_wanted(src)
                    if h is None:
                        continue
                    opts = h.get('opt', '').split()
                    items.append(dict(name=f'{tag}-{os.path.splitext(fn)[0]}', src=src, args=[],
                                      input=None, fpcopts=opts, suite=True))
                continue
            parts = [p.strip() for p in line.split('|')]
            parts += [''] * (4 - len(parts))
            # gxPascal's default mode is Delphi's, so Free Pascal's {$mode delphi} is
            # the reference (a program's own {$mode} wins in both)
            items.append(dict(name=parts[0], src=where(parts[1]), args=parts[2].split(),
                              input=parts[3] or None, fpcopts=['-Mdelphi'], suite=False))
    return items


def fpc_build(it, d):
    os.makedirs(d, exist_ok=True)
    src = os.path.join(d, 'prog.pas')
    shutil.copyfile(it['src'], src)
    tst = os.path.join(A.fpcsrc, 'tests', 'tstunits')
    cmd = [FPC, '-Px86_64', '-Twin64', '-O1', '-vew', '-Fu' + tst, '-Fu' + os.path.dirname(it['src']),
           '-Fi' + os.path.dirname(it['src']), '-FE' + d, '-FU' + d, '-oprog.exe'] + it['fpcopts'] + [src]
    code, out, err = run(cmd, d, timeout=120)
    with open(os.path.join(d, 'fpc.log'), 'wb') as f:
        f.write(' '.join(cmd).encode() + b'\n' + out + err)
    exe = os.path.join(d, 'prog.exe')
    return exe if code == 0 and os.path.exists(exe) else None, (out + err).decode('latin-1')


def np_build(it, d):
    gen = os.path.join(d, 'gen')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(gen)
    # the program under its own name, so a program heading's name and its file agree
    name = re.sub(r'[^A-Za-z0-9_]', '_', os.path.basename(it['src']).split('.')[0])
    src = os.path.join(d, name + '.pas')
    shutil.copyfile(it['src'], src)
    # a suite test without {$mode} is in Free Pascal's own mode, as Free Pascal reads it
    cmd = [GXPASCAL, '-o', gen, '-I', os.path.join(ROOT, 'rtl'), '-I', os.path.dirname(it['src']),
           '-I', os.path.join(A.fpcsrc, 'tests', 'tstunits'),
           '-D', 'WINDOWS', '-D', 'MSWINDOWS', '-D', 'CPU64'] + \
          (['-M', 'fpc'] if it['suite'] else []) + [src]
    code, out, err = run(cmd, d, timeout=60)
    if code != 0:
        return None, 'gxpascal', (out + err).decode('utf-8', 'replace')
    cfiles = [os.path.join(gen, f) for f in os.listdir(gen) if f.endswith('.c')]
    exe = os.path.join(d, 'prog.exe')
    cmd = [CC] + CFLAGS + ['-I' + os.path.join(ROOT, 'src'), '-I' + gen] + cfiles + \
          ['-L' + os.path.join(NPOUT, 'lib'), '-lnprt', '-lgxrt', '-lbgi'] + SYSLIBS + ['-lm', '-o', exe]
    code, out, err = run(cmd, d, timeout=180)
    if code != 0:
        return None, 'clang', (out + err).decode('utf-8', 'replace')
    return exe, '', ''


def lines(b):
    t = b.replace(b'\r\n', b'\n').decode('latin-1').split('\n')
    t = [s.rstrip() for s in t]
    while t and t[-1] == '':
        t.pop()
    return t


def check(it, inputs):
    base = os.path.join(OUT, it['name'])
    stdin = None
    if it['input']:
        if it['input'].endswith('.out') and '/' not in it['input'] and '\\' not in it['input']:
            stdin = inputs.get(it['input'][:-4])
            if stdin is None:
                return dict(it, result='skip', why='its input ' + it['input'] + ' is missing')
        else:
            with open(where(it['input']), 'rb') as f:
                stdin = f.read()
    fexe, ftext = fpc_build(it, os.path.join(base, 'fpc'))
    if not fexe:
        return dict(it, result='fpc', why='Free Pascal refuses it', text=ftext)
    fcode, fout, _ = run([fexe] + it['args'], os.path.dirname(fexe), stdin)
    if fcode == 'timeout' or (it['suite'] and fcode != 0):
        return dict(it, result='fpc', why=f'under Free Pascal it ends with {fcode}')
    nexe, stage, ntext = np_build(it, os.path.join(base, 'np'))
    res = dict(it, fpcout=fout)
    if not nexe:
        return dict(res, result=stage, why=first_error(ntext), text=ntext)
    ncode, nout, nerr = run([nexe] + it['args'], os.path.dirname(nexe), stdin)
    if ncode != fcode:
        return dict(res, result='diff', why=f'exit code {ncode}, Free Pascal {fcode}',
                    text=nerr.decode('utf-8', 'replace'), npout=nout)
    if nout != fout and lines(nout) != lines(fout):
        return dict(res, result='diff', why='output differs', npout=nout)
    return dict(res, result='pass', why='')


def first_error(text):
    for s in text.splitlines():
        if 'error' in s.lower():
            return s.strip()
    t = text.strip().splitlines()
    return t[0] if t else '?'


# A message without its place and names, to group like refusals
def kind(msg):
    m = re.sub(r'^.*?:\d+(:\d+)?:\s*(error:\s*)?', '', msg)
    m = re.sub(r"'[^']*'", "'X'", m)
    m = re.sub(r'"[^"]*"', '"X"', m)
    m = re.sub(r'\b\d+\b', 'N', m)
    return m[:110]


def main():
    for f in (GXPASCAL, CC, FPC):
        if not os.path.exists(f):
            sys.exit(f'missing: {f}')
    os.environ['GXRT_LOCALE'] = 'en-US'
    os.environ.pop('GXRT_LEAKS', None)
    os.makedirs(OUT, exist_ok=True)
    items = corpus()
    if A.only:
        items = [i for i in items if re.search(A.only, i['name'])]
    results = {}
    inputs = {}
    # programs whose output feeds others go first
    feeders = {i['input'][:-4] for i in items if i['input'] and i['input'].endswith('.out')}
    first = [i for i in items if i['name'] in feeders]
    rest = [i for i in items if i['name'] not in feeders]
    for group in (first, rest):
        with cf.ThreadPoolExecutor(A.jobs) as ex:
            futs = {ex.submit(check, i, inputs): i for i in group}
            for fu in cf.as_completed(futs):
                r = fu.result()
                results[r['name']] = r
                if r.get('fpcout') is not None:
                    inputs[r['name']] = r['fpcout']
                if not r['suite'] or r['result'] in ('pass', 'diff'):
                    print(f"{r['result']:9} {r['name']}  {r.get('why', '')}", flush=True)
    report(items, results)


def report(items, results):
    order = ['pass', 'diff', 'clang', 'gxpascal', 'fpc', 'skip']
    named = [results[i['name']] for i in items if not i['suite']]
    suite = [results[i['name']] for i in items if i['suite']]
    out = []
    for title, rs in (('Programs', named), ("Free Pascal's test suite", suite)):
        if not rs:
            continue
        counted = [r for r in rs if r['result'] not in ('fpc', 'skip')]
        n = {k: sum(1 for r in rs if r['result'] == k) for k in order}
        out.append(f"== {title}: {n['pass']} of {len(counted)} agree with Free Pascal "
                   f"(differ {n['diff']}, refused {n['gxpascal']}, C refused {n['clang']}; "
                   f"left out {n['fpc'] + n['skip']})")
        for k in order:
            for r in sorted((r for r in rs if r['result'] == k), key=lambda r: r['name']):
                if title == 'Programs' or k in ('diff', 'clang'):
                    out.append(f"  {k:9} {r['name']}  {r.get('why', '')}")
        refused = [r for r in rs if r['result'] == 'gxpascal']
        if refused:
            groups = {}
            for r in refused:
                groups.setdefault(kind(r['why']), []).append(r['name'])
            out.append(f'  -- refusals by message ({len(groups)} kinds)')
            for msg, names in sorted(groups.items(), key=lambda g: -len(g[1])):
                out.append(f'  {len(names):5}  {msg}   e.g. {", ".join(sorted(names)[:3])}')
        out.append('')
    with open(os.path.join(OUT, 'report.txt'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(out) + '\n')
    # every refusal with its message (report.txt groups them)
    with open(os.path.join(OUT, 'refused.txt'), 'w', encoding='utf-8') as f:
        for r in sorted((r for r in results.values() if r['result'] in ('gxpascal', 'clang')), key=lambda r: r['name']):
            f.write(f"{r['result']:9} {r['name']}  {r.get('why', '')}\n")
    # every program that agrees, a name a line (report.txt lists the suite's others only), to
    # compare one run with another
    with open(os.path.join(OUT, 'passed.txt'), 'w', encoding='utf-8') as f:
        for r in sorted((r for r in results.values() if r['result'] == 'pass'), key=lambda r: r['name']):
            f.write(r['name'] + '\n')
    print('\n'.join(l for l in out if not l.startswith('  ') or l.startswith('  --') or 'pass' not in l[:12])[:6000])
    print('report:', os.path.join(OUT, 'report.txt'))


if __name__ == '__main__':
    main()
