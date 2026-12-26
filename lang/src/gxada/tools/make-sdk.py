# gxAda's folder, ready to use: D:\claudelocal\gxada\sdk
#   bin\gxada.exe         the command (gxada.adb, built with gxAda itself)
#   libexec\bin           GNAT-LLVM's tools, clang, lld, llvm-ar; libexec\lib\clang: clang's own headers
#   rts\<target>          the Ada runtime library of each target
#   targets\<target>.cfg  how to compile and link for it
#   lsp                   AdaCore's Ada Language Server, for editors (when its release is in dl\als)
#   mingw                 Windows' headers and libraries for x64 (from the GNAT archive)
#   mingw-llvm            the same for x86 and arm64 (from llvm-mingw)
#   aesxcl\ada            AESXCL for Ada; aesxcl\<target>: its units of that target (ada), what programs link with (lib)
#                         and what goes beside them (run) -- tools\build-aesxcl.py makes the last two
# Folders are updated in place; nothing outside sdk is written.
import re, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
R = 'D:/claudelocal/gxada'
W = R + '/src/gnat-llvm/llvm-interface'
SDK = R + '/sdk'
MINGW = 'D:/claudelocal/llvm-mingw/llvm-mingw-20261020-ucrt-x86_64'
GCC = 'lib/gcc/x86_64-w64-mingw32/16.1.0'


def copy(src, dst):
    """One file, when it changed"""
    s = os.stat(src)
    if os.path.exists(dst):
        d = os.stat(dst)
        if d.st_size == s.st_size and int(d.st_mtime) == int(s.st_mtime):
            return
        os.chmod(dst, 0o666)
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if dst.endswith('.exe') and os.path.exists(dst):                    # (it may be running: tests)
        try: os.remove(dst + '.old')
        except OSError: pass
        shutil.copy2(src, dst + '.new'); os.replace(dst, dst + '.old'); os.replace(dst + '.new', dst)
        return
    shutil.copy2(src, dst)


def tree(src, dst):
    for d, _, files in os.walk(src):
        for f in files:
            copy(os.path.join(d, f), os.path.join(dst, os.path.relpath(d, src), f))


copy(f'{W}/bin/llvm-gnat1.exe', f'{SDK}/libexec/bin/llvm-gnat1.exe')
for t in ('gcc', 'gnatmake', 'gnatbind', 'gnatls', 'gnatprep', 'gnatchop', 'gnatkr'):
    copy(f'{R}/build/tools2/llvm-{t}.exe', f'{SDK}/libexec/bin/llvm-{t}.exe')     # build-tools.py's
for t in ('clang', 'ld.lld', 'llvm-ar'):
    copy(f'{R}/build/llvm/bin/{t}.exe', f'{SDK}/libexec/bin/{t}.exe')
tree(f'{R}/build/llvm/lib/clang/21/include', f'{SDK}/libexec/lib/clang/21/include')
copy(f'{HERE}/lldb/gxada_lldb.py', f'{SDK}/lldb/gxada_lldb.py')                   # LLDB's view of Ada's strings
ALS = f'{R}/dl/als/x/integration/vscode/ada/x64/win32/ada_language_server.exe'          # AdaCore's release, as it came
if os.path.exists(ALS):
    copy(ALS, f'{SDK}/lsp/ada_language_server.exe')
    with open(f'{SDK}/lsp/README.txt', 'w', newline='\r\n') as f:
        f.write("Ada Language Server 2027.0.202610121, AdaCore's own build, unchanged. A separate program under the GPL-3.0;\n"
                "its source: https://github.com/AdaCore/ada_language_server\n")

TARGETS = {f[:-4]: re.search(r'^triple = (.*)$', open(f'{HERE}/targets/{f}', encoding='utf-8').read(), re.M).group(1)
           for f in sorted(os.listdir(f'{HERE}/targets'))}
if sys.argv[1:]:
    TARGETS = {n: t for n, t in TARGETS.items() if n in sys.argv[1:]}
