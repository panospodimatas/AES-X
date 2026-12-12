# build.py - AES-X A12: AESXCL for Atari TOS (the 68020-60's: TT and Falcon; FreeMiNT, XaAES and the Atari's own VDI)
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I tos\build.py [lib|demos|gx|all]       (default all)
#
# The m68k-atari-mintelf toolchain (tos\toolchain\mint.sh's Windows-hosted one: GCC 13, MiNTLib, fdlibm, gemlib) in
# AXL_M68K (default D:\claudelocal\m68k-mint).  AESXCL's C and C++ as on GemX -- aesxcl\*.c but the Windows files,
# TCodeEdit's and GemX's text and look (ax_text_gemx.c, ax_look_gemx.c: tos\ax_text_tos.c, tos\ax_look_tos.c) --
# over the Atari's AES and VDI by gemlib, with tos\ between (tos\include's aes.h, vdi.h, aes_int.h; ax_tos.c,
# vdi_tos.c), and GemX's editor object, its look and its theme (AXL_GEMX's gem\lib: edit.c, editdraw.c, look.c,
# theme.c and their headers, copied as they are into the stage's gem\, as linux\build.py copies GemX's -- theme.c
# without its "theme: no ..." line: GemX's themes' folder is not the Atari's).
# C only: AESXCL's C++ (aesxcl\cpp, aesxcl.hpp) is clang's -- its __declspec(property), which GCC has not; the
# Atari's C++ waits for clang's M68k back end.
#   lib     targets\tos-m68k: include\aesxcl, lib\libaesxcl.a (and its link line: lib\aesxcl.txt)
#   demos   tos-m68k\out: HELLO.PRG (spike\hello.c: the AES alone), the demos (AX*.PRG: 8.3 names, as TOS wants
#           them) and AUTORUN.PRG, the Hatari runs' hand in the Atari (tos\hatari)
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
GEMX = os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX')
TC = os.environ.get('AXL_M68K', r'D:\claudelocal\m68k-mint')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
NAME = 'tos-m68k'
STAGE = os.path.join(CTOP, 'stage-' + NAME)
OBJ = os.path.join(CTOP, 'obj', NAME)
SDK = os.path.join(CTOP, 'targets', NAME)
OUT = os.path.join(CTOP, NAME, 'out')
TRIPLE = 'm68k-atari-mintelf'
CPU = ['-m68020-60']
CFLAGS = CPU + ['-O2', '-fomit-frame-pointer', '-DAESXCL_TOS', '-Wall', '-Wno-unused-function',
                '-Wno-unused-variable', '-Wno-unused-but-set-variable', '-Wno-missing-braces']
VENDOR = [('gem/lib/aes', ('edit.c', 'editdraw.c', 'editint.h', 'aesx_edit.h', 'aes_obfont.h', 'objacc.h', 'look.h',
                           'look.c')),
          ('gem/lib/theme', ('theme.h', 'theme.c', 'boxdraw.h', 'tosbox.h')),
          ('gem/lib/vdi', ('codepages.h',))]
SKIP = ('ax_code.c', 'ax_code_ot.c', 'ax_text_gemx.c', 'ax_look_gemx.c')
HEADERS = ('aesxcl.h', 'form/xfm.h', 'posix/tchar.h')
DEMOS = ('form1', 'lists', 'layout', 'views', 'tools', 'bars', 'dates', 'canvas', 'paint', 'fonts', 'lang', 'desc',
         'rsc')


def die(msg):
    print('tos: ' + msg, flush=True)
    sys.exit(1)


def tool(name):
    p = os.path.join(TC, 'bin', '%s-%s' % (TRIPLE, name))
    for q in (p + '.exe', p):           # (Windows's toolchain, or the Linux-hosted one where this runs on Linux)
        if os.path.exists(q):
            return q
    die('no %s (AXL_M68K: the m68k-atari-mintelf toolchain, tos\\toolchain\\mint.sh)' % p)


