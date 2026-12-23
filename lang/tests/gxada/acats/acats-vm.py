# Runs the Linux x64 ACATS programs that acats.py built, in the Debian 12 VM (which must be up), and grades them
import collections, io, json, os, re, subprocess, sys, tarfile, time
from grade import grade
W = 'D:/claudelocal/gxada/build/acats-linux-x64'
K = ['-i', 'D:/98.VMs/Qemu/x64/Debian12/ssh/id_ed25519', '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=/dev/null', '-o', 'LogLevel=ERROR']
ssh = lambda c, **k: subprocess.run(['ssh', '-p', '2223', *K, 'panos@127.0.0.1', c], capture_output=True, **k)
t0 = time.time()
RUN = r'''
rm -rf ~/gxada-acats; mkdir -p ~/gxada-acats/run ~/gxada-acats/out; cd ~/gxada-acats; tar xzf -; cd run
one() { timeout 60 ../exe/$1 > ../out/$1 2>&1 < /dev/null; echo "exit code $?" >> ../out/$1; }
export -f one
ls ../exe | grep -vxE 'ce2108f|ce2108h|ce3112d' | xargs -P $(nproc) -I{} bash -c 'one {}'
for t in ce2108f ce2108h ce3112d; do [ -f ../exe/$t ] && one $t; done
'''
b = io.BytesIO()
with tarfile.open(fileobj=b, mode='w:gz', compresslevel=1) as t:
    for f in sorted(os.listdir(W + '/exe')):
        i = tarfile.TarInfo('exe/' + f); i.mode = 0o755; i.size = os.path.getsize(f'{W}/exe/{f}')
        t.addfile(i, open(f'{W}/exe/{f}', 'rb'))
p = ssh("bash -c '" + RUN.replace("'", "'\\''") + "'", input=b.getvalue())
if p.returncode not in (0, 1): sys.exit(p.stderr.decode())
p = ssh('cd ~/gxada-acats/out && tar czf - .')
R = W + '/results.json'; res = json.load(open(R)); c = collections.Counter(); bad = []
with tarfile.open(fileobj=io.BytesIO(p.stdout)) as t:
    for m in t:
        if not m.isfile(): continue
        s = t.extractfile(m).read().decode('latin-1'); n = os.path.basename(m.name)
        g = grade(n, s, 'TIMEOUT' if s.endswith('exit code 124\n') else 'CRASH')
        res[n] = [g, s[-3000:]]
for n, (g, _) in res.items():
    c[g] += 1
    if g not in ('PASSED', 'NOT-APPLICABLE'): bad.append(f'{n}:{g}')
json.dump(res, open(R, 'w'), indent=0)
print(len(res), 'tests', dict(c), f'{time.time() - t0:.0f} s'); print(' '.join(bad))
