# ACATS 4 as GCC carries it (the executable tests), with gxAda, following GCC's acats-4/run_all.sh
#   (gnat16: the same with GCC's GNAT 16.1 on Windows, for comparison)
#   acats.py TARGET [part/parts] [test ...]     windows-x64, windows-x86: builds and runs; others: builds, then acats-vm.py runs
# Part 1/3, 2/3, 3/3 cut a run into pieces. A test's outcome is ACATS's own report: PASSED, NOT-APPLICABLE,
# TENTATIVELY PASSED (needs a person to look), FAILED; or BUILD, TIMEOUT, CRASH here.
# ACATS_FLAGS in the environment ("-g -O0"): the tests built with those instead of -O2, in folders of their own.
import collections, json, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from grade import grade
SRC = 'D:/claudelocal/gxada/src/acats'; SDK = 'D:/claudelocal/gxada/sdk'; BIN = SDK + '/libexec/bin/'
TARGET = sys.argv[1]; REST = sys.argv[2:]
PART = REST.pop(0).split('/') if REST and re.fullmatch(r'\d+/\d+', REST[0]) else ['1', '1']
W = f'D:/claudelocal/gxada/build/acats-{TARGET}'; FLAGS = os.environ.get('ACATS_FLAGS', '-O2').split(); OTHER = '' if FLAGS == ['-O2'] else ''.join(FLAGS)
W += OTHER; SUP = W + '/support'
# windows-x64 -> w, linux-x64 -> l, windows-x86 -> wx86...
WORK = 'D:/claudelocal/gxada/w/' + (TARGET[0] + TARGET.partition('-')[2].replace('x64', '') if TARGET != 'gnat16' else 'gnat')      # short: some units have 200-letter names, and paths stop at 260
WORK += OTHER.replace('-', '')
REF = TARGET == 'gnat16'; GCC16 = 'D:/claudelocal/gxada/gnat/bin/'
CFG = [l.split(' = ', 1) for l in open(f'{SDK}/targets/{"windows-x64" if REF else TARGET}.cfg', encoding='utf-8').read().splitlines() if ' = ' in l and l[0] != '#']
get = lambda k: [v.strip().replace('${home}', SDK) for a, v in CFG if a.strip() == k]
TRIPLE = get('triple')[0]; SYS = get('sysroot')[0]; EXE = (get('suffix') or [''])[0]
WIN = REF or 'windows' in TARGET; HERE_RUNS = WIN and 'arm64' not in TARGET
ENV = dict(os.environ, PATH=((GCC16 if REF else BIN)[:-1] + ';C:/Windows/System32;C:/Windows').replace('/', '\\'))
BITS = 32 if TARGET.endswith(('-x86', '-x32', '-arm32', '-riscv32')) else 64; BIGGEST = 2 ** (127 if BITS == 64 else 63)
RTS = f'--RTS={SDK}/rts/{TARGET}'
flags = lambda f: [l.strip() for l in open(f'{SRC}/{f}') if l.strip() and l[0] != '#']
ELAB, STACK = flags('elabd.lst'), flags('stackcheck.lst')
CEXT = {'cxb3004': ['cxb30040'], 'cxb3006': ['cxb30060'], 'cxb3013': ['cxb30130', 'cxb30131'], 'cxb3017': ['cxb30170'],
        'cxb3018': ['cxb30180'], 'cxb3023': ['cxb30230'], 'cxb3024': ['cxb30240']}
OMIT = {'ca1020e': ['ca1020e_func1.adb', 'ca1020e_func2.adb', 'ca1020e_proc1.adb', 'ca1020e_proc2.adb'],
        'ca14028': ['ca14028_func2.ads', 'ca14028_func3.ads', 'ca14028_proc1.ads', 'ca14028_proc3.ads']}


def sh(args, cwd, t=100):
    try:
        p = subprocess.run(args, cwd=cwd, env=ENV, capture_output=True, timeout=t, stdin=subprocess.DEVNULL)
        return p.returncode, (p.stdout + p.stderr).decode('latin-1')
    except subprocess.TimeoutExpired as e:
        return 'timeout', ((e.stdout or b'') + (e.stderr or b'')).decode('latin-1')


