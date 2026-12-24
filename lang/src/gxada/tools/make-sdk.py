# gxAda's folder, ready to use: D:\claudelocal\gxada\sdk
#   bin\gxada.exe         the command (gxada.adb, built with gxAda itself)
#   libexec\bin           GNAT-LLVM's tools, clang, lld, llvm-ar; libexec\lib\clang: clang's own headers
#   rts\<target>          the Ada runtime library of each target
#   targets\<target>.cfg  how to compile and link for it
#   mingw                 Windows' headers and libraries (from the GNAT archive)
#   aesxcl\ada            AESXCL for Ada; aesxcl\<target>: its units of that target (ada), what programs link with (lib)
#                         and what goes beside them (run) -- tools\build-aesxcl.py makes the last two
# Folders are updated in place; nothing outside sdk is written.
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
R = 'D:/claudelocal/gxada'
W = R + '/src/gnat-llvm/llvm-interface'
SDK = R + '/sdk'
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

for name, triple in (('windows-x64', 'x86_64-w64-windows-gnu'), ('linux-x64', 'x86_64-linux-gnu')):
    for part in ('adainclude', 'adalib', 'include'):
        tree(f'{W}/lib/gnat-llvm/{triple}/rts-native/{part}', f'{SDK}/rts/{name}/{part}')

tree(f'{R}/gnat/x86_64-w64-mingw32/include', f'{SDK}/mingw/x86_64-w64-mingw32/include')
tree(f'{R}/gnat/x86_64-w64-mingw32/lib', f'{SDK}/mingw/x86_64-w64-mingw32/lib')
for f in os.listdir(f'{R}/gnat/{GCC}'):
    if f.endswith(('.a', '.o')):
        copy(f'{R}/gnat/{GCC}/{f}', f'{SDK}/mingw/{GCC}/{f}')

for f in os.listdir(f'{HERE}/targets'):
    copy(f'{HERE}/targets/{f}', f'{SDK}/targets/{f}')

for f in os.listdir(f'{HERE}/aesxcl'):
    if f.endswith(('.ads', '.adb')):
        copy(f'{HERE}/aesxcl/{f}', f'{SDK}/aesxcl/ada/{f}')
for name in ('windows', 'linux'):
    copy(f'{HERE}/aesxcl/{name}/aesxcl-raw-memory.adb', f'{SDK}/aesxcl/{name}-x64/ada/aesxcl-raw-memory.adb')
    for part in ('lib', 'run'):
        tree(f'{R}/aesxcl/{name}-x64/{part}', f'{SDK}/aesxcl/{name}-x64/{part}')

# The command, by gxAda: the first time with GNAT-LLVM's own tools, then by the gxada already there
os.makedirs(f'{SDK}/bin', exist_ok=True)
gxada, new = f'{SDK}/bin/gxada.exe', f'{SDK}/bin/gxada-new.exe'
env = dict(os.environ, PATH=';'.join([W + '/bin', R + '/build/llvm/bin', R + '/gnat/bin', os.environ['PATH']]))
gen = f'{R}/build/gxada'
os.makedirs(gen, exist_ok=True)
if not os.path.exists(gxada):
    subprocess.run([f'{W}/bin/llvm-gnatmake.exe', '-q', '-gnat2022', '-gnata', '-O1', f'{HERE}/gxada.adb', '-o', gxada], cwd=gen, env=env, check=True)
subprocess.run([gxada, '-gnata', '-gnatwa', '-gen', gen + '/self', f'{HERE}/gxada.adb', '-o', new], check=True)
os.replace(new, gxada)

size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(SDK) for f in fs)
print(f'{SDK}: {size / 1e6:.0f} MB')
