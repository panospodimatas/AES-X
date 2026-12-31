# cross.py - AESXCL for Linux and the BSDs (A8 L7): the SDK's library for each system and CPU, built on Windows
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\cross.py [NAME ...] [-notests] [-extra]
#
# -extra first (once; the systems' VMs running, VMS): what the sysroots lack, into AXL_CROSS\sysroot-extra\NAME
# (FreeBSD: C11 threads, the audit headers, 15.1's libc++ headers; Debian: the GUI libraries -- extra(); for arm64 and
# arm32 Debian's packages, which linux\debian-debs.sh fetches into the Debian VM first).
#
# The tree linux\build.py sends to the VM (GemX's sources vendored and patched, AES-X's linux\, aesxcl\, the fonts),
# here compiled on Windows by one clang (llvm-mingw's, AXL_LLVM) for each target against its sysroot (AXL_SYSROOTS\NAME:
# the distribution's own packages, AESBuilder's tools\unpack-sysroot.py; NetBSD's, L8, linux\netbsd-sysroot.py's), the
# same files and flags as linux\build.sh.
# NAME: linux-x64, linux-x32, linux-arm64, linux-arm32, freebsd-x64, freebsd-x32, freebsd-arm64, freebsd-arm32 (the
# targets AESBuilder has, their triples its targets\NAME.ini's), netbsd-x64, netbsd-x32, netbsd-arm64, netbsd-arm32
# (L8); none given: every one whose sysroot has cairo and X11.
#
# Into AXL_CROSS (default D:\claudelocal\aesxcl-sdk):
#   targets\NAME\include\aesxcl\   the SDK's headers (GemX's tools\aesxcl.py's six)
#   targets\NAME\lib\libaesxcl.so  one library: GemX's libvdi on cairo and its gemsys.c, the TOS calls, GemX's libaes
#                                  and theme, the X11 shell (desktop look, portal), AESXCL's C and its C++Builder layer
#   targets\NAME\fonts\            the fonts libvdi loads: a program has them in fonts/ beside it
#   targets\NAME\lib\libgx*.a      (A11 G2) gxBasic's and gxPascal's: libgxrt, libnprt, libbgi (their run times),
#                                  libgx, libgxbasic, libgxpgui (their forms, on AESXCL); position-independent, for
#                                  a program to link (gx()); their headers in include\ (gxrt\, nprt\, osapp\, ncomp\,
#                                  graphics.h), as the Windows SDK's
#   NAME\out\                      the tests' programs, as linux\build.sh's out/ (bin/hello, demos/ax*, apps/Notepad.gbx),
#                                  linked with lib/libaesxcl.so (their run path $ORIGIN's ../lib): what linux\test.py
#                                  -cross NAME sends to the VM and runs (-notests: the SDK alone)
import concurrent.futures, glob, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'lang', 'src', 'third'))
import third  # noqa: E402

CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
LLVM = os.environ.get('AXL_LLVM', r'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64')
SYSROOTS = os.environ.get('AXL_SYSROOTS', r'D:\claudelocal\sysroots')
STAGE = os.path.join(CTOP, 'stage')

TARGETS = {     # NAME: its triple (AESBuilder's targets\NAME.ini)
    'linux-x64': 'x86_64-linux-gnu', 'linux-x32': 'i686-linux-gnu', 'linux-arm64': 'aarch64-linux-gnu',
    'linux-arm32': 'arm-linux-gnueabihf',
    'freebsd-x64': 'x86_64-unknown-freebsd14.5', 'freebsd-x32': 'i386-unknown-freebsd14.5',
    'freebsd-arm64': 'aarch64-unknown-freebsd14.5', 'freebsd-arm32': 'armv7-unknown-freebsd14.5-gnueabihf',
    'netbsd-x64': 'x86_64-unknown-netbsd11.1', 'netbsd-x32': 'i386-unknown-netbsd11.1',
    'netbsd-arm64': 'aarch64-unknown-netbsd11.1', 'netbsd-arm32': 'armv7-unknown-netbsd11.1-eabihf',
    # RISC-V (RV64GC, RV32GC): Debian 13's riscv64, FreeBSD's riscv64, NetBSD's both
    'linux-riscv64': 'riscv64-linux-gnu', 'freebsd-riscv64': 'riscv64-unknown-freebsd14.5',
    'netbsd-riscv64': 'riscv64-unknown-netbsd11.1', 'netbsd-riscv32': 'riscv32-unknown-netbsd11.1',
    # (A12) Linux riscv32: no distribution has one -- Buildroot's (linux/br-rv32), glibc, its staging folder the sysroot
    'linux-riscv32': 'riscv32-buildroot-linux-gnu',
}
# (A12) the sysroots Buildroot makes (in the Debian VM: linux/br-rv32/br.sh): its output\staging, GCC's lib\gcc beside
BUILDROOT = {'linux-riscv32': ('~/br-rv32/buildroot-2026.11/output', 'riscv32-buildroot-linux-gnu')}
MULTIARCH = {'linux-x64': 'x86_64-linux-gnu', 'linux-x32': 'i386-linux-gnu', 'linux-arm64': 'aarch64-linux-gnu',
             'linux-arm32': 'arm-linux-gnueabihf', 'linux-riscv64': 'riscv64-linux-gnu'}     # (Debian's library folders, /usr/lib/TRIPLET)