def build(main, cwd, flags, objs=(), inc=()):
    """gnatmake + gnatbind + clang, as gxada does; gives (rc, text)"""
    b = os.path.splitext(main)[0]
    text = ''
    if REF: return sh([GCC16 + 'gnatmake', '-q', '-f', *[f'-I{i}' for i in inc], main, '-cargs', *flags, '-largs', *objs, '-Wl,--stack=0x2000000'], cwd)
    rc, t = sh([BIN + 'llvm-gnatmake', '-q', '-c', '-f', RTS, *[f'-I{i}' for i in inc], main, '-cargs', f'--target={TRIPLE}', *flags], cwd); text += t
    if rc: return rc, text
    rc, t = sh([BIN + 'llvm-gnatbind', RTS, *[f'-I{i}' for i in inc], '-x', '-O=objs.txt', '-K', '-o', f'b__{b}.adb', b + '.ali'], cwd); text += t
    if rc: return rc, text
    opts = [l.strip() for l in t.splitlines() if l.strip() and l.strip() != 'LINKER OPTION LIST']
    rc, t = sh([BIN + 'llvm-gcc', '-c', f'--target={TRIPLE}', RTS, '-gnatA', '-gnatWb', '-gnatiw', '-gnatws', f'b__{b}.adb', '-o', f'b__{b}.o'], cwd); text += t
    if rc: return rc, text
    o = [l.strip() for l in open(cwd + '/objs.txt') if l.strip()]
    rc, t = sh([BIN + 'clang', f'--target={TRIPLE}', f'--sysroot={SYS}', '-fuse-ld=lld', '-o', b + EXE, f'b__{b}.o', *o, *objs, *opts, *get('link')], cwd)
    return rc, text + t


def support():
    """The support packages, once"""
    if os.path.exists(SUP + '/ok'): return
    os.makedirs(SUP, exist_ok=True); os.makedirs(W + '/run', exist_ok=True)
    sub = lambda s: (s.replace('ACATS4GNATDIR', W).replace('ACATS4GNATBIT', str(BITS)).replace('ACATS4GNATINSN', 'nop')
                     .replace('ACATS4GNATMAXINT', str(BIGGEST - 1)).replace('ACATS4GNATMININT', str(-BIGGEST)))
    for f in os.listdir(SRC + '/support'):
        if f.endswith(('.a', '.ada', '.tst')):
            s = open(f'{SRC}/support/{f}', encoding='latin-1', newline='').read()
            if f == 'impdef.a':
                s = sub(s)
                if 'arm' in TARGET or 'riscv' in TARGET:     # emulated here: GCC's copy gives a task switch 1 ms, "may be too small"
                    s, n = re.subn(r'\b(Minimum_Task_Switch|Switch_To_New_Task) : constant Duration := 0\.001;', r'\1 : constant Duration := 0.1;', s); assert n == 2
                    b = 'Clear_Ready_Queue : constant Duration := 0.1;'; assert s.count(b) == 1; s = s.replace(b, b.replace('0.1', '0.5'))      # five times as long, as its comment says
                if WIN:     # as its comments ask: Windows ignores the case of file names
                    a = 'return Left = Right;'; assert s.count(a) == 1
                    s = s.replace(a, 'return Ada.Characters.Handling.To_Lower (Left) = Ada.Characters.Handling.To_Lower (Right);')
                    a = 'package body ImpDef is'; assert s.count(a) == 1
                    s = s.replace(a, 'with Ada.Characters.Handling;\n' + a)
            open(f'{SUP}/{f}', 'w', encoding='latin-1', newline='').write(s)
    macros = {}
    text = sub(open(SRC + '/support/macro.dfs', encoding='latin-1').read())
    for l in text.splitlines():
        if l and not l.startswith('--') and not l[0].isspace():
            k, _, v = l.partition(' '); macros[k] = v.strip()
    # MACROSUB: $NAME in the .tst files. BIG_ID and the like have generated values, so ACATS's own program does it
    shutil.copytree(SRC + '/tests', W + '/tests', dirs_exist_ok=True)
    open(SUP + '/MACRO.DFS', 'w', encoding='latin-1', newline='\n').write(text)
    open(SUP + '/TSTTESTS.DAT', 'w', encoding='latin-1', newline='\n').write(sub(open(SRC + '/support/tsttests.dat', encoding='latin-1').read()))
    chop = [f for f in sorted(os.listdir(SUP)) if f.endswith(('.a', '.ada'))]
    log = sh([BIN + 'llvm-gnatchop', '-w', *chop], SUP)[1]
    rc, t = sh([SDK + '/bin/gxada', '-gnatws', '-gen', W + '/gen-macrosub', '-o', SUP + '/macrosub.exe', SUP + '/macrosub.adb'], SUP); log += t
    if rc: sys.exit('macrosub: ' + t)
    rc, t = sh([SUP + '/macrosub.exe'], SUP); log += t
    adt = [f for f in os.listdir(SUP) if f.lower().endswith('.adt')]
    if adt: log += sh([BIN + 'llvm-gnatchop', '-w', *adt], SUP)[1]
    for d in ('cd', 'cxb'):
        for f in os.listdir(f'{SRC}/tests/{d}'):
            if f.endswith('.c'):
                rc, t = sh([BIN + 'clang', '-c', f'--target={TRIPLE}', f'--sysroot={SYS}', *get('c'), '-O2', '-w', f'{SRC}/tests/{d}/{f}', '-o', f'{SUP}/{f[:-2]}.o'], SUP); log += t
    for e in ('.ads', '.adb'):
        rc, t = sh([*([GCC16 + 'gnatmake'] if REF else [BIN + 'llvm-gnatmake', RTS]), '-q', '-c', '-k', '-j12', '-gnatws', *[f for f in sorted(os.listdir(SUP)) if f.endswith(e) and not f.startswith('macros')], '-cargs', *([] if REF else [f'--target={TRIPLE}']), *FLAGS, '-gnato', '-gnatE', '-gnatws'], SUP); log += t
    open(W + '/support.log', 'w', encoding='utf-8').write(log)
    for f in ('report.o', 'impdef.o', 'tctouch.o', 'report.ali'):
        if not os.path.exists(f'{SUP}/{f}'): sys.exit(f'no {f}: see {W}/support.log')
    print('left unexpanded:', [f for f in os.listdir(W + '/tests/a') if f.endswith('.adt')][:3], 'macros', len(macros))
    open(SUP + '/ok', 'w').close()


