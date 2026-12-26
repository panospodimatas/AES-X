# ACATS 4.2's class B tests: illegal programs, which the compiler must reject in every marked place and nowhere else.
#   acats_b.py gxada|gnat16 [part/parts] [test ...]       compiles them; then
#   acats_b.py gxada|gnat16 grade                         grades them with the ACAA's own tools (GRADE, SUMMARY)
# ACATS42.ZIP (www.ada-auth.org/acats-files/4.2) is unpacked in SRC. acats.py must have run for windows-x64: its support
# packages are used here. A file is cut into its units (gnatchop -r, which keeps the file's own line numbers) and each
# unit is compiled in the file's order. What gnatchop cannot cut is compiled as one file.
import csv, json, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
SRC = 'D:/claudelocal/gxada/src/acats42/x'; SDK = 'D:/claudelocal/gxada/sdk'; BIN = SDK + '/libexec/bin/'
GCC16 = 'D:/claudelocal/gxada/gnat/bin/'; BUILD = 'D:/claudelocal/gxada/build/acats-b'
WHO = sys.argv[1]; REST = sys.argv[2:]; REF = WHO == 'gnat16'
PART = REST.pop(0).split('/') if REST and re.fullmatch(r'\d+/\d+', REST[0]) else ['1', '1']
W = f'{BUILD}/{WHO}'; WORK = 'D:/claudelocal/gxada/w/b' + ('gnat' if REF else 'x64'); SUP = f'{BUILD}/{WHO}/support'
CC = [GCC16 + 'gcc'] if REF else [BIN + 'llvm-gcc', '--target=x86_64-w64-windows-gnu', f'--RTS={SDK}/rts/windows-x64']
CHOP = GCC16 + 'gnatchop' if REF else BIN + 'llvm-gnatchop'
ENV = dict(os.environ, PATH=((GCC16 if REF else BIN)[:-1] + ';C:/Windows/System32;C:/Windows').replace('/', '\\'))
# -gnatf: every error; -gnatq: go on after syntax errors; -gnatm: no limit
FLAGS = ['-c', '-gnat2012', '-gnatws', '-gnatf', '-gnatq', '-gnatm999999', '-gnatE']


def sh(args, cwd, t=100):
    try:
        p = subprocess.run(args, cwd=cwd, env=ENV, capture_output=True, timeout=t, stdin=subprocess.DEVNULL)
        return p.returncode, (p.stdout + p.stderr).decode('latin-1').replace('\r', '')
    except subprocess.TimeoutExpired:
        return 'timeout', ''


def support():
    """acats.py's support packages, the foundations of 4.2 it lacks, and the .TST files with their macros filled in"""
    if os.path.exists(SUP + '/ok'): return
    os.makedirs(SUP, exist_ok=True); old = f'D:/claudelocal/gxada/build/acats-{"gnat16" if REF else "windows-x64"}/support'
    for f in os.listdir(old):
        if f.endswith(('.ads', '.adb')) and not f.startswith('macros'): shutil.copy(f'{old}/{f}', SUP)
    for f in sorted(os.listdir(SRC + '/SUPPORT')):
        if re.fullmatch(r'F\w{6,7}\.A', f): shutil.copy(f'{SRC}/SUPPORT/{f}', SUP); sh([CHOP, '-w', f], SUP)
    m = W + '/tst'; os.makedirs(m, exist_ok=True)
    for f in ('MACRO.DFS', 'macrosub.exe'): shutil.copy(f'D:/claudelocal/gxada/build/acats-windows-x64/support/{f}', m)
    names = [f for d in os.listdir(SRC) if re.fullmatch('B.', d) for f in os.listdir(f'{SRC}/{d}') if f.endswith('.TST')]
    for f in names: shutil.copy(f'{SRC}/{f[:2]}/{f}', m)
    open(m + '/TSTTESTS.DAT', 'w', newline='\n').write('\n'.join(names) + '\n')
    rc, t = sh([m + '/macrosub.exe'], m); made = [f for f in os.listdir(m) if f.upper().endswith('.ADT')]
    if len(made) != len(names): sys.exit(f'macrosub: {len(made)} of {len(names)}\n{t}')
    open(SUP + '/ok', 'w').close()


def tests():
    """name -> its files, in the order of their names"""
    out = {}
    for d in sorted(os.listdir(SRC)):
        if re.fullmatch(r'B[0-9A-Z]|BX[A-Z]', d):
            for f in sorted(os.listdir(f'{SRC}/{d}')):
                b, e = os.path.splitext(f)
                if e in ('.A', '.ADA', '.AM', '.AU', '.DEP', '.TST'):
                    out.setdefault(b[:7], []).append(f'{W}/tst/{b}.ADT' if e == '.TST' else f'{SRC}/{d}/{f}')
    # .AM (the main program) comes last, as its number says; names without one keep their order
    return out


def stamp(): t = time.time(); return time.strftime('%Y-%m-%d %H:%M:%S', time.gmtime(t)) + f'.{int(t * 100) % 100:02d}'


