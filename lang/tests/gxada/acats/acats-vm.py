# Runs the ACATS programs that acats.py built for another system, in that target's VM (vms.py; it must be up), and grades them
#   acats-vm.py TARGET [part/parts] [test ...]
import collections, io, json, os, re, shlex, sys, tarfile, time
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from grade import grade
from vms import VMS, program, runner, ssh
TARGET = sys.argv[1]; REST = sys.argv[2:]
PART = REST.pop(0).split('/') if REST and re.fullmatch(r'\d+/\d+', REST[0]) else ['1', '1']
W = f'D:/claudelocal/gxada/build/acats-{TARGET}'; TOP = 'gxada-acats-' + TARGET
_, _, _, JOBS, LIMIT = VMS[TARGET]
t0 = time.time()
todo = [f for f in sorted(os.listdir(W + '/exe')) if not REST or f in REST]
i, k = int(PART[0]) - 1, int(PART[1]); todo = todo[len(todo) * i // k:len(todo) * (i + 1) // k]
# These use a file that another test left: one at a time, after the rest (and always with that other test)
PAIRS = {'ce2108f': 'ce2108e', 'ce2108h': 'ce2108g', 'ce3112d': 'ce3112c'}
todo = sorted(set(todo) | {PAIRS[t] for t in todo if t in PAIRS})
# This one gives a task switch a millisecond, too little for an emulated processor with other work: alone too
late = [t for t in todo if t in PAIRS or t == 'c974013']
# FreeBSD's stack is up to 1 GB, and the stack overflow tests' small frames all have to be unwound: Linux's size there
ONE = ('ulimit -s 8192; ' if 'freebsd' in TARGET else '') + f'timeout {LIMIT} {runner(TARGET)}../exe/$1 > ../out/$1 2>&1 < /dev/null; echo "exit code $?" >> ../out/$1'
RUN = f'''rm -rf ~/{TOP}; mkdir -p ~/{TOP}/run ~/{TOP}/out; cd ~/{TOP} || exit 9; gzip -dc | tar xf - || exit 9; cd run
echo {shlex.quote(ONE)} > ../one
ls ../exe | grep -vxE '{"|".join([*PAIRS, "c974013"])}' | xargs -P {JOBS} -n 1 sh ../one
for t in {" ".join(late)}; do sh ../one $t; done
true'''
b = io.BytesIO()
with tarfile.open(fileobj=b, mode='w:gz', compresslevel=1) as t:
    for f in todo:
        i = tarfile.TarInfo('exe/' + f); i.mode = 0o755; x = program(TARGET, f'{W}/exe/{f}'); i.size = len(x)
        t.addfile(i, io.BytesIO(x))
p = ssh(TARGET, 'sh -c ' + shlex.quote(RUN), input=b.getvalue())
if p.returncode: sys.exit(f'{p.returncode}: ' + p.stderr.decode()[-2000:])
p = ssh(TARGET, f'cd ~/{TOP}/out && tar cf - . | gzip -1')
R = W + '/results.json'; res = json.load(open(R)); done = {}
with tarfile.open(fileobj=io.BytesIO(p.stdout)) as t:
    for m in t:
        if not m.isfile(): continue
        s = t.extractfile(m).read().decode('latin-1'); n = os.path.basename(m.name)
        done[n] = [grade(n, s, 'TIMEOUT' if s.endswith('exit code 124\n') else 'CRASH'), s[-3000:]]
if set(done) != set(todo): sys.exit(f'no output of {sorted(set(todo) - set(done))[:9]}')
res.update(done); json.dump(res, open(R, 'w'), indent=0)
bad = lambda r: ' '.join(f'{n}:{g}' for n, (g, _) in r.items() if g not in ('PASSED', 'NOT-APPLICABLE', 'BUILT'))
print(f'{TARGET} part {"/".join(PART)}: {len(done)} tests', dict(collections.Counter(g for g, _ in done.values())), f'{time.time() - t0:.0f} s'); print(bad(done))
if PART[0] == PART[1]: print('all:', len(res), dict(collections.Counter(g for g, _ in res.values())), bad(res))
