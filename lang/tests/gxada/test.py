# gxada's tests: test.py [linux] [vm] [target ...]   (windows-x64 and linux-x64, and the targets named)
#   only: just the targets named
#   linux: also runs the Linux x64 programs, in the Debian 12 VM; vm: also those of the targets named (vms.py; VMs must be up)
import os, re, shlex, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import boxes, gemx_play
from vms import LIBRARIES, MUSL, VMS, program, runner, send, ssh
HERE = os.path.dirname(os.path.abspath(__file__))
GX = 'D:/claudelocal/gxada/sdk/bin/gxada.exe'
# Nothing of the other toolchains on the PATH: gxada must do with its own folder
ENV = dict(os.environ, PATH=r'C:\Windows\System32;C:\Windows')
OUT = tempfile.mkdtemp(prefix='gxada-', dir='D:/claudelocal/gxada/build')
PROGS = {'hello': ('t1_hello/hello.adb', []), 'generics': ('t2_generics/gen.adb', []), 'exceptions': ('t3_exceptions/exc.adb', ['-gnata']),
         'controlled': ('t4_controlled/ctlmain.adb', []), 'tasks': ('t5_tasks/tsk.adb', []), 'environment': ('t8_environment/envs.adb', []), 'overflow': ('t22_overflow/overflow.adb', []), 'stack': ('t10_stack/stack.adb', []), 'cases': ('t12_cases/cases.adb', []), 'alias': ('t13_alias/alias.adb', []), 'limwith': ('t14_limwith/limwith.adb', []), 'bounds': ('t11_bounds/bounds.adb', []), 'nested': ('t21_nested/nested.adb', []), 'contracts': ('t23_contracts/contracts.adb', ['-gnata']), 'cfile': ('t7_cfile/withc.adb', [HERE + '/t7_cfile/twice.c'])}
WINDOWS_ONLY = {'stdcall': ('t20_stdcall/stdc.adb', [])}
# Programs with windows: each in a folder of its own, AESXCL's files beside it; the script presses their buttons
def slower(script, target):      # RISC-V is emulated here: three times the script's waits, as AES-X's own tests
    return re.sub(r'wait:(\d+)', lambda m: f'wait:{int(m[1]) * 3}', script) if 'riscv' in target else script


DIALOGS = 'wait:400;dlg:6;clickw:50,22;wait:300;dlg:1;clickw:140,22;wait:300;clickw:230,22;wait:900;close'
FORMS = {'controls': ('t15_controls/controls.adb', '', ()), 'formfile': ('t16_forms/formfile.adb', '', ('t16_forms/main.xfm',)),
         'posting': ('t17_posting/posting.adb', '', ()), 'members': ('', '', ()), 'dialogs': ('t19_dialogs/dialogs.adb', DIALOGS, ()),
         'events': ('t24_events/events.adb', 'wait:1500;type:a;wait:1500;type:b;wait:1500;type:c;wait:1500;type:d', ())}
RUNS = lambda target: target in ('windows-x64', 'windows-x86')      # the others' programs are only built here
def gx(*a, exe=GX, cwd=OUT):
    p = subprocess.run([exe, *a], cwd=cwd, env=ENV, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=100)
    return p.returncode, p.stdout + p.stderr
def run(exe):
    p = subprocess.run([exe], env=ENV, capture_output=True, text=True, timeout=60)
    return p.returncode, p.stdout.strip()
def prog(name, target, *opts):
    src, extra = (PROGS | WINDOWS_ONLY)[name]; tag = f'{name}-{target}{"".join(opts)}'
    exe = f'{OUT}/{tag}' + ('.exe' if 'windows' in target else '')
    rc, t = gx('-T', target, *opts, *extra, '-gen', f'{OUT}/gen/{tag}', '-o', exe, f'{HERE}/{src}')
    if rc: return False, t[-500:]
    if RUNS(target):
        rc, t = run(exe); return rc == 0 and t.startswith('PASS'), t
    return open(exe, 'rb').read(4)[:2] in (b'\x7fE', b'MZ'), 'built'