def one(c):
    n, files = c; d = f'{WORK}/{n}'; ev = []; log = ''
    if os.path.isdir(d): shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    for path in files:
        f = os.path.basename(path); f = os.path.splitext(f)[0] + os.path.splitext(f)[1].upper(); shutil.copy(path, f'{d}/{f}'); whole = False
        adc = d + '/gnat.adc'       # -c: a file's configuration pragmas go here and hold for all its units, and only for them
        if os.path.exists(adc): os.remove(adc)
        rc, t = sh([CHOP, '-c', '-r', '-w', f], d); log += f'== chop {f}\n{t}'
        units = re.findall(r'^\s+(\S+\.ad[sb])$', t, re.M)
        units = [u for u in units if os.path.exists(f'{d}/{u}')]
        if rc: log += f'-- gnatchop: syntax errors, {len(units)} units cut\n'
        if not units or (rc and len(units) == 1): whole = True; units = [f]
        first = []
        for u in units:
            s = open(f'{d}/{u}', encoding='latin-1').read(); m = re.search(r'pragma Source_Reference \((\d+)', s, re.I)
            line = 1 if whole else int(m[1]) if m else 1
            if not whole and u in first: log += f'!! {u} twice\n'
            first.append(u); t0 = stamp()
            rc, t = sh([*CC, *FLAGS, *(['-x', 'ada'] if whole else []), f'-I{SUP}', '-I.', u], d); log += f'== {u} rc {rc}\n{t}'
            ev.append(['CSTART', t0, f, line, 1, '']); bad = 0
            for l in t.splitlines():
                m = re.match(r'(.+?):(\d+):(\d+): (.*)', l)
                if not m or re.match(r'(warning|info|\(style\)|note)', m[4]): continue
                bad += 1; ev.append(['CERR', t0, os.path.basename(m[1]).upper(), int(m[2]), int(m[3]), m[4].replace('"', "'")[:180]])
            crash = 'BUG DETECTED' in t or rc == 'timeout' or (rc and not bad and 'cannot generate code' not in t)
            if crash: log += f'!! crash {u}\n'
            ev.append(['CEND', stamp(), f, '', '', 'with Errors' if bad else 'OK'])
    shutil.rmtree(d, ignore_errors=True)
    return n, ev, log


support(); ALL = tests()
if REST == ['grade']:
    T = BUILD + '/tools'; G = W + '/grade'; os.makedirs(G, exist_ok=True)
    if not os.path.exists(T + '/summary.exe'):
        os.makedirs(T, exist_ok=True)
        for f in ('GRADE', 'GRD_DATA', 'SPECIAL', 'SUMMARY', 'TRACE', 'TST_SUM'): shutil.copy(f'{SRC}/SUPPORT/{f}.A', T); print(sh([BIN + 'llvm-gnatchop', '-w', f + '.A'], T)[1][-200:])
        for p in ('grade', 'summary'):
            rc, t = sh([SDK + '/bin/gxada', '-gnatws', '-gen', f'{T}/gen-{p}', '-o', f'{T}/{p}.exe', f'{T}/{p}.adb'], T, 300)
            if rc: sys.exit(t)
    if not os.path.exists(BUILD + '/summary.csv'):       # the same for both compilers; the tool appends, so a file per thread
        fs = [f for x in ALL.values() for f in x]; k = 12
        def summ(i):
            o = f'{BUILD}/sum{i}.csv'; bad = []
            if os.path.exists(o): os.remove(o)
            for f in fs[i::k]:
                b = open(f, 'rb').read()
                if b'\x1a' in b.rstrip(b'\x1a\r\n'):     # Text_IO on Windows takes Ctrl-Z for the end; two tests have it in a literal
                    os.makedirs(f'{W}/z', exist_ok=True); f = f'{W}/z/{os.path.basename(f)}'; open(f, 'wb').write(b.replace(b'\x1a', b'\x19'))
                rc, t = sh([T + '/summary.exe', f.replace('/', '\\'), o.replace('/', '\\')], T)
                if rc: bad.append((f, t[-300:]))
            return bad
        with ThreadPoolExecutor(k) as ex: bad = [b for r in ex.map(summ, range(k)) for b in r]
        with open(BUILD + '/summary.tmp', 'w', newline='') as o:
            for i in range(k): o.write(open(f'{BUILD}/sum{i}.csv', newline='').read()); os.remove(f'{BUILD}/sum{i}.csv')
        print('summary failed:', bad); os.replace(BUILD + '/summary.tmp', BUILD + '/summary.csv')
    r = json.load(open(W + '/results.json'))
    with open(G + '/trace.csv', 'w', newline='', encoding='latin-1', errors='replace') as o:
        o.write('Event,"Timestamp","Name","Line","Position","Message"\n')
        for n in sorted(r):
            for e, t, f, l, p, m in r[n][0]: o.write(f'{e},"{t}","{f}",{l},{p},"{m}"\n')
    man = os.path.dirname(os.path.abspath(__file__)) + '/class-b-manual.txt'
    shutil.copy(man, G + '/man.txt') if os.path.exists(man) else open(G + '/man.txt', 'w').close()
    rc, t = sh([T + '/grade.exe', 'trace.csv', '../../summary.csv', 'man.txt', f'Class B, {WHO}', '-No_Positions', '-Normal'], G, 300)
    open(G + '/report.txt', 'w', encoding='utf-8').write(t); print(rc, len(r), 'of', len(ALL), 'tests run'); print(t[t.find('=====') if '=====' in t else -3000:]); sys.exit()
todo = [c for c in ALL.items() if not REST or c[0] in REST]
i, k = int(PART[0]) - 1, int(PART[1]); todo = todo[len(todo) * i // k:len(todo) * (i + 1) // k]
t0 = time.time()
with ThreadPoolExecutor(int(os.environ.get('JOBS', 14))) as ex: res = list(ex.map(one, todo))
R = W + '/results.json'; old = json.load(open(R)) if os.path.exists(R) else {}
old.update({n: [e, l] for n, e, l in res}); json.dump(old, open(R, 'w'), indent=0)
print(f'{WHO} part {"/".join(PART)}: {len(res)} tests, {sum("!! crash" in l for _, _, l in res)} crash, {sum("!!" in l for _, _, l in res)} with remarks, {time.time() - t0:.0f} s')
print(' '.join(n for n, _, l in res if '!!' in l))
