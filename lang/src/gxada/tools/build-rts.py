# The Ada runtime library of one target, compiled on Windows:  py build-rts.py TARGET [-src] [-clean]
#   -src     write its sources again (adainclude) first; they are written anyway when they are not there
#   -clean   everything of that target made again
# Sources come from GNAT-LLVM's makefile (BusyBox's sh and GNU make), the units are compiled here with libgnat.gpr's
# options.  windows-x64 is not here: GNAT-LLVM's own "quicklib" makes it (build-gnat-llvm.sh).
import os, re, shutil, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

R = 'D:/claudelocal/gxada'
W = R + '/src/gnat-llvm/llvm-interface'
SR = 'D:/claudelocal/sysroots'
MINGW = 'D:/claudelocal/llvm-mingw/llvm-mingw-20261020-ucrt-x86_64'
# name: LLVM's triple, the triple GNAT's makefile knows it by, options for C
WIN = ['-isystem', MINGW + '/include', '-D_UCRT']
# (the makefile takes the third part of a triple for the system: 'gnueabihf' here)
MAKE = {'linux-arm32': 'target_os=linux-gnueabihf ', 'gemx-arm32': 'target_os=linux-musleabihf '}
# Clang 21 lacks three macros that NetBSD's RISC-V headers want
WCHAR = ['-D__WCHAR_MIN__=-2147483648', '-D__WINT_MIN__=-2147483648', '-D__SIG_ATOMIC_TYPE__=int']
TARGETS = {
    'windows-x86': ('i686-w64-windows-gnu', 'i686-w64-mingw32', WIN),
    'windows-arm64': ('aarch64-w64-windows-gnu', 'aarch64-w64-mingw32', WIN),
    'linux-x64': ('x86_64-linux-gnu', 'x86_64-linux-gnu', []),
    'linux-x32': ('i686-linux-gnu', 'i686-linux-gnu', []),
    'linux-arm64': ('aarch64-linux-gnu', 'aarch64-linux-gnu', []),
    'linux-arm32': ('armv7-linux-gnueabihf', 'arm-linux-gnueabihf', []),
    'linux-riscv64': ('riscv64-linux-gnu', 'riscv64-linux-gnu', []),
    'linux-riscv32': ('riscv32-linux-gnu', 'riscv32-linux-gnu', []),
    'freebsd-x64': ('x86_64-unknown-freebsd14.5', 'x86_64-unknown-freebsd14.5', []),
    'freebsd-x32': ('i386-unknown-freebsd14.5', 'i386-unknown-freebsd14.5', []),
    'freebsd-arm64': ('aarch64-unknown-freebsd14.5', 'aarch64-unknown-freebsd14.5', []),
    'freebsd-arm32': ('armv7-unknown-freebsd14.5-gnueabihf', 'arm-unknown-freebsd14.5-gnueabihf', []),
    'freebsd-riscv64': ('riscv64-unknown-freebsd14.5', 'riscv64-unknown-freebsd14.5', []),
    'netbsd-x64': ('x86_64-unknown-netbsd11.1', 'x86_64-unknown-netbsd11.1', []),
    'netbsd-x32': ('i386-unknown-netbsd11.1', 'i386-unknown-netbsd11.1', ['-march=i686', '-mstackrealign']),
    'netbsd-arm64': ('aarch64-unknown-netbsd11.1', 'aarch64-unknown-netbsd11.1', []),
    'netbsd-arm32': ('armv7-unknown-netbsd11.1-eabihf', 'arm-unknown-netbsd11.1-eabihf', []),
    'netbsd-riscv64': ('riscv64-unknown-netbsd11.1', 'riscv64-unknown-netbsd11.1', WCHAR),
    'netbsd-riscv32': ('riscv32-unknown-netbsd11.1', 'riscv32-unknown-netbsd11.1', WCHAR),
    # GemX: Linux with musl and LLVM's unwinder; its own triples (GemX/tools/arch.py) and sysroots
    'gemx-x64': ('x86_64-linux-musl', 'x86_64-linux-musl', ['-D_GNU_SOURCE']),
    'gemx-x32': ('i686-linux-musl', 'i686-linux-musl', ['-D_GNU_SOURCE', '-msse2', '-mfpmath=sse']),
    'gemx-arm64': ('aarch64-linux-musl', 'aarch64-linux-musl', ['-D_GNU_SOURCE']),
    'gemx-arm32': ('armv6kz-linux-musleabihf', 'arm-linux-musleabihf', ['-D_GNU_SOURCE']),
    'gemx-riscv64': ('riscv64-linux-musl', 'riscv64-linux-musl', ['-D_GNU_SOURCE']),
    'gemx-riscv32': ('riscv32-linux-musl', 'riscv32-linux-musl', ['-D_GNU_SOURCE']),
}
NEW_NAMES = {'netbsd': {**{n: f'__{n}50' for n in ('gettimeofday', 'clock_gettime', 'clock_getres', 'nanosleep', 'select')}, 'socket': '__socket30'},
             'musl': {'clock_gettime': '__clock_gettime64', **{n: f'__{n}_time64' for n in (
                 'gettimeofday', 'clock_getres', 'nanosleep', 'select', 'pthread_cond_timedwait')}}}