def form(name, target, *opts):
    src, script, files = FORMS[name]; tag = f'{name}-{target}{"".join(opts)}'; d = f'{OUT}/w/{tag}'
    os.makedirs(d); src = f'{HERE}/{src}'
    if name == 'members':       # written now, from the units as they are
        os.makedirs(d + '-src'); src = d + '-src/every.adb'
        subprocess.run([sys.executable, HERE + '/t18_members/make.py', os.path.dirname(os.path.dirname(GX)) + '/aesxcl/ada', src], check=True)
    for f in files: shutil.copy(f'{HERE}/{f}', d)
    exe = f'{d}/{name}' + ('.exe' if 'windows' in target else '')
    rc, t = gx('-T', target, '-console', *opts, '-gen', f'{OUT}/gen/{tag}', '-o', exe, src)
    if rc or t: return False, t[-900:]
    if not RUNS(target): return os.path.exists(exe) and (target.startswith('gemx') or os.path.exists(d + ('/aesxcl.dll' if 'windows' in target else '/libaesxcl.so'))), 'built'
    clip = target == 'windows-x64' and not opts      # the PC's one clipboard: only one program may try it
    rc, t, again = boxes.run([exe], d, dict(ENV, **({'AESW_INJECT': script} if script else {}), **({'CLIPBOARD_TEST': '1'} if clip else {})))
    if again: print(f'note: {tag}: {again} message box(es) clicked again (boxes.py)')
    return rc == 0 and 'PASS' in t, f'{rc}: {t}'
def generated():
    t = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'src', 'gxada', 'tools')
    r = [subprocess.run([sys.executable, f'{t}/{f}', '-check'], capture_output=True, text=True) for f in ('make-raw.py', 'make-controls.py')]
    return all(x.returncode == 0 for x in r), str([x.stdout + x.stderr for x in r])
def write(p, s):
    os.makedirs(os.path.dirname(p), exist_ok=True); open(p, 'w', encoding='utf-8', newline='\n').write(s); return p
def errors():
    f = write(OUT + '/bad/bad.adb', 'procedure Bad is\nbegin\n   Y := 1;\nend Bad;\n'); rc, t = gx(f)
    return rc == 1 and re.search(r'^[A-Za-z]:.*bad\.adb:3:0?4: error: ', t, re.M) is not None, t
def refused():
    f = HERE + '/t23_contracts/refused.ads'; want = {i for i, l in enumerate(open(f, encoding='utf-8'), 1) if '-- ERROR' in l}
    p = subprocess.run([os.path.dirname(os.path.dirname(GX)) + '/libexec/bin/llvm-gcc', '--target=x86_64-w64-windows-gnu', f'--RTS={os.path.dirname(os.path.dirname(GX))}/rts/windows-x64', '-c', '-gnatc', '-gnatf', '-gnatws', f], cwd=OUT, env=ENV, capture_output=True, text=True, timeout=100)
    got = {int(n) for n in re.findall(r'^refused\.ads:(\d+):', p.stdout + p.stderr, re.M)}
    return got == want, f'wanted {sorted(want)}, got {p.stdout + p.stderr}'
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
def vm_run(target):
    fs = [f'{n}-{target}' for n in PROGS]; top = '/tmp/gxada-progs-' + target
    ssh(target, f'rm -rf {top}; mkdir {top}', check=True)
    if target in MUSL:
        for f in fs: b = program(target, f'{OUT}/{f}'); open(f'{OUT}/{f}', 'wb').write(b)
    send(target, [f'{OUT}/{f}' for f in fs], top + '/')
    p = ssh(target, f'cd {top}; for f in {" ".join(fs)}; do chmod +x $f; echo "$f: "; timeout {VMS[target][4]} {runner(target)}./$f; done', text=True)
    return p.stdout.count('PASS') == len(fs) and 'FAIL' not in p.stdout, p.stdout + p.stderr
