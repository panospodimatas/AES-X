# build.py - AES-X A12: AESXCL for Atari TOS (68000 code for every Atari; FreeMiNT and XaAES, or EmuTOS or Atari's
# TOS alone; the Atari's own VDI)
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I tos\build.py [lib|demos|gx|native|all]       (default all)
#
# The m68k-atari-mintelf toolchain (tos\toolchain\mint.sh's Windows-hosted one: GCC 13, MiNTLib, fdlibm, gemlib) in
# AXL_M68K (default D:\claudelocal\m68k-mint).  AESXCL's C and C++ as on GemX -- aesxcl\*.c but the Windows files,
# TCodeEdit's and GemX's text and look (ax_text_gemx.c, ax_look_gemx.c: tos\ax_text_tos.c, tos\ax_look_tos.c) --
# over the Atari's AES and VDI by gemlib, with tos\ between (tos\include's aes.h, vdi.h, aes_int.h; ax_tos.c,
# vdi_tos.c), and GemX's editor object, its look and its theme (AXL_GEMX's gem\lib: edit.c, editdraw.c, look.c,
# theme.c and their headers, copied as they are into the stage's gem\, as linux\build.py copies GemX's -- theme.c
# without its "theme: no ..." line: GemX's themes' folder is not the Atari's).
# AESXCL's C++ (aesxcl\cpp, aesxcl.hpp) is clang's -- its __declspec(property), which GCC has not; the Atari's C++
# classes wait for clang's M68k back end.  TCodeEdit is there (GCC's C++ for Scintilla): ax_code.c and GemX's drawn
# side (ax_code_ot.c, ax_code_sci.cxx), its platform without cairo (ax_code_plat.cxx with ax_code_soft.inc: the ST's
# 8x16 font, EmuTOS's -- AXL_GEMX's third_party\emutos-fonts), Scintilla and Lexilla (AXL_PKG: GemX's src\pkg, as
# linux\build.py takes them; the lexers TCodeEdit makes, tos\scicompat\lexilla_tos.cxx their catalogue) in
# lib\libscintilla.a; tos\scicompat's cairo.h (the few calls the editor makes) and scithreads.h (MiNTLib's
# libstdc++ is single-threaded, and has not C99's math in std::).
#   lib     targets\tos-m68k: include\aesxcl, lib\libaesxcl.a, lib\libscintilla.a (and the link line:
#           lib\aesxcl.txt)
#   demos   tos-m68k\out: HELLO.PRG (spike\hello.c: the AES alone), the demos (AX*.PRG: 8.3 names, as TOS wants
#           them) and AUTORUN.PRG, the Hatari runs' hand in the Atari (tos\hatari)
#   native  targets\tos-m68k\native: gxbasic.ttp and gxpascal.ttp, the compilers on the Atari itself (FreeMiNT), and
#           gxPascal's units (pascal\: its -I and -F folders, as the Windows SDK's pascal\)
import concurrent.futures
import glob
import os
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(REPO, 'lang', 'src', 'third'))
import third  # noqa: E402
GEMX = os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX')
TC = os.environ.get('AXL_M68K', r'D:\claudelocal\m68k-mint')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
PKG = os.environ.get('AXL_PKG', r'D:\claudelocal\gemx\src\pkg')
NAME = 'tos-m68k'
STAGE = os.path.join(CTOP, 'stage-' + NAME)
OBJ = os.path.join(CTOP, 'obj', NAME)
SDK = os.path.join(CTOP, 'targets', NAME)
OUT = os.path.join(CTOP, NAME, 'out')
TRIPLE = 'm68k-atari-mintelf'
CPU = os.environ.get('AXL_TOS_CPU', '-m68000').split()       # (-m68020-60: a kit for those with an FPU alone)
CFLAGS = CPU + ['-O2', '-fomit-frame-pointer', '-DAESXCL_TOS', '-Wall', '-Wno-unused-function',
                '-Wno-unused-variable', '-Wno-unused-but-set-variable', '-Wno-missing-braces']
VENDOR = [('gem/lib/aes', ('edit.c', 'editdraw.c', 'editint.h', 'aesx_edit.h', 'aes_obfont.h', 'objacc.h', 'look.h',
                           'look.c')),
          ('gem/lib/theme', ('theme.h', 'theme.c', 'boxdraw.h', 'tosbox.h')),
          ('gem/lib/vdi', ('codepages.h',))]
