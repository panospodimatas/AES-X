# build.py - AES-X's Pure C track: Atari Pure C sources recompiled for Windows on AESXCL's AES and VDI
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I purec\build.py [lib|tests|sdk|all]       (default all; after spike\build.ps1)
#
# GemX's Pure C profile (its gem/lib/compat, tools/gen-purec.py) brought to Windows:
#   - <compat/purec.h>, ahead of every source: __PUREC__, __TOS__, cdecl and pascal defined away;
#   - <aes.h> and <vdi.h> with Pure C's int bindings, made by purec\gen-purec.py over spike\out's own (a 68000's
#     int is 16 bits, clang's 32: each function with a short in it becomes a wrapper taking int);
#   - <tos.h>, <ext.h>, <string.h> by Pure C's names, over purec\include's <osbind.h> -- GemX's calls with their
#     arguments and results pointer-sized (Windows's long is 32 bits) -- and libtos (purec\libtos\tos.c), which
#     answers GEMDOS, the BIOS and the XBIOS on Windows's own calls;
#   - FlyDials (Julian F. Reschke's dialog library, a Pure C library: AXL_GEMX's third_party/flydials, as GemX
#     builds it, with its GemX patches, -D__GEMX__) as libflydial.a;
#   - purecheck (purec\purecheck.c): what in a Pure C source needs a look before it builds here.
#   lib     spike\out\purec: include\, lib\libtos.a, lib\libflydial.a, bin\purecheck.exe
#   tests   spike\out\purec\tests: FLYTEST.EXE and FLYSHOW.EXE (FlyDials' test programs, unchanged),
#           PCTEST.EXE (purec\tests\pctest.c: libtos and the int bindings); purec\test.py runs them
#   sdk     spike\out\sdk: include\compat\..., osbind.h, basepage.h, gemerror.h, flydial\, lib\libtos.a,
#           lib\libflydial.a, bin\purecheck.exe, bin\aesxcl-purec.cmd (doc\sdk.md "Pure C programs")
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
GEMX = os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX')
LLVM = os.environ.get('AXL_LLVM', r'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64')
SPIKE = os.path.join(REPO, 'spike', 'out')
SDK = os.path.join(SPIKE, 'sdk')
OUT = os.path.join(SPIKE, 'purec')
INC = os.path.join(OUT, 'include')
FLY = os.path.join(GEMX, 'third_party', 'flydials')
FLYSRC = os.path.join(OUT, 'flydials')      # FlyDials' sources, copied and patched for Windows (FLY_PATCHES)
# Windows's long is 32 bits, a pointer 64 (LLP64): where FlyDials keeps a pointer in a long.
# (file, regular expression, replacement, how many times it must match)
FLY_PATCHES = [
    ('GRAF.C', r'#define LONG long\b', '#define LONG intptr_t      /* AES-X: pointers in it (Windows: LLP64) */', 1),
    ('OBJC.C', r'unsigned state, long spec,', 'unsigned state, intptr_t spec,', 1),
    ('OBJC.C', r'\blong(\s+)owner;', r'intptr_t\1owner;', 3),
    ('OBJC.C', r'owner = \(long\)ownerTree;', 'owner = (intptr_t)ownerTree;', 2),
    ('OBJC.C', r'\(long\)thetext', '(intptr_t)thetext', 1),
    ('OBJC.C', r'tt->ob_spec\.index = \(long\)A', 'tt->ob_spec.index = (intptr_t)A', 2),
    ('JAZZ.C', r'int docycle, long \*obs\)', 'int docycle, intptr_t *obs)', 1),       # an ob_spec, in and out
    ('JAZZ.C', r'\blong(\s+)(resob|newspec);', r'intptr_t\1\2;', 2),
]
# the same in flydial.h, and in FlyDials' test program FLYSHOW (an ob_spec kept in a long: purecheck finds it)
FLY_HDR_PATCHES = [('int docycle, long *obs);', 'int docycle, intptr_t *obs);')]
FLYSHOW_PATCHES = [('long newspec = ', 'intptr_t newspec = ')]
TARGET = ['--target=x86_64-w64-mingw32']
# Pure C's C: gnu89, its old habits allowed (GemX's tools/gemlibs.py PUREC_FLAGS)
PUREC_FLAGS = ['-std=gnu89', '-Wno-implicit-int', '-Wno-implicit-function-declaration', '-Wno-int-conversion',
               '-Wno-incompatible-pointer-types', '-Wno-return-type', '-Wno-pointer-sign', '-Wno-macro-redefined',
               '-fno-strict-aliasing']
PROFILE = ['-I' + os.path.join(INC, 'compat', 'purec')] + PUREC_FLAGS + ['-include', 'compat/purec.h', '-I' + INC]
LIBS = ['-laesxcl', '-llexilla', '-lscintilla', '-lc++', '-static', '-limm32', '-lole32', '-loleaut32', '-luuid',
        '-lmsimg32', '-lpthread', '-lgdi32', '-luser32', '-lcomdlg32', '-luxtheme', '-ldwmapi', '-lshell32']