def stage():
    """the stage: AES-X's aesxcl\\ and tos\\, GemX's editor, look and theme in gem\\"""
    shutil.rmtree(STAGE, ignore_errors=True)
    for d in ('aesxcl', 'tos', 'spike'):
        shutil.copytree(os.path.join(REPO, d), os.path.join(STAGE, d),
                        ignore=shutil.ignore_patterns('out*', '*.o', 'testdata'))
    gem = os.path.join(STAGE, 'gem')
    os.makedirs(gem)
    for sub, names in VENDOR:
        for n in names:
            src = os.path.join(GEMX, *sub.split('/'), n)
            if not os.path.exists(src):
                die('no %s (AXL_GEMX: a GemX checkout)' % src)
            shutil.copyfile(src, os.path.join(gem, n))
    # (but one line: GemX's themes' folder, /System/GEM/share/themes, is not the Atari's -- its built-in tos4 theme
    # is the Atari's, and the word that it found none no news in every program's output)
    p = os.path.join(gem, 'theme.c')
    with open(p, encoding='utf-8', errors='surrogateescape', newline='') as f:
        text = f.read()
    quiet = re.sub(r'    if \(rc < 0\)\r?\n        fprintf\(stderr, "theme: no %s -- the built-in defaults\\n", '
                   r'path\);',
                   "    (void)rc;                                /* (AES-X: TOS, no themes' folder) */", text)
    if quiet == text:
        die('gem\\theme.c: its "theme: no ..." line not found (GemX changed it: tos\\build.py)')
    with open(p, 'w', encoding='utf-8', errors='surrogateescape', newline='') as f:
        f.write(quiet)


def inc():
    s = STAGE.replace('\\', '/')
    return ['-I' + s + '/tos/include', '-I' + s + '/gem', '-I' + s + '/aesxcl', '-I' + s + '/aesxcl/form',
            '-I' + s + '/aesxcl/ncomp', '-I' + s + '/aesxcl/posix']


def compile(group, srcs, extra=()):
    """each source into obj\\tos-m68k\\GROUP, several at once; the objects"""
    d = os.path.join(OBJ, group)
    os.makedirs(d, exist_ok=True)
    gcc, gxx = tool('gcc'), tool('g++')

    def one(s):
        base = os.path.splitext(os.path.basename(s))[0]
        o = os.path.join(d, '%s_%s.o' % (os.path.basename(os.path.dirname(s)), base))
        cxx = s.endswith(('.cpp', '.cxx'))
        cmd = [gxx if cxx else gcc] + CFLAGS + (['-std=gnu++17'] if cxx else ['-std=gnu11']) + inc() + list(extra) + \
              ['-c', s, '-o', o]
        r = subprocess.run(cmd, capture_output=True, text=True)
        return s, o, r
    objs, bad = [], []
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
        for s, o, r in ex.map(one, srcs):
            if r.returncode:
                bad.append((s, r.stderr))
            else:
                objs.append(o)
    for s, err in bad:
        print('tos: failed: %s\n%s' % (os.path.relpath(s, STAGE), err[-3000:]), flush=True)
    if bad:
        die('%d of %d failed (%s)' % (len(bad), len(srcs), group))
    return objs


def files(pattern, *skip):
    return [f for f in sorted(glob.glob(os.path.join(STAGE, *pattern.split('/'))))
            if not any(f.replace('\\', '/').endswith(k) for k in skip)]


