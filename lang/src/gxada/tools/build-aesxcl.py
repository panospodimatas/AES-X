# AESXCL as gxAda's programs link and carry it: D:\claudelocal\gxada\aesxcl\<target>\{lib,run}
#   windows-x64   aesxcl.dll (one DLL: the C++ libraries in it) with its import library, and the system font
#   linux-x64     libaesxcl.so and its fonts, as linux\cross.py made them
# make-sdk.py takes them from there.  run\ is what gxada puts beside a program.
#   py build-aesxcl.py
# SPDX-License-Identifier: GPL-2.0-or-later
import os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = 'D:/claudelocal/gxada/aesxcl'
SDK = 'D:/claudelocal/dist/AESBuilder-all/sdk'                    # AES-X's Windows libraries, as released
LINUX = 'D:/claudelocal/aesxcl-sdk/targets/linux-x64'
LLVM = 'D:/claudelocal/llvm-mingw/llvm-mingw-20261020-ucrt-x86_64/bin'
DLLTOOL = 'D:/claudelocal/gxada/gnat/bin/dlltool.exe'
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


def windows():
    d = f'{OUT}/windows-x64'
    for x in ('lib', 'run/fonts'):
        os.makedirs(f'{d}/{x}', exist_ok=True)
    have = set(re.findall(r' T (ax_\w+)$', run(f'{LLVM}/llvm-nm.exe', '--defined-only', '-g', f'{SDK}/lib/libaesxcl.a'), re.M))
    missing = bound('aesxcl-raw.ads', 'aesxcl-raw-code.ads') - have
    if missing:
        sys.exit(f'not in {SDK}/lib/libaesxcl.a: ' + ' '.join(sorted(missing)))
    free = f'{d}/ax_ada_free.o'
    run(f'{LLVM}/clang.exe', '--target=x86_64-w64-mingw32', '-O2', '-c', f'{HERE}/aesxcl/windows/ax_ada_free.c', '-o', free)
    with open(f'{d}/aesxcl.def', 'w') as f:
        f.write('LIBRARY aesxcl.dll\nEXPORTS\n' + ''.join(f'  {n}\n' for n in sorted(have | {'ax_ada_free'})))
    run(f'{LLVM}/clang++.exe', '--target=x86_64-w64-mingw32', '-shared', '-s', '-o', f'{d}/run/aesxcl.dll', f'{d}/aesxcl.def', free,
        '-Wl,--whole-archive', f'{SDK}/lib/libaesxcl.a', '-Wl,--no-whole-archive', f'-L{SDK}/lib', '-llexilla', '-lscintilla', *LIBS)
    run(DLLTOOL, '-d', f'{d}/aesxcl.def', '-D', 'aesxcl.dll', '-l', f'{d}/lib/libaesxcl.a')      # (not .dll.a: a -static link does not look for those)
    shutil.copy2(f'{SDK}/fonts/UNIFONT.OTF', f'{d}/run/fonts/UNIFONT.OTF')
    print(f'{d}: {len(have) + 1} functions, {os.path.getsize(d + "/run/aesxcl.dll") / 1e6:.1f} MB')


def linux():
    d = f'{OUT}/linux-x64'
    os.makedirs(f'{d}/run', exist_ok=True)
    shutil.copy2(f'{LINUX}/lib/libaesxcl.so', f'{d}/run/libaesxcl.so')
    shutil.copytree(f'{LINUX}/fonts', f'{d}/run/fonts', dirs_exist_ok=True)
    have = set(re.findall(r' T (ax_\w+)$', run(f'{LLVM}/llvm-nm.exe', '-D', '--defined-only', f'{d}/run/libaesxcl.so'), re.M))
    missing = bound('aesxcl-raw.ads') - have       # AESXCL.Raw.Code (TCodeEdit) is only in Windows' yet
    if missing:
        sys.exit('not in libaesxcl.so: ' + ' '.join(sorted(missing)))
    print(f'{d}: {len(have)} functions')


windows()
linux()