HEADERS = ('aesxcl.h', 'axcode.h', 'aesxcl.hpp', 'aesxcl_comp.hpp', 'vcl.h', 'form/xfm.h', 'posix/tchar.h')
DEMOS = ('form1', 'lists', 'layout', 'views', 'tools', 'bars', 'dates', 'canvas', 'paint', 'fonts', 'lang', 'desc',
         'rsc', 'print', 'order')


def die(msg):
    print('cross: ' + msg, flush=True)
    sys.exit(1)


def files(pattern, *without):
    """the stage's files PATTERN matches (relative, sorted), but those ending in one of WITHOUT"""
    got = sorted(glob.glob(os.path.join(STAGE, *pattern.split('/'))))
    return [os.path.relpath(f, STAGE).replace(os.sep, '/') for f in got if not f.replace(os.sep, '/').endswith(without)]


class Target:
    def __init__(self, name):
        self.name = name
        self.triple = TARGETS[name]
        self.freebsd = name.startswith('freebsd')
        self.netbsd = name.startswith('netbsd')
        self.bsd = self.freebsd or self.netbsd
        self.root = os.path.join(SYSROOTS, name)
        self.obj = os.path.join(CTOP, 'obj', name)
        self.sdk = os.path.join(CTOP, 'targets', name)
        self.out = os.path.join(CTOP, name, 'out')
        r = self.root.replace('\\', '/')
        # what the sysroot lacks, in sysroot-extra\NAME\usr (extra(): taken from the systems' own, the VMs'): FreeBSD
        # 14's base packages have no C11 threads (threads.h, libstdthreads); Debian's sysroots have no GUI libraries
        self.extra = os.path.join(CTOP, 'sysroot-extra', name, 'usr')
        e = self.extra.replace('\\', '/')
        # the GUI libraries: FreeBSD's ports in the sysroot's /usr/local; Debian's in sysroot-extra (its /usr); NetBSD's
        # (L8, linux\netbsd-sysroot.py's sysroots) pkgsrc's in /usr/pkg (cairo, fribidi, the freetype and fontconfig
        # cairo wants), X's own in /usr/X11R7 (libX11, libXext)
        self.gui = r + '/usr/pkg' if self.netbsd else r + '/usr/local' if self.freebsd else r + '/usr' if name in BUILDROOT else e
        self.guilib = self.gui + ('/lib' if self.bsd or name in BUILDROOT else '/lib/' + MULTIARCH[name])
        self.x11 = r + '/usr/X11R7' if self.netbsd else self.gui
        self.base = ['--target=' + self.triple, '--sysroot=' + r, '-fuse-ld=lld', '-fPIC']
        if name == 'netbsd-x32':    # (a 64-bit NetBSD's 32-bit libc, /usr/lib/i386, is built for a 16-byte stack, as
            # Linux's (SSE: arc4random_initialize's movdqa crashed); LLVM keeps only i386 NetBSD's 4: 16, which runs on both)
            self.base.append('-mstack-alignment=16')
            # (A11: an i686, as linux-x32's triple says -- clang's NetBSD i386 is an i486, whose 64-bit atomics are
            # libatomic's calls, which NetBSD has not; a Pascal program's reference counts are 64-bit)
            self.base.append('-march=i686')
        # gxBasic's and gxPascal's programs and run times (AESBuilder's targets\NAME.ini: gxflags) with SSE2, as
        # linux-x32's have it (its CPU is clang's pentium4): on an i686's x87 clang keeps a Single or a Double in 80
        # bits past its assignment, so sums rounded otherwise than everywhere else.  -mstackrealign: a function that
        # keeps SSE values on its stack aligns it itself, whoever called it (an i386 NetBSD library: 4 bytes)
        self.gxflags = ['-msse2', '-mfpmath=sse', '-mstackrealign'] if name == 'netbsd-x32' else []
        self.inc = ['-Isrc/compat', '-Isrc/lib/vdi', '-Isrc/lib/aes', '-Isrc/lib/theme', '-Isrc/lib/sys', '-Isrc/tos']
        self.inc += ['-isystem', self.gui + '/include/cairo', '-isystem', self.gui + '/include/freetype2',
                     '-isystem', self.gui + '/include/fribidi']
        if name not in BUILDROOT:   # (a Buildroot sysroot's usr/include is the system's: an -isystem would put it
            self.inc += ['-isystem', self.gui + '/include']     # before libstdc++'s, whose #include_next fails)
        if self.netbsd:     # (A12: netbsd-riscv32, no pkgsrc packages: cairo-cross.py's cairo on X's own freetype)
            self.inc += ['-isystem', self.x11 + '/include/freetype2', '-isystem', self.x11 + '/include']
        if self.freebsd:
            self.inc += ['-isystem', e + '/include']
        if self.bsd:    # (L6: what the BSDs lack of Linux, linux/bsd_compat.h)
            self.inc += ['-include', 'linux/bsd_compat.h']
        self.libs = ['-lcairo', '-lfreetype', '-lfontconfig', '-lfribidi', '-lX11', '-lXext', '-lm']
        self.ldpath = ['-L' + self.guilib, '-Wl,-rpath-link,' + self.guilib]
        self.cxxlib = []
        if self.freebsd:    # (sysroot-extra's lib: libstdthreads and the rest, every FreeBSD's)
            self.libs += ([] if name in NOINTL else ['-lintl']) + ['-lstdthreads', '-lpthread']
            self.ldpath += ['-L' + e + '/lib']
        if name in NOINTL:
            self.inc += ['-isystem', os.path.join(build.REPO, 'linux', 'nointl').replace('\\', '/')]
        if self.netbsd:     # (C11 threads in libpthread, shm_open in librt, the C++ unwinder in libgcc_s; at run time
            #                  pkgsrc's and X's folders, as pkgsrc's own -R)
            self.libs += ['-lintl', '-lpthread', '-lrt', '-lgcc_s']
            self.ldpath += ['-L' + self.x11 + '/lib', '-Wl,-rpath-link,' + self.x11 + '/lib',
                            '-Wl,-rpath,/usr/pkg/lib:/usr/X11R7/lib']
            self.cxxlib = ['-stdlib=libstdc++']     # (NetBSD's C++ is GCC's, its libstdc++)
            if name == 'netbsd-arm32':  # (clang asks NetBSD's ld for armelf_nbsd_eabihf, which lld has not: its own, the last -m)
                self.cxxlib += ['-Wl,-m,armelf_linux_eabi']

    def ready(self):
        """the sysroot (and sysroot-extra) has what AESXCL needs: missing files, or none"""
        g = self.gui.replace('/', os.sep)
        need = [os.path.join(g, 'include', 'cairo', 'cairo.h'),
                os.path.join(self.x11.replace('/', os.sep), 'include', 'X11', 'Xlib.h'),
                os.path.join(g, 'include', 'fribidi', 'fribidi.h'), os.path.join(self.guilib.replace('/', os.sep), 'libcairo.so')]
        ft = [os.path.join(d.replace('/', os.sep), 'include', 'freetype2', 'ft2build.h') for d in (self.gui, self.x11)]
        if not any(os.path.exists(f) for f in ft):
            need.append(ft[0])
        if self.freebsd:
            need += [os.path.join(self.extra, 'include', 'threads.h'), os.path.join(self.extra, 'lib', 'libstdthreads.so')]
        return [n for n in need if not os.path.exists(n)]

    def compile(self, group, srcs, extra=(), inc=None):
        """each source compiled into obj\\NAME\\GROUP (several at once), with INC (default self.inc); its objects"""
        d = os.path.join(self.obj, group)
        os.makedirs(d, exist_ok=True)
        jobs = []
        for s in srcs:
            o = os.path.join(d, '%s_%s.o' % (os.path.basename(os.path.dirname(s)), os.path.splitext(os.path.basename(s))[0]))
            cxx = s.endswith(('.cpp', '.cxx', '.cc'))
            cmd = [os.path.join(LLVM, 'bin', 'clang++.exe' if cxx else 'clang.exe')] + self.base
            cmd += (['-O2', '-g', '-std=c++17', '-D_GNU_SOURCE', '-fdeclspec', '-w'] + self.cxxinc() if cxx else
                    ['-O2', '-g', '-std=gnu11', '-D_GNU_SOURCE', '-w'])
            cmd += (self.inc if inc is None else inc) + list(extra) + ['-c', s, '-o', o]
            jobs.append((s, o, cmd))

        def one(job):
            s, o, cmd = job
            r = subprocess.run(cmd, cwd=STAGE, capture_output=True, text=True, errors='replace')
            return s, r.returncode, r.stdout + r.stderr
        with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as ex:
            for s, code, text in ex.map(one, jobs):
                if code:
                    die('%s: failed: %s\n%s' % (self.name, s, text))
        return [o for _, o, _ in jobs]

    def link(self, objs, out, args):
        """clang++ (the C++ layer's run time) links OBJS into OUT, by a response file (Windows's command line is short)"""
        os.makedirs(os.path.dirname(out), exist_ok=True)
        rsp = out + '.rsp'
        with open(rsp, 'w', encoding='utf-8') as f:
            for a in self.base + self.cxxlib + objs + args + ['-o', out]:
                f.write('"%s"\n' % a.replace('\\', '/'))
        r = subprocess.run([os.path.join(LLVM, 'bin', 'clang++.exe'), '@' + rsp], cwd=STAGE, capture_output=True,
                           text=True, errors='replace')
        if r.returncode:
            die('%s: link failed: %s\n%s' % (self.name, out, r.stdout + r.stderr))
        os.remove(rsp)

    def sci(self):
        """Scintilla's and Lexilla's include folders and switches"""
        s = ['-Isci/scintilla/include', '-Isci/scintilla/src', '-Isci/lexilla/include', '-Isci/lexilla/lexlib']
        if self.name == 'netbsd-arm32':     # (its ptrdiff_t a 32-bit long, not int: Scintilla's own switch, Haiku's)
            s.append('-DPTRDIFF_DOESNT_ALIAS_INT')
        return s

    def code(self):
        """TCodeEdit in the library: its C, and Scintilla with the lexers it has -- hidden (a program may have a
        Scintilla of its own, as Notepad)"""
        lex = ['sci/lexilla/lexers/%s.cxx' % n for n in ('LexCPP', 'LexNull') + build.CODELEXERS]
        return (self.compile('code', ['aesxcl/ax_code.c', 'aesxcl/ax_code_ot.c'], self.axinc() + self.sci()) +
                self.compile('codesci', files('sci/scintilla/src/*.cxx') + files('sci/lexilla/lexlib/*.cxx') + lex +
                             files('aesxcl/*.cxx'), self.axinc() + self.sci() +
                             ['-fvisibility=hidden', '-fvisibility-inlines-hidden', '-g0']))

    def library(self):
        """targets\\NAME: include\\aesxcl, lib\\libaesxcl.so, fonts"""
        vdi = self.compile('vdi', files('src/lib/vdi/*.c', '/vdiprint.c', '/meta.c') +
                           ['src/lib/sys/gemsys.c', 'linux/tos_posix.c', 'linux/bsd_posix.c'])
        aes = self.compile('aes', files('src/lib/aes/*.c', '/xlate.c') + files('src/lib/theme/*.c') +
                           ['linux/aes_x11.c', 'linux/look_x11.c', 'linux/portal_x11.c'] +
                           ([os.path.join(build.REPO, 'linux', 'nointl.c')] if self.name in NOINTL else []))
        xcl = self.compile('xcl', files('aesxcl/*.c', '_win.c', '/ax_code.c', '/ax_code_ot.c') + files('aesxcl/ncomp/*.c') +
                           files('aesxcl/form/*.c') + files('aesxcl/cpp/*.cpp'), self.axinc()) + self.code()
        shutil.rmtree(self.sdk, ignore_errors=True)
        so = os.path.join(self.sdk, 'lib', 'libaesxcl.so')
        self.link(vdi + aes + xcl, so, ['-shared', '-Wl,-soname,libaesxcl.so', '-Wl,-z,relro,-z,now'] + self.ldpath +
                  self.libs)
        inc = os.path.join(self.sdk, 'include', 'aesxcl')
        os.makedirs(inc)
        for h in HEADERS:
            shutil.copyfile(os.path.join(STAGE, 'aesxcl', *h.split('/')), os.path.join(inc, os.path.basename(h)))
        shutil.copytree(os.path.join(STAGE, 'fonts'), os.path.join(self.sdk, 'fonts'))
        print('cross: %s: %s (%d objects, %d KB)' % (self.name, so, len(vdi + aes + xcl), os.path.getsize(so) // 1024),
              flush=True)
        return so

    def gx(self):
        """(A11 G2) gxBasic's and gxPascal's libraries and headers into targets\\NAME, as gx\\build.ps1 and
        lang\\build.ps1 make them for Windows -- compiled from the tree itself (the stage has no lang\\ nor gx\\)"""
        lang, gx = os.path.join(build.REPO, 'lang', 'src'), os.path.join(build.REPO, 'gx')
        # (-ffp-contract=off: a*b+c not fused into one rounding where the CPU can -- ARM64 -- so a real's result, and
        # the BGI's pictures, are x64's and Windows's everywhere)
        inc = ['-I' + lang, '-I' + os.path.join(gx, 'include'), '-Iaesxcl/ncomp', '-ffp-contract=off'] + self.gxflags + self.axinc()

        def c(d):
            return sorted(glob.glob(os.path.join(d, '*.c')))
        libs = [('gxrt', c(os.path.join(lang, 'gxrt'))), ('nprt', c(os.path.join(lang, 'nprt'))),
                ('bgi', c(os.path.join(lang, 'bgi'))), ('gx', c(gx)),
                ('gxbasic', c(os.path.join(gx, 'basic')) + [os.path.join(lang, 'ncomp', 'ncdialog.c')]),
                ('gxpgui', c(os.path.join(gx, 'pascal')))]
        libdir = os.path.join(self.sdk, 'lib')
        # (not bsd_compat.h: its readlink is libaesxcl's, which a program without forms has not -- gxrt asks the BSDs'
        # kernel itself)
        own = [a for i, a in enumerate(self.inc) if a != '-include' and (i == 0 or self.inc[i - 1] != '-include')]
        for name, srcs in libs:
            objs = self.compile('gx_' + name, srcs, inc, own)
            if name == 'nprt':              # (gxPascal group 4: zlib-ng's C in it, linked when used)
                for tname, tsrcs, tflags in third.groups('linux'):
                    objs += self.compile('gx_' + tname, tsrcs, inc + tflags, own)
            a = os.path.join(libdir, 'lib%s.a' % name)
            if os.path.exists(a):
                os.remove(a)
            r = subprocess.run([os.path.join(LLVM, 'bin', 'llvm-ar.exe'), 'rcs', a] + objs, capture_output=True, text=True)
            if r.returncode:
                die('%s: lib%s.a: %s' % (self.name, name, r.stdout + r.stderr))
        top = os.path.join(self.sdk, 'include')
        for sub, files in (('gxrt', [os.path.join(lang, 'gxrt', 'gxrt.h'), os.path.join(lang, 'gxrt', 'gxrt.inl')]),
                           ('nprt', [os.path.join(lang, 'nprt', 'nprt.h')]),
                           ('osapp', [os.path.join(gx, 'include', 'osapp', 'osmain.h')]),
                           ('ncomp', [os.path.join(build.REPO, 'aesxcl', 'ncomp', 'ncomp.h'),
                                      os.path.join(build.REPO, 'aesxcl', 'ncomp', 'ncompc.h'),
                                      os.path.join(gx, 'include', 'ncomp', 'ncomprt.h')]),
                           ('', [os.path.join(lang, 'bgi', 'graphics.h')])):
            os.makedirs(os.path.join(top, sub), exist_ok=True)
            for f in files:
                shutil.copyfile(f, os.path.join(top, sub, os.path.basename(f)))
        print('cross: %s: gx\'s libraries (%s)' % (self.name, ', '.join('lib%s.a' % n for n, _ in libs)), flush=True)

    def cxxinc(self):
        """FreeBSD's C++: the oldest libc++ it runs on, FreeBSD 15.1's (LLVM 19: sysroot-extra's, the VM's
        /usr/include/c++/v1) -- not clang's own (llvm-mingw's include\\c++\\v1, LLVM 23) nor FreeBSD 14.5's (the
        sysroot's, LLVM 21), whose programs want symbols 15.1's libc++.so.1 lacks (std::__1::__hash_memory); a newer
        libc++.so.1 runs what an older one's headers made.  Linux's and NetBSD's: GCC's libstdc++, the sysroot's"""
        if self.netbsd:
            return self.cxxlib
        if not self.freebsd:
            return []
        v1 = os.path.join(self.extra, 'include', 'c++', 'v1')
        if not os.path.isdir(v1):
            v1 = os.path.join(self.root, 'usr', 'include', 'c++', 'v1')
        return ['-nostdinc++', '-isystem', v1.replace('\\', '/')]

    def axinc(self):
        return ['-DAESXCL_X11', '-Iaesxcl', '-Iaesxcl/form', '-Iaesxcl/ncomp', '-Iaesxcl/posix']

    def tests(self, so):
        """NAME\\out: the tests' programs (linux\\build.sh's out/), linked with the library in out/lib"""
        shutil.rmtree(self.out, ignore_errors=True)
        lib = os.path.join(self.out, 'lib')
        os.makedirs(lib)
        shutil.copyfile(so, os.path.join(lib, 'libaesxcl.so'))
        use = ['-L' + os.path.dirname(so), '-laesxcl'] + self.ldpath + self.libs

        def prog(group, srcs, out, extra=(), up='..', more=()):
            objs = self.compile(group, srcs, extra)
            self.link(objs + list(more), os.path.join(self.out, out), ['-Wl,-rpath,$ORIGIN/%s/lib' % up] + use)
        prog('hello', ['spike/hello.c'], 'bin/hello')
        for n in DEMOS:
            prog('demo_' + n, ['aesxcl/demo/%s.c' % n], 'demos/ax' + n, self.axinc())
        prog('demo_axfolder', ['web/axfolder.c'], 'demos/axfolder', self.axinc())
        prog('demo_cppdemo', ['aesxcl/demo/cpp/Project1.cpp', 'aesxcl/demo/cpp/Unit1.cpp'], 'demos/axcppdemo',
             self.axinc())
        # GemX's Notepad (L5): Scintilla and Lexilla in it (not the SDK's: hidden there)
        sci = self.sci()
        sciobjs = self.compile('sci', files('sci/scintilla/src/*.cxx') + files('sci/lexilla/lexlib/*.cxx') +
                               ['sci/lexilla/lexers/%s.cxx' % n for n in build.LEXERS], self.axinc() + sci)
        prog('notepad', files('apps/notepad/*.c') + files('apps/notepad/*.cxx'), 'apps/Notepad.gbx/Notepad',
             self.axinc() + sci, '../..', sciobjs)
        np = os.path.join(self.out, 'apps', 'Notepad.gbx')
        os.makedirs(os.path.join(np, 'lang', 'po'))
        shutil.copyfile(os.path.join(STAGE, 'apps', 'notepad', 'res', 'res_notepad', 'strings.msg'),
                        os.path.join(np, 'lang', 'strings.msg'))
        for p in glob.glob(os.path.join(STAGE, 'apps', 'notepad', 'po', '*.po')):
            shutil.copy(p, os.path.join(np, 'lang', 'po'))
        for d in ('bin', 'demos', 'apps/Notepad.gbx'):
            shutil.copytree(os.path.join(STAGE, 'fonts'), os.path.join(self.out, *d.split('/'), 'fonts'))
        shutil.copytree(os.path.join(STAGE, 'aesxcl', 'demo', 'lang'), os.path.join(self.out, 'demos', 'lang'))
        shutil.copyfile(os.path.join(STAGE, 'aesxcl', 'demo', 'cpp', 'Unit1.dfm'), os.path.join(self.out, 'demos', 'Unit1.dfm'))
        shutil.copytree(os.path.join(STAGE, 'spike', 'testdata', 'rsc'), os.path.join(self.out, 'demos', 'rsc'))
        print('cross: %s: %s (hello, %d demos, Notepad)' % (self.name, self.out, len(DEMOS) + 2), flush=True)


STDTHREADS = ('call_once', 'cnd_broadcast', 'cnd_destroy', 'cnd_init', 'cnd_signal', 'cnd_timedwait', 'cnd_wait',
              'mtx_destroy', 'mtx_init', 'mtx_lock', 'mtx_timedlock', 'mtx_trylock', 'mtx_unlock', 'thrd_create',
              'thrd_current', 'thrd_detach', 'thrd_equal', 'thrd_exit', 'thrd_join', 'thrd_sleep', 'thrd_yield',
              'tss_create', 'tss_delete', 'tss_get', 'tss_set')    # (FreeBSD's libstdthreads.so.0: all FBSD_1.3)


# (A12) targets without gettext's libintl (FreeBSD riscv64: no ports packages): linux/nointl.c's in libaesxcl
NOINTL = ('freebsd-riscv64',)
VMS = {     # the systems' own, for -extra: the VM, its SSH port
    'freebsd': (os.environ.get('AXL_FREEBSD_VM', r'D:\98.VMs\Qemu\x64\FreeBSD'), os.environ.get('AXL_FREEBSD_PORT', '2224')),
    'linux': (os.environ.get('AXL_DEBIAN_VM', r'D:\98.VMs\Qemu\x64\Debian12'), os.environ.get('AXL_DEBIAN_PORT', '2223')),
}
# -extra linux-*: the GUI libraries' headers and the libraries with all they need, from the Debian VM, copied as files
# (no links) into /tmp/axl-extra/usr, the C library's own left to the sysroot.  The headers: the VM's /usr/include (its
# -dev packages, L1's; Multi-Arch: same, every CPU's the same).  The libraries (SONAMES: the closure ldd gives on x64,
# each CPU's the same packages): the VM's own /usr/lib/TRIPLET for x64 and i386 (the VM has both), else the packages
# linux/debian-debs.sh fetched into the VM's ~/axl-debs/ARCH, unpacked; each link name (libcairo.so) a copy of its file.
SONAMES = ('libX11.so.6', 'libXau.so.6', 'libXdmcp.so.6', 'libXext.so.6', 'libXrender.so.1', 'libbrotlicommon.so.1',
           'libbrotlidec.so.1', 'libbsd.so.0', 'libcairo.so.2', 'libexpat.so.1', 'libfontconfig.so.1', 'libfreetype.so.6',
           'libfribidi.so.0', 'libmd.so.0', 'libpixman-1.so.0', 'libpng16.so.16', 'libxcb-render.so.0', 'libxcb-shm.so.0',
           'libxcb.so.1', 'libz.so.1')
DEBARCH = {'linux-arm64': 'arm64', 'linux-arm32': 'armhf'}     # (the CPUs the VM is not: Debian's names)
# (A12) RISC-V's: Debian 13's packages, fetched and checked on Windows (linux\fetch-list.py linux\riscv64.tsv
# core,gui,guidev AXL_SYSROOTS\dl\riscv64), read here -- no VM; the headers their own -dev packages'
DEBLOCAL = {'linux-riscv64': 'riscv64'}
EXTRA_INCLUDES = ('cairo', 'freetype2', 'fribidi', 'X11', 'fontconfig')


def deb_files(debs):
    """{path: bytes or ('link', target)} of the .deb files' data.tar (untrusted: names normalized, nothing written)"""
    import io, posixpath, tarfile
    got = {}
    for deb in debs:
        data = open(deb, 'rb').read()
        if data[:8] != b'!<arch>\n':
            die('%s: not a .deb' % deb)
        i, tar = 8, None
        while i + 60 <= len(data):
            name = data[i:i + 16].decode('ascii').strip().rstrip('/')
            size = int(data[i + 48:i + 58].decode('ascii').strip())
            if name.startswith('data.tar'):
                tar = data[i + 60:i + 60 + size]
            i += 60 + size + (size & 1)
        with tarfile.open(fileobj=io.BytesIO(tar), mode='r:*') as t:
            for m in t:
                n = posixpath.normpath('/' + m.name.lstrip('./'))
                if m.issym():
                    got[n] = ('link', m.linkname)
                elif m.isfile():
                    got[n] = t.extractfile(m).read()
    return got


def deb_extra(n, usr):
    """sysroot-extra\\NAME\\usr from Debian's packages on Windows (DEBLOCAL): DEBIAN_EXTRA's files"""
    import posixpath
    m = MULTIARCH[n]
    files = deb_files(sorted(glob.glob(os.path.join(SYSROOTS, 'dl', DEBLOCAL[n], '*.deb'))))

    def resolve(p, depth=0):
        v = files.get(p)
        if isinstance(v, tuple) and depth < 16:
            return resolve(posixpath.normpath(posixpath.join(posixpath.dirname(p), v[1])), depth + 1)
        return v

    def put(rel, body):
        to = os.path.join(usr, *rel.split('/'))
        os.makedirs(os.path.dirname(to), exist_ok=True)
        open(to, 'wb').write(body)
    for p in files:
        for h in EXTRA_INCLUDES:
            if p.startswith('/usr/include/%s/' % h):
                body = resolve(p)
                if isinstance(body, bytes):
                    put(p[len('/usr/'):], body)
    lib = 'lib/' + m
    for s in SONAMES:
        body = resolve('/usr/lib/%s/%s' % (m, s)) or resolve('/lib/%s/%s' % (m, s))
        if not isinstance(body, bytes):
            die('-extra: %s: no %s in its Debian packages' % (n, s))
        put('%s/%s' % (lib, s), body)
    for l in ('libcairo', 'libfreetype', 'libfribidi', 'libX11', 'libXext', 'libfontconfig'):
        s = [x for x in SONAMES if x.startswith(l + '.so.')][0]
        shutil.copyfile(os.path.join(usr, lib, s), os.path.join(usr, lib, l + '.so'))
DEBIAN_EXTRA = r'''set -e; M=%s; A=%s; D=/tmp/axl-extra/usr; rm -rf /tmp/axl-extra; mkdir -p $D/include $D/lib/$M
for h in cairo freetype2 fribidi X11 fontconfig; do cp -rL /usr/include/$h $D/include/; done
R=; if [ -n "$A" ]; then
  R=/tmp/axl-extra-root; rm -rf $R; mkdir -p $R
  ls $HOME/axl-debs/$A/*.deb >/dev/null || { echo "no ~/axl-debs/$A: linux/debian-debs.sh $A first" >&2; exit 1; }
  for f in $HOME/axl-debs/$A/*.deb; do dpkg-deb -x $f $R; done
fi
for s in %s; do
  f=$(ls $R/usr/lib/$M/$s $R/lib/$M/$s 2>/dev/null | head -1); [ -n "$f" ] || { echo "no $s" >&2; exit 1; }
  cp -L $f $D/lib/$M/
done
for l in libcairo libfreetype libfribidi libX11 libXext libfontconfig; do cp $D/lib/$M/$l.so.[0-9] $D/lib/$M/$l.so; done
[ -z "$R" ] || rm -rf $R
cd /tmp/axl-extra && tar cf - usr'''


def extra(names):
    """-extra: sysroot-extra\\NAME, what the sysroots lack, from the systems' own VMs (VMS; running).  FreeBSD 14.5's
    base packages: /usr/include's threads.h, bsm\\ (sys/ucred.h's) and c++\\v1 (15.1's libc++, LLVM 19: cxxinc);
    libstdthreads.so, the VM's /usr/lib (x64) and /usr/lib32 (x32) -- for arm64 and arm32 (no such VM) one to link
    with alone, its symbols and their version FreeBSD's, the system's own at run time.  Debian's: the GUI libraries
    (DEBIAN_EXTRA): x64's and x32's the VM's own, arm64's and arm32's Debian's packages (linux/debian-debs.sh)"""
    def get(family, cmd):
        vm, port = VMS[family]
        ssh = build.SSH[:build.SSH.index('-i')] + ['-i', os.path.join(vm, 'ssh', 'id_ed25519'), '-p', port,
                                                   build.USER + '@127.0.0.1']
        r = subprocess.run(ssh + [cmd], capture_output=True)
        if r.returncode or not r.stdout:
            die('-extra: "%s" in the VM failed (is %s running?) %s' % (cmd[:60], vm, r.stderr.decode(errors='replace')))
        return r.stdout
    import io, tarfile
    for n in names:
        if n in DEBLOCAL:
            usr = os.path.join(CTOP, 'sysroot-extra', n, 'usr')
            shutil.rmtree(usr, ignore_errors=True)
            deb_extra(n, usr)
            print('cross: %s: %s (the GUI libraries: %d files, Debian\'s %s packages, on Windows)' %
                  (n, usr, len(os.listdir(os.path.join(usr, 'lib', MULTIARCH[n]))), DEBLOCAL[n]), flush=True)
        elif n.startswith('linux') and n not in BUILDROOT:
            usr = os.path.join(CTOP, 'sysroot-extra', n, 'usr')
            shutil.rmtree(usr, ignore_errors=True)
            m, a = MULTIARCH[n], DEBARCH.get(n, '')
            with tarfile.open(fileobj=io.BytesIO(get('linux', DEBIAN_EXTRA % (m, a, ' '.join(SONAMES))))) as t:
                t.extractall(os.path.dirname(usr), filter='data')
            print('cross: %s: %s (the GUI libraries: %d files, %s)' %
                  (n, usr, len(os.listdir(os.path.join(usr, 'lib', m))),
                   'Debian\'s %s packages' % a if a else 'the Debian VM\'s'), flush=True)
    for n in [n for n in names if n in BUILDROOT]:
        out, triple = BUILDROOT[n]
        root = os.path.join(SYSROOTS, n)
        shutil.rmtree(root, ignore_errors=True)
        os.makedirs(root)
        # (staging's usr, lib and lib32 (a link to lib: libc.so names /lib32/libc.so.6) with their links followed:
        # tarfile makes no links on Windows; a dangling link (etc/mtab and the like) is skipped; beside them GCC's
        # crt*.o and libgcc.a, and libstdc++'s headers, which Buildroot keeps outside staging)
        cmd = ('set -e; cd %s; test -f images/rootfs.ext2; G=$(ls -d host/lib/gcc/%s/*); V=$(basename $G); '
               'rm -rf /tmp/axl-br; mkdir -p /tmp/axl-br/usr/lib/gcc/%s /tmp/axl-br/usr/include/c++; '
               'cp -a $G /tmp/axl-br/usr/lib/gcc/%s/; cp -a host/%s/include/c++/$V /tmp/axl-br/usr/include/c++/; '
               'tar chf - --ignore-failed-read -C staging usr lib lib32 -C /tmp/axl-br usr/lib/gcc usr/include/c++'
               % (out, triple, triple, triple, triple))
        with tarfile.open(fileobj=io.BytesIO(get('linux', cmd))) as t:
            t.extractall(root, filter='data')
        print('cross: %s: %s (Buildroot\'s staging sysroot and GCC\'s %s, from the Debian VM)' %
              (n, root, os.listdir(os.path.join(root, 'usr', 'lib', 'gcc', triple))[0]), flush=True)
    names = [n for n in names if n.startswith('freebsd')]
    inc = get('freebsd', 'cd /usr/include && tar cf - threads.h bsm c++/v1') if names else b''
    libs = {'freebsd-x64': '/usr/lib/libstdthreads.so.0', 'freebsd-x32': '/usr/lib32/libstdthreads.so.0'}
    for n in names:
        usr = os.path.join(CTOP, 'sysroot-extra', n, 'usr')
        shutil.rmtree(usr, ignore_errors=True)
        os.makedirs(os.path.join(usr, 'lib'))
        with tarfile.open(fileobj=io.BytesIO(inc)) as t:
            t.extractall(os.path.join(usr, 'include'), filter='data')
        so = os.path.join(usr, 'lib', 'libstdthreads.so')
        if n in libs:
            open(so, "wb").write(get("freebsd", "cat " + libs[n]))
            how = 'the VM\'s ' + libs[n]
        else:
            src = so[:-3] + '.c'
            open(src, 'w').write(''.join('void %s(void) {}\n' % s for s in STDTHREADS))
            ver = so[:-3] + '.map'
            open(ver, 'w').write('FBSD_1.3 {\n  global: %s;\n  local: *;\n};\n' % '; '.join(STDTHREADS))
            r = subprocess.run([os.path.join(LLVM, 'bin', 'clang.exe'), '--target=' + TARGETS[n], '-fuse-ld=lld',
                                '-shared', '-nostdlib', '-fPIC', '-Wl,-soname,libstdthreads.so.0',
                                '-Wl,--version-script=' + ver, src, '-o', so], capture_output=True, text=True)
            if r.returncode:
                die('-extra: %s: the stub: %s' % (n, r.stdout + r.stderr))
            os.remove(src)
            os.remove(ver)
            how = 'a stub to link with (FBSD_1.3)'
        print('cross: %s: %s (threads.h, bsm, c++/v1; libstdthreads.so: %s)' % (n, usr, how), flush=True)


def main(argv):
    names = [a for a in argv if not a.startswith('-')]
    for n in names:
        if n not in TARGETS:
            die('no target %s (%s)' % (n, ', '.join(TARGETS)))
    if not os.path.exists(os.path.join(LLVM, 'bin', 'clang.exe')):
        die('no clang in %s (AXL_LLVM: llvm-mingw)' % LLVM)
    if '-extra' in argv:
        extra(names or [n for n in TARGETS if n.startswith('freebsd')])
    targets = [Target(n) for n in (names or TARGETS)]
    for t in list(targets):
        missing = t.ready()
        if missing:
            if names:
                die('%s: its sysroot lacks %s' % (t.name, missing[0]))
            print('cross: %s skipped: its sysroot lacks %s' % (t.name, missing[0]), flush=True)
            targets.remove(t)
    build.SRC = STAGE
    build.vendor()
    for t in targets:
        so = t.library()
        t.gx()
        if '-notests' not in argv:
            t.tests(so)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