SKIP = ('ax_text_gemx.c', 'ax_look_gemx.c', 'ax_code_win.c', 'ax_code.c', 'ax_code_ot.c', 'font8x16.c')
LEXERS = ('LexCPP', 'LexPascal', 'LexVB')       # (ax_code.c's: cpp, pascal, vb)
FONTS = ('fnt_st_8x16.c', 'fnt_off_8x8.c', 'fonthdr.h', 'otdefs.h', 'bios.h')
SCI_CFLAGS = ['-DNDEBUG', '-D__NO_MATH_INLINES', '-DNO_CXX11_REGEX', '-Wno-unused-parameter',
              '-DPTRDIFF_DOESNT_ALIAS_INT']           # (ptrdiff_t a 32-bit long, not int: Scintilla's switch)
HEADERS = ('aesxcl.h', 'form/xfm.h', 'posix/tchar.h')
DEMOS = ('form1', 'lists', 'layout', 'views', 'tools', 'bars', 'dates', 'canvas', 'paint', 'fonts', 'lang', 'desc',
         'rsc', 'code', 'print', 'order')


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
    os.makedirs(os.path.join(gem, 'fonts'))
    for n in FONTS:
        shutil.copyfile(os.path.join(GEMX, 'third_party', 'emutos-fonts', n), os.path.join(gem, 'fonts', n))
    sci, lex = os.path.join(PKG, 'scintilla'), os.path.join(PKG, 'lexilla')
    if not os.path.isdir(sci) or not os.path.isdir(lex):
        die('no %s or %s (AXL_PKG: GemX\'s src\\pkg, its scintilla and lexilla unpacked)' % (sci, lex))
    for d in ('include', 'src'):
        shutil.copytree(os.path.join(sci, d), os.path.join(STAGE, 'sci', 'scintilla', d))
    for d in ('include', 'lexlib'):
        shutil.copytree(os.path.join(lex, d), os.path.join(STAGE, 'sci', 'lexilla', d))
    os.makedirs(os.path.join(STAGE, 'sci', 'lexilla', 'lexers'))
    for n in LEXERS:
        shutil.copy(os.path.join(lex, 'lexers', n + '.cxx'), os.path.join(STAGE, 'sci', 'lexilla', 'lexers'))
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


def sci_inc():
    s = STAGE.replace('\\', '/')
    return ['-I' + s + '/tos/scicompat', '-I' + s + '/sci/scintilla/include', '-I' + s + '/sci/scintilla/src',
            '-I' + s + '/sci/lexilla/include', '-I' + s + '/sci/lexilla/lexlib', '-I' + s + '/gem/fonts',
            '-include', s + '/tos/scicompat/scithreads.h'] + SCI_CFLAGS


def files(pattern, *skip):
    return [f for f in sorted(glob.glob(os.path.join(STAGE, *pattern.split('/'))))
            if not any(f.replace('\\', '/').endswith(k) for k in skip)]


# fast_tos.S's and fast_start.c's object with GCC's own software for a 68000 in it (libgcc.a's members), its names
# aesx_soft_...: one object, whole or not at all, so that libgcc's are never taken beside it
FAST = ('mulsi3', 'divsi3', 'udivsi3', 'modsi3', 'umodsi3', 'adddf3', 'subdf3', 'muldf3', 'divdf3', 'addsf3', 'subsf3',
        'mulsf3', 'divsf3', 'eqdf2', 'nedf2', 'ltdf2', 'ledf2', 'gtdf2', 'gedf2', 'cmpdf2', 'eqsf2', 'nesf2', 'ltsf2',
        'lesf2', 'gtsf2', 'gesf2', 'cmpsf2', 'floatsidf', 'floatsisf', 'extendsfdf2', 'truncdfsf2')
FAST_MEMBERS = ('_mulsi3', '_divsi3', '_udivsi3', '_modsi3', '_umodsi3', '_double', '_float', '_floatex', 'fpgnulib',
                '_eqdf2', '_nedf2', '_ltdf2', '_ledf2', '_gtdf2', '_gedf2', '_eqsf2', '_nesf2', '_ltsf2', '_lesf2',
                '_gtsf2', '_gesf2')