def vm_forms(target):
    top = '/tmp/gxada-forms-' + target; first = f'{OUT}/w/controls-{target}'
    ssh(target, f'rm -rf {top}; mkdir {top}', check=True)
    more = [f'{OUT}/w/{n}-{target}/{n}' for n in FORMS if n != 'controls'] + [f'{HERE}/{f}' for x in FORMS.values() for f in x[2]]
    send(target, [*(f'{first}/{x}' for x in os.listdir(first)), *more], top + '/')
    if target.startswith('gemx'):                           # one screen: one after the other
        t = ''
        for n, x in FORMS.items():
            with ThreadPoolExecutor(1) as ex:
                f = ex.submit(ssh, target, f'cd {top}; chmod +x {n}; AXTRACE=1 GEMTRACE=1 timeout {VMS[target][4]} ./{n} >{n}.out 2>&1; grep -a "PASS\\|FAIL\\|raised" {n}.out || echo "FAIL {n}: nothing"', text=True, encoding='utf-8')
                if x[1]:
                    try: gemx_play.play(target, f'{top}/{n}.out', x[1])
                    except Exception as e: t += f'FAIL {n}: {e}\n'
                t += f.result().stdout
        return t.count('PASS') == len(FORMS) and 'FAIL' not in t, t
    go = ' '.join(f'''(AESW_INJECT="{slower(x[1], target)}"; [ "$AESW_INJECT" ] && export AESW_INJECT; {LIBRARIES.get(target, "")} timeout {VMS[target][4]} $X ./{n} >{n}.out 2>&1) &''' for n, x in FORMS.items())
    # each window program on a screen of its own (xvfb-run: Debian), or all on one (the BSDs)
    screen = '''PATH=$PATH:/usr/X11R7/bin:/usr/local/bin; X="xvfb-run -a"; if ! command -v xvfb-run >/dev/null; then X=; Xvfb :19 >/dev/null 2>&1 & S=$!; export DISPLAY=:19; sleep 5; fi'''
    run = f'''cd {top}; chmod +x {" ".join(FORMS)}; {screen}; {go} for f in {" ".join(FORMS)}; do while [ ! -s $f.done ]; do sleep 1; done; done; [ "$S" ] && kill $S; cat *.out'''.replace('.out 2>&1) &', '.out 2>&1; echo $? >DONE) &')
    for n in FORMS: run = run.replace(f'>{n}.out 2>&1; echo $? >DONE', f'>{n}.out 2>&1; echo $? >{n}.done')
    p = ssh(target, 'sh -c ' + shlex.quote(run), text=True, encoding='utf-8')
    return p.stdout.count('PASS') == len(FORMS) and 'FAIL' not in p.stdout, p.stdout + p.stderr
MORE = [a for a in sys.argv[1:] if '-' in a]
cases = {f'{n} {t} {" ".join(o)}': (lambda n=n, t=t, o=o: prog(n, t, *o)) for n in PROGS for t, o in (('windows-x64', []), ('windows-x64', ['-g']), ('linux-x64', []), *((m, o) for m in MORE for o in ([], ['-g'])))}
def linkopt():
    subprocess.run(['D:/claudelocal/gxada/sdk/libexec/bin/clang.exe', '--target=x86_64-w64-windows-gnu', '-c', HERE + '/t7_cfile/twice.c', '-o', OUT + '/twice.o'], check=True)
    rc, t = gx('-gen', OUT + '/gen/lopt', '-o', OUT + '/lopt.exe', HERE + '/t9_linker_options/lopt.adb')
    return rc == 0 and run(OUT + '/lopt.exe') == (0, 'PASS linker options'), t
cases |= {f'stdcall {t} {" ".join(o)}': (lambda t=t, o=o: prog('stdcall', t, *o)) for t in ('windows-x64', *(m for m in MORE if 'windows' in m)) for o in ([], ['-O2'])}
cases |= {f'window: {n} {t} {" ".join(o)}': (lambda n=n, t=t, o=o: form(n, t, *o)) for n in FORMS for t, o in (('windows-x64', []), ('windows-x64', ['-g']), ('linux-x64', []), *((m, o) for m in MORE for o in ([], ['-g'])))}
cases |= {'generated units up to date': generated, 'errors': errors, 'contracts refused': refused, 'pragma Linker_Options': linkopt, 'usage': usage, 'greek folder, changed unit': greek, 'gxAda in another folder': moved, 'no extra DLLs': dlls}
def one(k):
    try: ok, t = cases[k]()
    except Exception as e: ok, t = False, repr(e)
    return k, ok, t
if 'only' in sys.argv: cases = {k: f for k, f in cases.items() if any(f' {m} ' in k + ' ' for m in MORE)}
with ThreadPoolExecutor(6) as ex: res = list(ex.map(one, cases))
UP = (['linux-x64'] if 'linux' in sys.argv else []) + ([m for m in MORE if m in VMS] if 'vm' in sys.argv else [])
for t in UP:
    for k, f in ((f'{t} programs in the VM', vm_run), *([] if t in MUSL else [(f'{t} windows in the VM', vm_forms)])): cases[k] = lambda f=f, t=t: f(t); res.append(one(k))
for k, ok, t in res: print('ok  ' if ok else 'FAIL', k, '' if ok else f'\n     {t}')
print(sum(r[1] for r in res), 'of', len(res), '-', OUT)
