# gxada's tests: test.py [linux]   (linux: also runs the Linux x64 programs, in the Debian 12 VM, which must be up)
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
GX = 'D:/claudelocal/gxada/sdk/bin/gxada.exe'
# Nothing of the other toolchains on the PATH: gxada must do with its own folder
ENV = dict(os.environ, PATH=r'C:\Windows\System32;C:\Windows')
OUT = tempfile.mkdtemp(prefix='gxada-', dir='D:/claudelocal/gxada/build')
PROGS = {'hello': ('t1_hello/hello.adb', []), 'generics': ('t2_generics/gen.adb', []), 'exceptions': ('t3_exceptions/exc.adb', ['-gnata']),
         'controlled': ('t4_controlled/ctlmain.adb', []), 'tasks': ('t5_tasks/tsk.adb', []), 'environment': ('t8_environment/envs.adb', []), 'stack': ('t10_stack/stack.adb', []), 'cases': ('t12_cases/cases.adb', []), 'alias': ('t13_alias/alias.adb', []), 'limwith': ('t14_limwith/limwith.adb', []), 'bounds': ('t11_bounds/bounds.adb', []), 'cfile': ('t7_cfile/withc.adb', [HERE + '/t7_cfile/twice.c'])}
def gx(*a, exe=GX, cwd=OUT):
    p = subprocess.run([exe, *a], cwd=cwd, env=ENV, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=100)
    return p.returncode, p.stdout + p.stderr
def run(exe):
    p = subprocess.run([exe], env=ENV, capture_output=True, text=True, timeout=60)
    return p.returncode, p.stdout.strip()
def prog(name, target, *opts):
    src, extra = PROGS[name]; tag = f'{name}-{target}{"".join(opts)}'
    exe = f'{OUT}/{tag}' + ('.exe' if 'windows' in target else '')
    rc, t = gx('-T', target, *opts, *extra, '-gen', f'{OUT}/gen/{tag}', '-o', exe, f'{HERE}/{src}')
    if rc: return False, t[-500:]
    if 'windows' in target:
        rc, t = run(exe); return rc == 0 and t.startswith('PASS'), t
    return open(exe, 'rb').read(4) == b'\x7fELF', 'built'
def write(p, s):
    os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'w', encoding='utf-8', newline='\n').write(s); return p
def errors():
    f = write(OUT + '/bad/bad.adb', 'procedure Bad is\nbegin\n   Y := 1;\nend Bad;\n'); rc, t = gx(f)
    return rc == 1 and re.search(r'^[A-Za-z]:.*bad\.adb:3:0?4: error: ', t, re.M) is not None, t
def usage():
    r = [gx(), gx('-T', 'nowhere', f'{HERE}/t1_hello/hello.adb'), gx(OUT + '/none.adb'), gx('-zz')]
    return all(x[0] == 2 and 'gxada' in x[1] for x in r), str(r)
def greek():
    d = OUT + '/Φάκελος με κενά'
    f = write(d + '/main.adb', 'with Ada.Text_IO; with Pack;\nprocedure Main is\nbegin\n   Ada.Text_IO.Put_Line (Pack.S);\nend Main;\n')
    write(d + '/pack.ads', 'package Pack is\n   S : constant String := "PASS one";\nend Pack;\n')
    rc, t = gx(f)
    if rc: return False, t
    a = run(d + '/main.exe')
    write(d + '/pack.ads', 'package Pack is\n   S : constant String := "PASS other";\nend Pack;\n')   # a change must be seen
    rc, t = gx(f)
    b = run(d + '/main.exe') if rc == 0 else t
    return a == (0, 'PASS one') and b == (0, 'PASS other'), (a, b)
def moved():
    d = OUT + '/gx Ada αλλού'; os.makedirs(d)
    for x in os.listdir(os.path.dirname(os.path.dirname(GX))):
        subprocess.run(['cmd', '/c', 'mklink', '/J', os.path.join(d, x).replace('/', '\\'), os.path.join(os.path.dirname(os.path.dirname(GX)), x).replace('/', '\\')], capture_output=True)
    rc, t = gx('-gen', OUT + '/gen/moved', '-o', OUT + '/moved.exe', f'{HERE}/t5_tasks/tsk.adb', exe=d + '/bin/gxada.exe')
    return rc == 0 and run(OUT + '/moved.exe') == (0, 'PASS tasks'), t
def dlls():
    prog('hello', 'windows-x64', '-O2'); b = open(OUT + '/hello-windows-x64-O2.exe', 'rb').read()
    names = {m.decode().lower() for m in re.findall(rb'[A-Za-z0-9_\-+.]+\.dll', b, re.I)}
    return not any(n.startswith(('libg', 'libstd', 'libwinp')) for n in names), names
def linux_run():
    k = ['-i', 'D:/98.VMs/Qemu/x64/Debian12/ssh/id_ed25519', '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=/dev/null', '-o', 'LogLevel=ERROR', '-o', 'ConnectTimeout=10']
    fs = [f'{n}-linux-x64' for n in PROGS]
    subprocess.run(['scp', '-P', '2223', *k, *fs, 'panos@127.0.0.1:/tmp/'], cwd=OUT, check=True, capture_output=True)
    p = subprocess.run(['ssh', '-p', '2223', *k, 'panos@127.0.0.1', 'cd /tmp; for f in ' + ' '.join(fs) + '; do chmod +x $f; timeout 60 ./$f; done'], capture_output=True, text=True)
    return p.stdout.count('PASS') == len(fs) and 'FAIL' not in p.stdout, p.stdout + p.stderr
cases = {f'{n} {t} {" ".join(o)}': (lambda n=n, t=t, o=o: prog(n, t, *o)) for n in PROGS for t, o in (('windows-x64', []), ('windows-x64', ['-g']), ('linux-x64', []))}
def linkopt():
    subprocess.run(['D:/claudelocal/gxada/sdk/libexec/bin/clang.exe', '--target=x86_64-w64-windows-gnu', '-c', HERE + '/t7_cfile/twice.c', '-o', OUT + '/twice.o'], check=True)
    rc, t = gx('-gen', OUT + '/gen/lopt', '-o', OUT + '/lopt.exe', HERE + '/t9_linker_options/lopt.adb')
    return rc == 0 and run(OUT + '/lopt.exe') == (0, 'PASS linker options'), t
cases |= {'errors': errors, 'pragma Linker_Options': linkopt, 'usage': usage, 'greek folder, changed unit': greek, 'gxAda in another folder': moved, 'no extra DLLs': dlls}
def one(k):
    try: ok, t = cases[k]()
    except Exception as e: ok, t = False, repr(e)
    return k, ok, t
with ThreadPoolExecutor(6) as ex: res = list(ex.map(one, cases))
if 'linux' in sys.argv: cases['linux x64 programs in the VM'] = linux_run; res.append(one('linux x64 programs in the VM'))
for k, ok, t in res: print('ok  ' if ok else 'FAIL', k, '' if ok else f'\n     {t}')
print(sum(r[1] for r in res), 'of', len(res), '-', OUT)