FAST_KEEP = ('__negdf2', '__negsf2', '__fixdfsi', '__fixsfsi', '__floatunsidf', '__floatunsisf', '__unorddf2',
             '__unordsf2', 'aesx_fast', 'aesx_has_fpu', 'aesx_has_020', 'aesx_fsqrt')     # (seen from outside too)


def fast():
    """obj\\tos-m68k\\fast\\fast.o"""
    d = os.path.join(OBJ, 'fast')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)

    def do(*cmd):
        r = subprocess.run(list(cmd), capture_output=True, text=True, cwd=d)
        if r.returncode:
            die('fast.o: ' + r.stderr[-2000:])
        return r.stdout.strip()
    do(tool('gcc'), '-m68020', '-m68881', '-c', os.path.join(STAGE, 'tos', 'fast_tos.S'), '-o', 'fast_tos.o')
    do(tool('gcc'), *CFLAGS, '-c', os.path.join(STAGE, 'tos', 'fast_start.c'), '-o', 'fast_start.o')
    do(tool('ar'), 'x', do(tool('gcc'), *CPU, '-print-libgcc-file-name'), *[m + '.o' for m in FAST_MEMBERS])
    do(tool('ld'), '-r', '-o', 'soft0.o', *[m + '.o' for m in FAST_MEMBERS])
    do(tool('objcopy'), *['--redefine-sym=__%s=aesx_soft_%s' % (n, n) for n in FAST], 'soft0.o', 'soft.o')
    do(tool('ld'), '-r', '-o', 'fast0.o', 'fast_tos.o', 'fast_start.o', 'soft.o')
    do(tool('objcopy'), *['--keep-global-symbol=' + n for n in ['__' + n for n in FAST] + list(FAST_KEEP)], 'fast0.o',
       'fast.o')
    return os.path.join(d, 'fast.o')