GEMX = {'gemx-x64': 'x86_64', 'gemx-x32': 'i386', 'gemx-arm64': 'aarch64', 'gemx-arm32': 'arm', 'gemx-riscv64': 'riscv64', 'gemx-riscv32': 'riscv32'}
SPECIAL = {'a-except': ['-O1', '-g', '-fno-inline', '-fno-toplevel-reorder'], 's-excdeb': ['-g', '-O0'], 's-tasdeb': ['-g', '-O0'],
           's-traceb': ['-g', '-fno-inline', '-fno-optimize-sibling-calls'], 's-assert': ['-g'], 'a-tags': ['-g'],
           's-memory': ['-fno-optimize-sibling-calls'], 'g-debpoo': ['-fno-toplevel-reorder']}
BIN = {'clang': R + '/build/llvm/bin/clang.exe', 'llvm-ar': R + '/build/llvm/bin/llvm-ar.exe', 'llvm-gcc': W + '/bin/llvm-gcc.exe'}
BUILTINS = R + '/src/llvm/compiler-rt/lib/builtins'
ENV = dict(os.environ, PATH=';'.join([W + '/bin', R + '/build/llvm/bin', R + '/gnat/bin', os.environ['PATH']]))

name = sys.argv[1] if len(sys.argv) > 1 else ''
if name not in TARGETS:
    sys.exit('build-rts.py TARGET [-src] [-clean]: ' + ' '.join(TARGETS))
triple, gnat, copts = TARGETS[name]
windows = name.startswith('windows')
if not windows:
    copts = [f'--sysroot=D:/claudelocal/gemx/sysroot/{GEMX[name]}' if name in GEMX else f'--sysroot={SR}/{name}'] + copts
if name in ('linux-arm32', 'freebsd-arm32', 'gemx-arm32'):
    # ARM's own exception interface (EHABI): GCC's unwind.h for it, in the place of Clang's general one
    d = R + '/build/unwind-arm'
    os.makedirs(d, exist_ok=True)
    for f in ('unwind.h', 'unwind-arm-common.h'):
        shutil.copy(f'{SR}/linux-arm32/usr/lib/gcc/arm-linux-gnueabihf/12/include/{f}', f'{d}/{f}')
    copts = copts + ['-I' + d]
if name in GEMX and name != 'gemx-arm32':
    MAKE[name] = 'target_os=linux-musl '
RTS = f'{W}/lib/gnat-llvm/{triple}/rts-native'
A, O, L = RTS + '/adainclude', RTS + '/obj-static', RTS + '/adalib'


