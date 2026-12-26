# AESXCL as gxAda's programs link and carry it: D:\claudelocal\gxada\aesxcl\<target>\{lib,run}
#   windows-*     aesxcl.dll (one DLL: the C++ libraries in it) with its import library, and the system font
#   gemx-*        the system's own libaesxcl.so.0 to link with; nothing to carry
#   the others    libaesxcl.so and its fonts, as linux\cross.py made them
# make-sdk.py takes them from there.  run\ is what gxada puts beside a program.
#   py build-aesxcl.py [target ...]
# SPDX-License-Identifier: GPL-2.0-or-later
import os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = 'D:/claudelocal/gxada/aesxcl'
DIST = 'D:/claudelocal/dist/AESBuilder-all'                       # AES-X's Windows libraries, as released
AESX = os.path.abspath(HERE + '/../../..').replace(os.sep, '/')      # x86 and arm64: spike\build.ps1 -Arch ... here first
UNIX = 'D:/claudelocal/aesxcl-sdk/targets'
WINDOWS = {'windows-x64': (DIST + '/sdk', 'x86_64', 'i386:x86-64'),
           'windows-x86': (AESX + '/spike/out-x86/sdk', 'i686', 'i386'),
           'windows-arm64': (AESX + '/spike/out-arm64/sdk', 'aarch64', 'arm64')}
LLVM = 'D:/claudelocal/llvm-mingw/llvm-mingw-20261020-ucrt-x86_64/bin'
LIBS = '''-static -limm32 -lole32 -loleaut32 -luuid -lmsimg32 -lpthread -lgdi32 -luser32 -lcomdlg32 -luxtheme
          -ldwmapi -lshell32 -lshlwapi -lcomctl32 -lwinmm'''.split()


def run(*a, **k):
    p = subprocess.run(a, capture_output=True, text=True, **k)
    if p.returncode:
        sys.exit(f'{os.path.basename(a[0])}: {p.stdout}{p.stderr}')
    return p.stdout


def bound(*files):
    """The C names the Ada binding imports"""
    names = set()
    for f in files:
        names |= set(re.findall(r'External_Name => "(\w+)"', open(f'{HERE}/aesxcl/{f}', encoding='utf-8').read()))
    return names


def windows(name):
    sdk, cpu, machine = WINDOWS[name]
    d = f'{OUT}/{name}'
    for x in ('lib', 'run/fonts'):
        os.makedirs(f'{d}/{x}', exist_ok=True)
    us = '_' if cpu == 'i686' else ''           # 32-bit C names
    have = set(re.findall(rf' T {us}(ax_\w+)$', run(f'{LLVM}/llvm-nm.exe', '--defined-only', '-g', f'{sdk}/lib/libaesxcl.a'), re.M))
    missing = bound('aesxcl-raw.ads', 'aesxcl-raw-code.ads') - have
    if missing:
        sys.exit(f'not in {sdk}/lib/libaesxcl.a: ' + ' '.join(sorted(missing)))
    free = f'{d}/ax_ada_free.o'
    run(f'{LLVM}/clang.exe', f'--target={cpu}-w64-mingw32', '-O2', '-c', f'{HERE}/aesxcl/windows/ax_ada_free.c', '-o', free)
    with open(f'{d}/aesxcl.def', 'w') as f:
        f.write('LIBRARY aesxcl.dll\nEXPORTS\n' + ''.join(f'  {n}\n' for n in sorted(have | {'ax_ada_free'})))
    run(f'{LLVM}/clang++.exe', f'--target={cpu}-w64-mingw32', '-shared', '-s', '-o', f'{d}/run/aesxcl.dll', f'{d}/aesxcl.def', free,
        '-Wl,--whole-archive', f'{sdk}/lib/libaesxcl.a', '-Wl,--no-whole-archive', f'-L{sdk}/lib', '-llexilla', '-lscintilla', *LIBS)
    # (not .dll.a: a -static link does not look for those)
    run(f'{LLVM}/llvm-dlltool.exe', '-m', machine, '-d', f'{d}/aesxcl.def', '-D', 'aesxcl.dll', '-l', f'{d}/lib/libaesxcl.a')
    shutil.copy2(f'{DIST}/sdk/fonts/UNIFONT.OTF', f'{d}/run/fonts/UNIFONT.OTF')
    print(f'{d}: {len(have) + 1} functions, {os.path.getsize(d + "/run/aesxcl.dll") / 1e6:.1f} MB')


def unix(name):
    d = f'{OUT}/{name}'
    os.makedirs(f'{d}/run', exist_ok=True)
    shutil.copy2(f'{UNIX}/{name}/lib/libaesxcl.so', f'{d}/run/libaesxcl.so')
    shutil.copytree(f'{UNIX}/{name}/fonts', f'{d}/run/fonts', dirs_exist_ok=True)
    have = set(re.findall(r' T (ax_\w+)$', run(f'{LLVM}/llvm-nm.exe', '-D', '--defined-only', f'{d}/run/libaesxcl.so'), re.M))
    missing = bound('aesxcl-raw.ads') - have       # AESXCL.Raw.Code (TCodeEdit) is only in Windows' yet
    if missing:
        sys.exit(f'{name}: not in libaesxcl.so: ' + ' '.join(sorted(missing)))
    print(f'{d}: {len(have)} functions')


def gemx(name):
    cpu = {'x64': '', 'x32': '-i386', 'arm64': '-aarch64', 'arm32': '-arm'}.get(name[5:], '-' + name[5:])
    d = f'{OUT}/{name}'
    os.makedirs(f'{d}/lib', exist_ok=True)
    shutil.copy2(f'D:/claudelocal/gemx/out{cpu}/gemx/aesxcl/lib/libaesxcl.so', f'{d}/lib/libaesxcl.so')
    have = set(re.findall(r' T (ax_\w+)$', run(f'{LLVM}/llvm-nm.exe', '-D', '--defined-only', f'{d}/lib/libaesxcl.so'), re.M))
    missing = bound('aesxcl-raw.ads') - have
    print(f'{d}: {len(have)} functions' + (', GemX lacks ' + ' '.join(sorted(missing)) if missing else ''))


for name in sys.argv[1:] or [f[:-4] for f in sorted(os.listdir(HERE + '/targets'))]:
    (windows if name in WINDOWS else gemx if name.startswith('gemx') else unix)(name)