def tests():
    out = []
    for ch in sorted(os.listdir(W + '/tests')):
        names = {f[:7] for f in os.listdir(f'{W}/tests/{ch}') if f.lower().endswith(('.a', '.ada', '.adt', '.am', '.dep')) and os.path.isfile(f'{W}/tests/{ch}/{f}')}
        out += [(ch, n) for n in sorted(names) if n != 'templat']
    return out


def one(c):
    ch, n = c; src = f'{W}/tests/{ch}'; d = f'{WORK}/{n}'
    if os.path.isdir(d): shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    fs = sorted(f'{src}/{f}' for f in os.listdir(src) if f.startswith(n) and f.lower().endswith(('.a', '.ada', '.adt', '.am', '.dep')))
    rc, log = sh([BIN + 'llvm-gnatchop', '-c', '-w', *fs], d)
    for f in OMIT.get(n, ()):
        if os.path.exists(f'{d}/{f}'): os.remove(f'{d}/{f}')
    have = sorted(os.listdir(d))
    mains = [f for p in (r'[a-z]\.adb', r'[0-9]\.adb', r'.*m\.adb', r'\.adb') for f in have if re.fullmatch(n + p, f)]
    if not mains: return n, 'BUILD', log + '\nno main'
    main = mains[-1]
    fl = [*FLAGS, '-gnatws', '-gnat2012'] + (['-gnatE'] if n in ELAB else []) + (['-fstack-check'] if n in STACK else [])
    rc, t = build(main, d, fl, [f'{SUP}/{o}.o' for o in CEXT.get(n, ())], [SUP]); log += t
    if rc: return n, 'BUILD', log
    exe = f'{d}/{main[:-4]}{EXE}'
    if not HERE_RUNS:
        os.makedirs(W + '/exe', exist_ok=True); os.replace(exe, f'{W}/exe/{n}'); shutil.rmtree(d, ignore_errors=True)
        return n, 'BUILT', log
    rc, t = sh([exe], W + '/run', 60)
    if rc == 'timeout': return n, 'TIMEOUT', t
    g = grade(n, t)
    if g in ('PASSED', 'NOT-APPLICABLE'): shutil.rmtree(d, ignore_errors=True)
    return n, g, t + (f'\nexit code {rc}' if g == 'CRASH' else '')


t0 = time.time(); support()
if REST == ['support']: sys.exit(print(f'support ready, {time.time() - t0:.0f} s'))
if REST == ['list']: sys.exit(print(len(tests())))
todo = tests()
if REST: todo = [c for c in todo if c[1] in REST]
i, k = int(PART[0]) - 1, int(PART[1]); todo = todo[len(todo) * i // k:len(todo) * (i + 1) // k]
# Tests that use another test's files stay in order, in one thread
PAIRS = {'ce2108f': 'ce2108e', 'ce2108h': 'ce2108g', 'ce3112d': 'ce3112c'}
late = [c for c in todo if c[1] in PAIRS]; first = [c for c in todo if c[1] not in PAIRS]
with ThreadPoolExecutor(int(os.environ.get('JOBS', 14))) as ex: res = list(ex.map(one, first))
res += [one(c) for c in late]
R = W + '/results.json'; old = json.load(open(R)) if os.path.exists(R) else {}
old.update({n: [g, t[-3000:]] for n, g, t in res}); json.dump(old, open(R, 'w'), indent=0)
c = collections.Counter(g for _, g, _ in res)
print(f'{TARGET} part {"/".join(PART)}: {len(res)} tests, {dict(c)}, {time.time() - t0:.0f} s')
print(' '.join(f'{n}:{g}' for n, g, _ in res if g not in ('PASSED', 'NOT-APPLICABLE', 'BUILT')))