def writable_rmtree(d):
    def again(f, p, e):
        os.chmod(p, 0o666)
        f(p)
    if os.path.exists(d):
        shutil.rmtree(d, onexc=again)


def sources():
    writable_rmtree(RTS)
    cc = ' '.join(['clang', f'--target={triple}', *copts, '-fuse-ld=lld', '-fno-integrated-as'])
    host = 'D:/claudelocal/gemx/host/bin'
    sh = f'. {R}/env.sh; exec {host}/make.exe -C {W} target={gnat} llvm_target={triple} {MAKE.get(name, "")}LN_S="cp -p" CROSSGCC="{cc}" {A}'
    p = subprocess.run([host + '/busybox.exe', 'sh', '-c', sh], capture_output=True, text=True, errors='replace')
    if p.returncode or not os.path.exists(A + '/s-oscons.ads'):
        sys.exit('sources: ' + (p.stdout + p.stderr)[-3000:])
    # Where time_t became 64-bit later, the plain names are still the old functions; C's headers give the new ones' names
    names = NEW_NAMES['netbsd'] if name.startswith('netbsd') else NEW_NAMES['musl'] if name in ('gemx-x32', 'gemx-arm32') else {}
    for f in ('a-exetim.adb', 's-optide.adb', 's-osprim.adb', 's-osinte.ads', 'g-socthi.ads', 'g-socthi.adb') if names else ():
        if not os.path.exists(f'{A}/{f}'):
            continue
        t = open(f'{A}/{f}', encoding='latin-1', newline='').read()
        # (on a line of its own: GNAT's own style allows 79 characters)
        new = re.sub(r'(pragma Import \(C, \w+,) "(\w+)"', lambda m: f'{m[1]}\n        "{names[m[2]]}"' if m[2] in names else m[0], t)
        if new != t:
            os.chmod(f'{A}/{f}', 0o666)
            open(f'{A}/{f}', 'w', encoding='latin-1', newline='').write(new)
    if name == 'gemx-x32':     # musl's timespec there is 16 bytes, aligned to 4: padding after 32-bit nanoseconds
        f = f'{A}/s-c_time.ads'; t = open(f, encoding='latin-1', newline='').read()
        new = re.sub(r'(tv_nsec : nsec_t;[^\n]*\n   end record\r?\n     with Convention => C);', r'\1,\n          Size => 128;', t)
        new = re.sub(r'(   type timespec is record)', r'   pragma Warnings (Off, "*bits of*unused*");\n\1', new)
        if 'Size => 128' not in new:
            sys.exit('s-c_time.ads: no timespec')
        os.chmod(f, 0o666); open(f, 'w', encoding='latin-1', newline='').write(new)


def units(lst):
    names = [x.strip() for x in open(f'{A}/{lst}.lst') if x.strip()]
    have = {n for n in names if os.path.exists(f'{A}/{n}')}
    # a package's body is compiled, or its spec when it has none; a separate body goes with its parent
    out = [n for n in have if n.endswith('.c')]
    for n in have:
        if n.endswith('.ads') and n[:-1] + 'b' not in have:
            out.append(n)
        if n.endswith('.adb') and 'separate (' not in open(f'{A}/{n}', encoding='latin-1').read():
            out.append(n)
    return sorted(set(out))


def comp(n):
    b, e = n.rsplit('.', 1)
    pic = [] if windows else ['-fPIC']
    if e == 'c':
        c = [BIN['clang'], '-c', f'--target={triple}', *copts, '-O2', '-w', f'-I{R}/src/llvm/llvm/include', '-I../include', '-DIN_RTS=1',
             '-fexceptions', '-DSTANDALONE', *pic, *([f'-I{BUILTINS}'] if n == 'atomic.c' else []), f'-I{A}', f'{A}/{n}', '-o', b + '.o']
    else:
        c = [BIN['llvm-gcc'], '-c', f'--target={triple}', f'--RTS={RTS}', '-O2', *pic] + SPECIAL.get(b, []) \
            + ['-nostdinc', '-I' + A, '-gnatg', f'{A}/{n}', '-o', b + '.o']
    p = subprocess.run(c, cwd=O, env=ENV, capture_output=True, text=True, errors='replace')
    return n, p.returncode, p.stdout + p.stderr


