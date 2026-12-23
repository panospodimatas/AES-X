# GNAT-LLVM's tools compiled by gxAda itself, with its own (corrected) runtime: into build\tools2
import os, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
R = 'D:/claudelocal/gxada'; W = R + '/src/gnat-llvm/llvm-interface'; B = R + '/build/tools2'
env = dict(os.environ, PATH=';'.join([W + '/bin', R + '/build/llvm/bin', R + '/gnat/bin', os.environ['PATH']]))
os.makedirs(B + '/obj', exist_ok=True)
t0 = time.time(); bad = 0
def opts(j): return ['-q', f'-j{j}', '-O2', '-gnatg', f'-gnatec={W}/gnat.adc', f'-aI{W}', f'-aI{W}/obj', f'-aI{W}/gnat_src', '-D', B + '/obj', f'-aO{B}/obj']
def exe_name(a): return a[a.index('-o') + 1]
def run(a):
    p = subprocess.run([W + '/bin/llvm-gnatmake.exe', *a], cwd=B, env=env, capture_output=True, text=True, errors='replace')
    if p.returncode: print(exe_name(a), p.returncode, (p.stdout + p.stderr)[-1500:])
    return p.returncode
T = [('gnatmake', 'gnatmake'), ('gnatbind', 'gnatbind'), ('gcc_wrapper', 'gcc'), ('gnatls', 'gnatls'), ('gnatprep', 'gnatprep'), ('gnatchop', 'gnatchop'), ('gnatkr', 'gnatkr')]
for src, exe in T: bad += run(opts(12) + [src + '.adb', '-o', f'llvm-{exe}.exe', '-largs', W + '/obj/libtools.a']) != 0      # one at a time: they share objects
print(f'{len(T) - bad} of {len(T)} tools, {time.time() - t0:.0f} s'); sys.exit(bad)