def die(msg):
    print('purec: ' + msg, flush=True)
    sys.exit(1)


def say(msg):
    print('purec: ' + msg, flush=True)


def tool(name):
    p = os.path.join(LLVM, 'bin', name + '.exe')
    if not os.path.exists(p):
        die('no %s (AXL_LLVM: llvm-mingw)' % p)
    return p


def run(cmd, what):
    r = subprocess.run(cmd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        die('%s failed:\n%s' % (what, (r.stderr or r.stdout)[-3000:]))
    return r


def copytree(src, dst):
    for root, _, files in os.walk(src):
        rel = os.path.relpath(root, src)
        os.makedirs(os.path.join(dst, rel), exist_ok=True)
        for f in files:
            shutil.copy2(os.path.join(root, f), os.path.join(dst, rel, f))


def headers():
    """the profile's headers in OUT\\include: purec\\include's, gen-purec.py's aes.h and vdi.h, FlyDials'"""
    for h in (os.path.join(SPIKE, 'aes', 'aes.h'), os.path.join(SPIKE, 'vdi', 'vdi.h')):
        if not os.path.exists(h):
            die('no %s: spike\\build.ps1 first' % h)
    if os.path.isdir(INC):
        shutil.rmtree(INC)
    copytree(os.path.join(HERE, 'include'), INC)
    r = run([sys.executable, '-I', os.path.join(HERE, 'gen-purec.py'), os.path.join(SPIKE, 'aes', 'aes.h'),
             os.path.join(SPIKE, 'vdi', 'vdi.h'), os.path.join(INC, 'compat', 'purec')], 'gen-purec.py')
    say(r.stdout.strip().replace('gen-purec: ', 'profile: '))
    copytree(os.path.join(FLY, 'include', 'flydial'), os.path.join(INC, 'flydial'))
    # flydial.h declares the AES 4 calls FlyDials once gave an AES without them: AES-X's AES has them too
    p = os.path.join(INC, 'flydial', 'flydial.h')
    with open(p, 'rb') as f:
        s = f.read().decode('latin-1')
    guard = '#if !defined(__GEMX__) && !defined(__linux__)'
    if s.count(guard) != 2:
        die('flydial.h: its AES 4 guards have changed')
    s = s.replace(guard, guard + ' && !defined(_WIN32)')
    for old, new in FLY_HDR_PATCHES:
        if s.count(old) != 1:
            die('flydial.h: %r is not there once' % old)
        s = s.replace(old, new)
    if '#include <stdint.h>' not in s:
        s = '#include <stdint.h>\n' + s
    with open(p, 'wb') as f:
        f.write(s.encode('latin-1'))


def archive(name, objs):
    lib = os.path.join(OUT, 'lib', 'lib%s.a' % name)
    os.makedirs(os.path.dirname(lib), exist_ok=True)
    if os.path.exists(lib):
        os.remove(lib)
    run([tool('llvm-ar'), 'rcs', lib] + objs, 'llvm-ar ' + name)
    return lib


def compile_all(pairs, what):
    objs = []
    for src, obj, flags in pairs:
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        run([tool('clang')] + TARGET + ['-O2', '-g'] + flags + ['-c', src, '-o', obj], '%s: %s' % (what, src))
        objs.append(obj)
    return objs


def stage_flydials():
    """FlyDials' src\\ into FLYSRC, FLY_PATCHES applied (GemX's own tree stays as it is)"""
    if os.path.isdir(FLYSRC):
        shutil.rmtree(FLYSRC)
    copytree(os.path.join(FLY, 'src'), FLYSRC)
    for name, pat, new, count in FLY_PATCHES:
        p = os.path.join(FLYSRC, name)
        with open(p, 'rb') as f:
            s = f.read().decode('latin-1')
        s, n = re.subn(pat, new, s)
        if n != count:
            die('FlyDials %s: %r matched %d times, not %d' % (name, pat, n, count))
        with open(p, 'wb') as f:
            f.write(s.encode('latin-1'))


def library():
    headers()
    obj = os.path.join(OUT, 'obj')
    # libtos: Windows's C, not Pure C's
    archive('tos', compile_all([(os.path.join(HERE, 'libtos', 'tos.c'), os.path.join(obj, 'tos', 'tos.o'),
                                 ['-std=gnu11', '-Wall', '-Wextra', '-Wno-unused-parameter'])], 'libtos'))
    say('libtos.a')
    # FlyDials: its SOURCES (upper-case Pure C names, C whatever their case), by the profile, as GemX builds it
    flags = ['-x', 'c'] + PROFILE + ['-I' + os.path.join(FLY, 'include'), '-I' + FLYSRC,
                                     '-I' + os.path.join(SPIKE, 'aes'), '-I' + os.path.join(SPIKE, 'vdi'),
                                     '-DATARIGEM', '-D_BEHNELIB', '-D__GEMX__', '-w']
    srcs = open(os.path.join(FLY, 'SOURCES'), encoding='utf-8').read().split()
    stage_flydials()
    pairs = [(os.path.join(FLYSRC, s), os.path.join(obj, 'flydials', s[:-2].lower() + '.o'), flags) for s in srcs]
    pairs.append((os.path.join(HERE, 'flydials.c'), os.path.join(obj, 'flydials', 'aesx.o'),
                  ['-std=gnu11', '-Wall']))
    archive('flydial', compile_all(pairs, 'FlyDials'))
    say('libflydial.a (%d sources)' % len(pairs))
    # purecheck
    os.makedirs(os.path.join(OUT, 'bin'), exist_ok=True)
    run([tool('clang')] + TARGET + ['-O2', '-std=gnu11', '-Wall', '-Wextra', os.path.join(HERE, 'purecheck.c'),
                                    '-o', os.path.join(OUT, 'bin', 'purecheck.exe'), '-static'], 'purecheck')
    say('purecheck.exe')


def program(srcs, exe, extra):
    """a Pure C program, as aesxcl-purec.cmd builds one"""
    os.makedirs(os.path.dirname(exe), exist_ok=True)
    run([tool('clang')] + TARGET + PROFILE + ['-I' + os.path.join(SDK, 'include'), '-mwindows', '-mconsole', '-w',
                                              '-x', 'c'] + srcs + ['-x', 'none', '-L' + os.path.join(OUT, 'lib'),
                                                                   '-L' + os.path.join(SDK, 'lib')] +
        extra + ['-ltos'] + LIBS + ['-o', exe], os.path.basename(exe))
    say(os.path.relpath(exe, OUT))


def tests():
    t = os.path.join(OUT, 'tests')
    os.makedirs(os.path.join(t, 'fonts'), exist_ok=True)
    shutil.copy2(os.path.join(SDK, 'fonts', 'UNIFONT.OTF'), os.path.join(t, 'fonts', 'UNIFONT.OTF'))
    src = os.path.join(OUT, 'flyshow.c')       # FLYSHOW, ported: FLYSHOW_PATCHES
    with open(os.path.join(FLY, 'test', 'flyshow.c'), 'rb') as f:
        s = f.read().decode('latin-1')
    for old, new in FLYSHOW_PATCHES:
        if s.count(old) != 1:
            die('flyshow.c: %r is not there once' % old)
        s = s.replace(old, new)
    with open(src, 'wb') as f:
        f.write(s.encode('latin-1'))
    for name, path in (('flytest', os.path.join(FLY, 'test', 'flytest.c')), ('flyshow', src)):
        program([path], os.path.join(t, name.upper() + '.EXE'), ['-lflydial'])
    shutil.copy2(os.path.join(FLY, 'test', 'FLYTEST.RSC'), os.path.join(t, 'FLYTEST.RSC'))
    program([os.path.join(HERE, 'tests', 'pctest.c')], os.path.join(t, 'PCTEST.EXE'), [])


def sdk():
    """the profile, the libraries, purecheck and aesxcl-purec.cmd into the SDK"""
    if not os.path.isdir(SDK):
        die('no %s: spike\\build.ps1 first' % SDK)
    for sub in ('compat', 'flydial'):
        d = os.path.join(SDK, 'include', sub)
        if os.path.isdir(d):
            shutil.rmtree(d)
        copytree(os.path.join(INC, sub), d)
    for h in ('osbind.h', 'basepage.h', 'gemerror.h'):
        shutil.copy2(os.path.join(INC, h), os.path.join(SDK, 'include', h))
    for lib in ('libtos.a', 'libflydial.a'):
        shutil.copy2(os.path.join(OUT, 'lib', lib), os.path.join(SDK, 'lib', lib))
    shutil.copy2(os.path.join(OUT, 'bin', 'purecheck.exe'), os.path.join(SDK, 'bin', 'purecheck.exe'))
    cmd = open(os.path.join(REPO, 'sdk', 'aesxcl-purec.cmd'), encoding='utf-8').read().replace('@LLVM@', LLVM)
    with open(os.path.join(SDK, 'bin', 'aesxcl-purec.cmd'), 'w', encoding='ascii', newline='\r\n') as f:
        f.write(cmd.replace('\r\n', '\n'))    # (cmd.exe's labels want CRLF)
    say('SDK: bin\\aesxcl-purec.cmd, bin\\purecheck.exe, lib\\libtos.a, lib\\libflydial.a, include\\compat\\purec')


def main(argv):
    what = argv[0] if argv else 'all'
    if what not in ('lib', 'tests', 'sdk', 'all'):
        die('py -I purec\\build.py [lib|tests|sdk|all]')
    if what in ('lib', 'all'):
        library()
    if what in ('tests', 'all'):
        tests()
    if what in ('sdk', 'all'):
        sdk()


if __name__ == '__main__':
    main(sys.argv[1:])