def library():
    """targets\\tos-m68k: include\\aesxcl, lib\\libaesxcl.a"""
    srcs = files('aesxcl/*.c', '_win.c', *['/' + k for k in SKIP]) + files('aesxcl/ncomp/*.c') + \
        files('aesxcl/form/*.c') + files('tos/*.c') + \
        [os.path.join(STAGE, 'gem', n) for n in ('edit.c', 'editdraw.c', 'look.c', 'theme.c')]
    objs = compile('lib', srcs)
    shutil.rmtree(SDK, ignore_errors=True)
    lib = os.path.join(SDK, 'lib')
    os.makedirs(lib)
    a = os.path.join(lib, 'libaesxcl.a')
    r = subprocess.run([tool('ar'), 'rcs', a] + objs, capture_output=True, text=True)
    if r.returncode:
        die('ar: ' + r.stderr)
    with open(os.path.join(lib, 'aesxcl.txt'), 'w') as f:      # (how a program links: AESBuilder's)
        f.write(' '.join(CPU) + ' -laesxcl -lgem -lm\n')
    d = os.path.join(SDK, 'include', 'aesxcl')
    os.makedirs(d)
    for h in HEADERS:
        shutil.copyfile(os.path.join(STAGE, 'aesxcl', *h.split('/')), os.path.join(d, os.path.basename(h)))
    for h in ('aes.h', 'vdi.h', 'aes_int.h'):
        shutil.copyfile(os.path.join(STAGE, 'tos', 'include', h), os.path.join(d, h))
    for h in ('aesx_edit.h', 'aes_obfont.h'):
        shutil.copyfile(os.path.join(STAGE, 'gem', h), os.path.join(d, h))
    print('tos: %s (%d objects, %d KB)' % (a, len(objs), os.path.getsize(a) // 1024), flush=True)
    return a


def programs(a):
    """tos-m68k\\out: HELLO.PRG, the demos, AUTORUN.PRG"""
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    use = ['-L' + os.path.dirname(a), '-laesxcl', '-lgem', '-lm']

    def prog(group, srcs, out, libs=None):
        objs = compile(group, srcs)
        cmd = [tool('gcc')] + CPU + objs + (use if libs is None else libs) + ['-o', os.path.join(OUT, out)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            die('link %s: %s' % (out, r.stderr[-3000:]))
    prog('hello', [os.path.join(STAGE, 'spike', 'hello.c')], 'HELLO.PRG')
    prog('autorun', [os.path.join(STAGE, 'tos', 'hatari', 'autorun.c')], 'AUTORUN.PRG', ['-lgem'])  # (run.py's)
    for n in DEMOS:
        prog('demo_' + n, [os.path.join(STAGE, 'aesxcl', 'demo', n + '.c')], ('AX' + n)[:8].upper() + '.PRG')
    shutil.copytree(os.path.join(STAGE, 'aesxcl', 'demo', 'lang'), os.path.join(OUT, 'lang'))
    shutil.copytree(os.path.join(REPO, 'spike', 'testdata', 'rsc'), os.path.join(OUT, 'rsc'))
    print('tos: %s (HELLO.PRG, %d demos, AUTORUN.PRG)' % (OUT, len(DEMOS)), flush=True)


# gx's C for a program, as gx.txt has it ({kit}: targets\tos-m68k): the gx libraries' own flags too.  (MiNTLib's
# math.h has the 68881's round, floor and the rest inline: its round halves to even, not as C's -- libm's then;
# gxtls.h: _Thread_local a section of its own, the green threads' -- tos\gxcompat\pthread.h)
GX_CFLAGS = ['-std=gnu11', '-fwrapv', '-D_GNU_SOURCE', '-D__NO_MATH_INLINES', '-include', 'gxtls.h']
# (its link: nanosleep and usleep the green threads', each a turn for the others meanwhile)
GX_LDFLAGS = ['-Wl,--wrap=nanosleep,--wrap=usleep']
GX_INC = ['include', 'include/aesxcl', 'include/gxcompat']
# (libaesxcl.a in each: the TOS AES's calls, tos\\inject_tos.c's -- the BGI's window and the run time's use them too)
GX_LIBS = {'basic': ['-lgxrt', '-laesxcl'], 'basic-gui': ['-lgxbasic', '-lgx', '-lgxrt', '-laesxcl'],
           'pascal': ['-lnprt', '-lgxrt', '-lbgi', '-laesxcl'],
           'pascal-gui': ['-lgxpgui', '-lgxbasic', '-lgx', '-lnprt', '-lgxrt', '-lbgi', '-laesxcl'],
           'c-bgi': ['-lbgi', '-lgxrt', '-laesxcl']}


def gx():
    """(A12) gxBasic's and gxPascal's libraries and headers into targets\\tos-m68k, as linux\\cross.py's gx() makes
    them -- from the tree itself; tos\\gxcompat's headers and calls where MiNTLib has none (threads, posix_spawn,
    dlopen, mmap)"""
    lang, gxd, compat = os.path.join(REPO, 'lang', 'src'), os.path.join(REPO, 'gx'), os.path.join(HERE, 'gxcompat')
    inc = ['-I' + lang, '-I' + os.path.join(gxd, 'include'), '-I' + os.path.join(REPO, 'aesxcl', 'ncomp'),
           '-I' + compat] + GX_CFLAGS[1:]

    def c(d):
        return sorted(glob.glob(os.path.join(d, '*.c')))
    libs = [('gxrt', c(os.path.join(lang, 'gxrt')) + [os.path.join(compat, 'gxcompat.c')]),
            ('nprt', c(os.path.join(lang, 'nprt'))), ('bgi', c(os.path.join(lang, 'bgi'))), ('gx', c(gxd)),
            ('gxbasic', c(os.path.join(gxd, 'basic')) + [os.path.join(lang, 'ncomp', 'ncdialog.c')]),
            ('gxpgui', c(os.path.join(gxd, 'pascal')))]
    libdir = os.path.join(SDK, 'lib')
    for name, srcs in libs:
        objs = compile('gx_' + name, srcs, inc)
        a = os.path.join(libdir, 'lib%s.a' % name)
        if os.path.exists(a):
            os.remove(a)
        r = subprocess.run([tool('ar'), 'rcs', a] + objs, capture_output=True, text=True)
        if r.returncode:
            die('lib%s.a: %s' % (name, r.stderr))
    top = os.path.join(SDK, 'include')
    for sub, fs in (('gxrt', [os.path.join(lang, 'gxrt', 'gxrt.h'), os.path.join(lang, 'gxrt', 'gxrt.inl')]),
                    ('nprt', [os.path.join(lang, 'nprt', 'nprt.h')]),
                    ('osapp', [os.path.join(gxd, 'include', 'osapp', 'osmain.h')]),
                    ('ncomp', [os.path.join(REPO, 'aesxcl', 'ncomp', 'ncomp.h'),
                               os.path.join(REPO, 'aesxcl', 'ncomp', 'ncompc.h'),
                               os.path.join(gxd, 'include', 'ncomp', 'ncomprt.h')]),
                    ('', [os.path.join(lang, 'bgi', 'graphics.h')]),
                    ('gxcompat', glob.glob(os.path.join(compat, '*.h'))),
                    ('gxcompat/sys', glob.glob(os.path.join(compat, 'sys', '*.h')))):
        os.makedirs(os.path.join(top, sub), exist_ok=True)
        for f in fs:
            shutil.copyfile(f, os.path.join(top, sub, os.path.basename(f)))
    with open(os.path.join(libdir, 'gx.txt'), 'w') as f:      # (how a gx program builds: AESBuilder's, tos\gxtest.py's)
        f.write('# gxBasic and gxPascal on TOS: gxbasic or gxpascal -T tos-m68k, then GCC on their C '
                '({kit}: this kit)\n')
        f.write('cflags: %s\n' % ' '.join(CPU + GX_CFLAGS + ['-I{kit}/' + i for i in GX_INC]))
        for k, v in GX_LIBS.items():
            f.write('%s: %s\n' % (k, ' '.join(CPU + GX_LDFLAGS + ['-L{kit}/lib', '-Wl,--start-group'] + v +
                                              ['-lgem', '-lm', '-Wl,--end-group'])))
    print('tos: gx\'s libraries (%s)' % ', '.join('lib%s.a' % n for n, _ in libs), flush=True)


def main(argv):
    what = argv[0] if argv else 'all'
    if what not in ('lib', 'demos', 'gx', 'all'):
        die('py -I tos\\build.py [lib|demos|gx|all]')
    stage()
    a = library() if what in ('lib', 'all') else os.path.join(SDK, 'lib', 'libaesxcl.a')
    if what in ('lib', 'gx', 'all'):      # (lib too: library() makes the kit anew, gx's part with it)
        gx()
    if what in ('demos', 'all'):
        programs(a)


if __name__ == '__main__':
    main(sys.argv[1:])