for name, triple in TARGETS.items():
    if not os.path.exists(f'{W}/lib/gnat-llvm/{triple}/rts-native/adalib/libgnarl.a'):
        print('no runtime yet:', name)
        continue
    for part in ('adainclude', 'adalib', 'include'):
        tree(f'{W}/lib/gnat-llvm/{triple}/rts-native/{part}', f'{SDK}/rts/{name}/{part}')

tree(f'{R}/gnat/x86_64-w64-mingw32/include', f'{SDK}/mingw/x86_64-w64-mingw32/include')
tree(f'{R}/gnat/x86_64-w64-mingw32/lib', f'{SDK}/mingw/x86_64-w64-mingw32/lib')
for f in os.listdir(f'{R}/gnat/{GCC}'):
    if f.endswith(('.a', '.o')):
        copy(f'{R}/gnat/{GCC}/{f}', f'{SDK}/mingw/{GCC}/{f}')

# The other Windows targets': llvm-mingw's, with LLVM's compiler support library and unwinder
tree(f'{MINGW}/include', f'{SDK}/mingw-llvm/include')
for cpu, rt in (('i686', 'i386'), ('aarch64', 'aarch64')):
    d = f'{MINGW}/{cpu}-w64-mingw32/lib'
    for f in os.listdir(d):
        if f.endswith(('.a', '.o')) and not f.startswith('libc++') and (cpu, f) != ('i686', 'libunwind.a'):
            copy(f'{d}/{f}', f'{SDK}/mingw-llvm/{cpu}-w64-mingw32/lib/{f}')
    if cpu == 'i686':       # our own: build-rts.py's unwinder()
        copy(f'{R}/build/libunwind-x86/libunwind.a', f'{SDK}/mingw-llvm/{cpu}-w64-mingw32/lib/libunwind.a')
    f = f'windows/libclang_rt.builtins-{rt}.a'
    copy(f'{MINGW}/lib/clang/23/lib/{f}', f'{SDK}/libexec/lib/clang/21/lib/{f}')

for f in os.listdir(f'{HERE}/targets'):
    copy(f'{HERE}/targets/{f}', f'{SDK}/targets/{f}')

for f in os.listdir(f'{HERE}/aesxcl'):
    if f.endswith(('.ads', '.adb')):
        copy(f'{HERE}/aesxcl/{f}', f'{SDK}/aesxcl/ada/{f}')
for name in TARGETS:
    copy(f'{HERE}/aesxcl/{"windows" if "windows" in name else "linux"}/aesxcl-raw-memory.adb', f'{SDK}/aesxcl/{name}/ada/aesxcl-raw-memory.adb')
    for part in ('lib', 'run'):
        tree(f'{R}/aesxcl/{name}/{part}', f'{SDK}/aesxcl/{name}/{part}')

# The command, by gxAda: the first time with GNAT-LLVM's own tools, then by the gxada already there
os.makedirs(f'{SDK}/bin', exist_ok=True)
gxada, new = f'{SDK}/bin/gxada.exe', f'{SDK}/bin/gxada-new.exe'
env = dict(os.environ, PATH=';'.join([W + '/bin', R + '/build/llvm/bin', R + '/gnat/bin', os.environ['PATH']]))
gen = f'{R}/build/gxada'
os.makedirs(gen, exist_ok=True)
if not os.path.exists(gxada):
    subprocess.run([f'{W}/bin/llvm-gnatmake.exe', '-q', '-gnat2022', '-gnata', '-O1', f'{HERE}/gxada.adb', '-o', gxada], cwd=gen, env=env, check=True)
subprocess.run([gxada, '-gnata', '-gnatwa', '-gen', gen + '/self', f'{HERE}/gxada.adb', '-o', new], check=True)
try:
    os.replace(new, gxada)
except PermissionError:     # it is running: Windows lets it be renamed, not replaced
    os.replace(gxada, f'{gxada}.{os.getpid()}.old')
    os.replace(new, gxada)

size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(SDK) for f in fs)
print(f'{SDK}: {size / 1e6:.0f} MB')