def unwinder():
    """LLVM's unwinder for 32-bit Windows, with patches/apply-libunwind-win32.py: R/build/libunwind-x86/libunwind.a"""
    d = R + '/build/libunwind-x86'
    shutil.rmtree(d, ignore_errors=True)
    for x in ('src', 'include'):
        shutil.copytree(f'{R}/src/llvm/libunwind/{x}', f'{d}/{x}')
    patch = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/patches/apply-libunwind-win32.py'
    subprocess.run([sys.executable, patch, d + '/src'], check=True)
    objs = []
    for f in ('libunwind.cpp', 'UnwindLevel1.c', 'UnwindLevel1-gcc-ext.c', 'UnwindRegistersRestore.S', 'UnwindRegistersSave.S'):
        o = f.rsplit('.', 1)[0] + '.o'
        std = ['-std=c++17', '-fno-exceptions', '-fno-rtti', '-nostdinc++'] if f.endswith('.cpp') else ['-std=c11', '-fexceptions'] if f.endswith('.c') else []
        subprocess.run([BIN['clang'], '-c', f'--target={triple}', *copts, '-O2', '-w', '-DNDEBUG', '-D_LIBUNWIND_IS_NATIVE_ONLY',
                        '-D_LIBUNWIND_HIDE_SYMBOLS', '-funwind-tables', '-I../include', *std, f, '-o', o], cwd=d + '/src', env=ENV, check=True)
        objs.append(o)
    subprocess.run([BIN['llvm-ar'], 'rcs', '../libunwind.a', *objs], cwd=d + '/src', env=ENV, check=True)


if name == 'windows-x86':
    unwinder()
if '-src' in sys.argv or '-clean' in sys.argv or not os.path.exists(A + '/s-oscons.ads'):
    sources()
os.makedirs(O, exist_ok=True)
os.makedirs(L, exist_ok=True)
bad = 0
for lib in ('libgnat', 'libgnarl'):
    u = units(lib)
    if name == 'netbsd-riscv32' and lib == 'libgnat':     # 8-byte atomic operations: LLVM's, as NetBSD's C library has none
        shutil.copy(BUILTINS + '/atomic.c', A + '/atomic.c')
        u.append('atomic.c')
    with ThreadPoolExecutor(int(os.environ.get('JOBS', 14))) as ex:
        res = list(ex.map(comp, u))
    fail = [r for r in res if r[1]]
    bad += len(fail)
    print(name, lib, len(u), 'units,', len(fail), 'failed')
    for n, rc, t in fail[:15]:
        print('  ', n, rc, t.strip()[:500])
    objs = [n.rsplit('.', 1)[0] + '.o' for n, rc, t in res if rc == 0]
    open(f'{O}/{lib}.rsp', 'w').write('\n'.join(objs))
    if os.path.exists(f'{L}/{lib}.a.new'):
        os.remove(f'{L}/{lib}.a.new')
    subprocess.run([BIN['llvm-ar'], 'rcs', f'{L}/{lib}.a.new', f'@{lib}.rsp'], cwd=O, env=ENV, check=True)
    os.replace(f'{L}/{lib}.a.new', f'{L}/{lib}.a')
    for o in objs:
        ali = f'{O}/{o[:-2]}.ali'
        if os.path.exists(ali):
            dst = f'{L}/{o[:-2]}.ali'
            if os.path.exists(dst):
                os.chmod(dst, 0o666)
            shutil.copy(ali, dst)
            os.chmod(dst, 0o444)
sys.exit(1 if bad else 0)