def library():
    """targets\\tos-m68k: include\\aesxcl, lib\\libaesxcl.a"""
    srcs = files('aesxcl/*.c', '_win.c', *['/' + k for k in SKIP]) + files('aesxcl/ncomp/*.c') + \
        files('aesxcl/form/*.c') + files('tos/*.c', '/font8x16.c', '/fast_start.c') + \
        [os.path.join(STAGE, 'gem', n) for n in ('edit.c', 'editdraw.c', 'look.c', 'theme.c')]
    objs = compile('lib', srcs)
    if CPU == ['-m68000']:                  # (a program for a 68020 and its FPU alone has theirs inline)
        objs.append(fast())
    # TCodeEdit (a program with axcode.h takes it), and Scintilla with Lexilla's three lexers in their own library
    objs += compile('code', [os.path.join(STAGE, 'aesxcl', n) for n in ('ax_code.c', 'ax_code_ot.c', 'ax_code_sci.cxx',
                                                                        'ax_code_plat.cxx')] +
                    [os.path.join(STAGE, 'tos', 'font8x16.c')] +
                    [os.path.join(STAGE, 'gem', 'fonts', n) for n in ('fnt_st_8x16.c', 'fnt_off_8x8.c')], sci_inc())
    sobjs = compile('sci', files('sci/scintilla/src/*.cxx') + files('sci/lexilla/lexlib/*.cxx') +
                    files('sci/lexilla/lexers/*.cxx') + [os.path.join(STAGE, 'tos', 'scicompat', 'lexilla_tos.cxx')],
                    sci_inc())
    shutil.rmtree(SDK, ignore_errors=True)
    lib = os.path.join(SDK, 'lib')
    os.makedirs(lib)
    a = os.path.join(lib, 'libaesxcl.a')
    r = subprocess.run([tool('ar'), 'rcs', a] + objs, capture_output=True, text=True)
    if r.returncode:
        die('ar: ' + r.stderr)
    r = subprocess.run([tool('ar'), 'rcs', os.path.join(lib, 'libscintilla.a')] + sobjs, capture_output=True, text=True)
    if r.returncode:
        die('ar: ' + r.stderr)
    with open(os.path.join(lib, 'aesxcl.txt'), 'w') as f:      # (how a program links: AESBuilder's; Scintilla and
        f.write(' '.join(CPU) + ' -laesxcl -lscintilla -lstdc++ -lgem -lm\n')  # C++'s only taken by a TCodeEdit)
    d = os.path.join(SDK, 'include', 'aesxcl')
    os.makedirs(d)
    for h in HEADERS:
        shutil.copyfile(os.path.join(STAGE, 'aesxcl', *h.split('/')), os.path.join(d, os.path.basename(h)))
    for h in ('aes.h', 'vdi.h', 'aes_int.h'):
        shutil.copyfile(os.path.join(STAGE, 'tos', 'include', h), os.path.join(d, h))
    for h in ('aesx_edit.h', 'aes_obfont.h'):
        shutil.copyfile(os.path.join(STAGE, 'gem', h), os.path.join(d, h))
    shutil.copyfile(os.path.join(STAGE, 'aesxcl', 'axcode.h'), os.path.join(d, 'axcode.h'))
    for h in ('Scintilla.h', 'Sci_Position.h'):
        shutil.copyfile(os.path.join(STAGE, 'sci', 'scintilla', 'include', h), os.path.join(d, h))
    shutil.copyfile(os.path.join(STAGE, 'sci', 'lexilla', 'include', 'SciLexer.h'), os.path.join(d, 'SciLexer.h'))
    print('tos: %s (%d objects, %d KB)' % (a, len(objs), os.path.getsize(a) // 1024), flush=True)
    return a


def programs(a):
    """tos-m68k\\out: HELLO.PRG, the demos, AUTORUN.PRG"""
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    use = ['-L' + os.path.dirname(a), '-laesxcl', '-lscintilla', '-lstdc++', '-lgem', '-lm']

    def prog(group, srcs, out, libs=None):
        objs = compile(group, srcs)
        cmd = [tool('gcc')] + CPU + objs + (use if libs is None else libs) + ['-o', os.path.join(OUT, out)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            die('link %s: %s' % (out, r.stderr[-3000:]))
    prog('hello', [os.path.join(STAGE, 'spike', 'hello.c')], 'HELLO.PRG')
    prog('autorun', [os.path.join(STAGE, 'tos', 'hatari', 'autorun.c')], 'AUTORUN.PRG', ['-lgem'])  # (run.py's)
    prog('alone', [os.path.join(STAGE, 'tos', 'hatari', 'alone.c')], 'ALONE.PRG', ['-lgem'])        # (alone.py's)
    for n in DEMOS:
        prog('demo_' + n, [os.path.join(STAGE, 'aesxcl', 'demo', n + '.c')], ('AX' + n)[:8].upper() + '.PRG')
    shutil.copytree(os.path.join(STAGE, 'aesxcl', 'demo', 'lang'), os.path.join(OUT, 'lang'))
    shutil.copytree(os.path.join(REPO, 'spike', 'testdata', 'rsc'), os.path.join(OUT, 'rsc'))
    print('tos: %s (HELLO.PRG, %d demos, AUTORUN.PRG)' % (OUT, len(DEMOS)), flush=True)


# gx's C for a program, as gx.txt has it ({kit}: targets\tos-m68k): the gx libraries' own flags too.  (MiNTLib's
# math.h has the 68881's round, floor and the rest inline: its round halves to even, not as C's -- libm's then;
# gxtls.h: _Thread_local a section of its own, the green threads' -- tos\gxcompat\pthread.h)
GX_CFLAGS = ['-std=gnu11', '-fwrapv', '-D_GNU_SOURCE', '-D__NO_MATH_INLINES', '-include', 'gxtls.h']
# a program's C has these too: memory is reused under other types, and a Single or Double holds no more digits than its
# type has (the 68881 keeps 80 bits); no jump tables: a procedure with On Error is one switch, and the table's 16-bit
# steps end at 32 KB ("`switch'-statement too large")
GX_PROG = ['-fno-strict-aliasing', '-fexcess-precision=standard', '-fno-jump-tables']
# (its link: nanosleep and usleep the green threads', each a turn for the others meanwhile)
GX_LDFLAGS = ['-Wl,--wrap=nanosleep,--wrap=usleep']
GX_INC = ['include', 'include/aesxcl', 'include/gxcompat']
# (libaesxcl.a in each: the TOS AES's calls, tos\\inject_tos.c's -- the BGI's window and the run time's use them too)
GX_LIBS = {'basic': ['-lgxrt', '-laesxcl'], 'basic-gui': ['-lgxbasic', '-lgx', '-lgxrt', '-laesxcl'],
           'pascal': ['-lnprt', '-lgxrt', '-lbgi', '-laesxcl'],
           'pascal-gui': ['-lgxpgui', '-lgxbasic', '-lgx', '-lnprt', '-lgxrt', '-lbgi', '-laesxcl',
                          '-lscintilla', '-lstdc++'],       # (taken by a TCodeEdit alone)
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
        if name == 'nprt':                  # (gxPascal group 4: zlib-ng's C in it, linked when used)
            for tname, tsrcs, tflags in third.groups('tos'):
                objs += compile('gx_' + tname, tsrcs, inc + tflags)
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
        f.write('cflags: %s\n' % ' '.join(CPU + GX_CFLAGS + GX_PROG + ['-I{kit}/' + i for i in GX_INC]))
        for k, v in GX_LIBS.items():
            f.write('%s: %s\n' % (k, ' '.join(CPU + GX_LDFLAGS + ['-L{kit}/lib', '-Wl,--start-group'] + v +
                                              ['-lgem', '-lm', '-Wl,--end-group'])))
    print('tos: gx\'s libraries (%s)' % ', '.join('lib%s.a' % n for n, _ in libs), flush=True)


def native():
    """(A12) gxbasic.ttp and gxpascal.ttp, the compilers run on the Atari itself (AESBuilder's there, its GCC after
    them), into targets\\tos-m68k\\native, with gxPascal's units (pascal\\rtl, pascal\\fpc's objects, fv, rtl-console:
    the Windows SDK's pascal\\ as it is) -- the same C as Windows's gxbasic and gxpascal -T tos-m68k write"""
    lang = os.path.join(REPO, 'lang')
    common = [os.path.join(REPO, 'aesxcl', 'ncomp', 'ncdesc.c'), os.path.join(REPO, 'aesxcl', 'form', 'xfm.c'),
              os.path.join(HERE, 'native', 'stack.c')]
    flags = ['-I' + os.path.join(lang, 'src'), '-I' + os.path.join(REPO, 'aesxcl'), '-D__NO_MATH_INLINES',
             '-Wno-format-truncation']
    nat = os.path.join(SDK, 'native')
    shutil.rmtree(nat, ignore_errors=True)
    os.makedirs(nat)
    for name in ('gxbasic', 'gxpascal'):
        srcs = sorted(glob.glob(os.path.join(lang, 'src', name, '*.c'))) + common + \
            [os.path.join(lang, 'tools', name, name + '.c')]
        objs = compile('native_' + name, srcs, flags)
        r = subprocess.run([tool('gcc')] + CPU + ['-s'] + objs + ['-lm', '-o', os.path.join(nat, name + '.ttp')],
                           capture_output=True, text=True)
        if r.returncode:
            die('link %s.ttp: %s' % (name, r.stderr[-3000:]))
    shutil.copytree(os.path.join(lang, 'rtl'), os.path.join(nat, 'pascal', 'rtl'))
    for d in ('objects', 'fv', 'rtl-console'):
        shutil.copytree(os.path.join(lang, 'third_party', 'fpc', d), os.path.join(nat, 'pascal', 'fpc', d))
    for f in ('COPYING.FPC', 'COPYING.LGPL'):
        shutil.copyfile(os.path.join(lang, 'third_party', 'fpc', f), os.path.join(nat, 'pascal', 'fpc', f))
    print('tos: %s (gxbasic.ttp, gxpascal.ttp, pascal\\)' % nat, flush=True)


def main(argv):
    what = argv[0] if argv else 'all'
    if what not in ('lib', 'demos', 'gx', 'native', 'all'):
        die('py -I tos\\build.py [lib|demos|gx|native|all]')
    stage()
    a = library() if what in ('lib', 'all') else os.path.join(SDK, 'lib', 'libaesxcl.a')
    if what in ('lib', 'gx', 'all'):      # (lib too: library() makes the kit anew, gx's part with it)
        gx()
    if what in ('lib', 'native', 'all'):  # (and the native compilers)
        native()
    if what in ('demos', 'all'):
        programs(a)


if __name__ == '__main__':
    main(sys.argv[1:])
