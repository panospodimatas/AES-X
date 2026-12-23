# Compiles the Ada runtime for Linux x64 on Windows (its sources: build-rts-linux-x64.sh), with libgnat.gpr's options
import os, subprocess, sys, shutil
from concurrent.futures import ThreadPoolExecutor
R = 'D:/claudelocal/gxada'; T = 'x86_64-linux-gnu'; SR = 'D:/claudelocal/sysroots/linux-x64'
W = R + '/src/gnat-llvm/llvm-interface'; RTS = f'{W}/lib/gnat-llvm/{T}/rts-native'
A = RTS + '/adainclude'; O = RTS + '/obj-static'; L = RTS + '/adalib'
os.makedirs(O, exist_ok=True); os.makedirs(L, exist_ok=True)
BIN = {'clang': R + '/build/llvm/bin/clang.exe', 'llvm-ar': R + '/build/llvm/bin/llvm-ar.exe', 'llvm-gcc': W + '/bin/llvm-gcc.exe'}
env = dict(os.environ, PATH=';'.join([W + '/bin', R + '/build/llvm/bin', R + '/gnat/bin', os.environ['PATH']]))
special = {'a-except': ['-O1', '-g', '-fno-inline', '-fno-toplevel-reorder'], 's-excdeb': ['-g', '-O0'], 's-tasdeb': ['-g', '-O0'],
           's-traceb': ['-g', '-fno-inline', '-fno-optimize-sibling-calls'], 's-assert': ['-g'], 'a-tags': ['-g'],
           's-memory': ['-fno-optimize-sibling-calls'], 'g-debpoo': ['-fno-toplevel-reorder']}
def units(lst):
    names = [x.strip() for x in open(f'{A}/{lst}.lst') if x.strip()]
    have = {n for n in names if os.path.exists(f'{A}/{n}')}
    # a package's body is compiled, or its spec when it has none; a separate body goes with its parent
    out = [n for n in have if n.endswith('.c')]
    for n in have:
        if n.endswith('.ads') and n[:-1] + 'b' not in have: out.append(n)
        if n.endswith('.adb') and 'separate (' not in open(f'{A}/{n}', encoding='latin-1').read(): out.append(n)
    return sorted(set(out))
def comp(n):
    b, e = n.rsplit('.', 1)
    if e == 'c':
        c = [BIN['clang'], '-c', f'--target={T}', f'--sysroot={SR}', '-O2', '-w', f'-I{R}/src/llvm/llvm/include', '-I../include', '-DIN_RTS=1', '-fexceptions', '-DSTANDALONE', '-fPIC', f'-I{A}', f'{A}/{n}', '-o', b + '.o']
    else:
        c = [BIN['llvm-gcc'], '-c', f'--target={T}', f'--RTS={RTS}', '-O2', '-fPIC'] + special.get(b, []) + ['-nostdinc', '-I' + A, '-gnatg', f'{A}/{n}', '-o', b + '.o']
    p = subprocess.run(c, cwd=O, env=env, capture_output=True, text=True, errors='replace')
    return n, p.returncode, (p.stdout + p.stderr)
bad = 0
for lib in ('libgnat', 'libgnarl'):
    u = units(lib)
    with ThreadPoolExecutor(14) as ex: res = list(ex.map(comp, u))
    fail = [r for r in res if r[1]]
    bad += len(fail)
    print(lib, len(u), 'units,', len(fail), 'failed')
    for n, rc, t in fail[:12]: print('  ', n, rc, t.strip()[:400])
    objs = [n.rsplit('.', 1)[0] + '.o' for n, rc, t in res if rc == 0]
    open(f'{O}/{lib}.rsp', 'w').write('\n'.join(objs))
    subprocess.run([BIN['llvm-ar'], 'rcs', f'{L}/{lib}.a.new', f'@{lib}.rsp'], cwd=O, env=env, check=True)
    os.replace(f'{L}/{lib}.a.new', f'{L}/{lib}.a')
    for o in objs:
        ali = f'{O}/{o[:-2]}.ali'
        if os.path.exists(ali):
            dst = f'{L}/{o[:-2]}.ali'
            if os.path.exists(dst): os.chmod(dst, 0o666)
            shutil.copy(ali, dst); os.chmod(dst, 0o444)
sys.exit(1 if bad else 0)
