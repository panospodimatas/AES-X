# cairo-cross.py - the GUI libraries AESXCL links, cross-built where a system has no packages of them (A12)
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\cairo-cross.py NAME [PACKAGE ...]
#
# NAME: freebsd-riscv64 (FreeBSD has no ports packages for riscv64: X11's libraries, expat, libpng, freetype,
# fontconfig, pixman, fribidi and cairo, into the sysroot's /usr/local, where FreeBSD's ports put them) or
# netbsd-riscv32 (pkgsrc has no riscv32 packages: libpng, fribidi and cairo into /usr/pkg; X, freetype, fontconfig and
# pixman are NetBSD's own, the xbase and xcomp sets').  PACKAGE: only those (again), in the build's order.
#
# Built on Windows by AXL_CLANG (a clang with every back end: llvm-all-win, A12) against the sysroot
# (AXL_SYSROOTS\NAME), installed into it (DESTDIR) -- what linux\cross.py then links with, and what linux\test.py sends
# to the system's VM beside the programs.  cairo without glib (no cairo-gobject): no libintl, no glib to build.
# The sources: GemX's pinned tarballs (GEMX_DL\pkg\NAME, tools\pins.txt's checks), X11's from Debian 13's archive (the
# same versions as its riscv64 packages), each checked against the SHA256 its Sources index gives, kept in
# AXL_SYSROOTS\dl\x11src.  The host's tools are GemX's (busybox-w32's sh, make, gperf, pkg-config: GEMX_HOST\bin) and
# meson, cmake and ninja (AXL_TOOLS).
import glob, hashlib, lzma, os, re, shutil, subprocess, sys, tarfile, urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
SYSROOTS = os.environ.get('AXL_SYSROOTS', r'D:\claudelocal\sysroots')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
CLANG = os.environ.get('AXL_CLANG', r'D:\claudelocal\llvm-all-win\bin')
GEMX_DL = os.environ.get('GEMX_DL', r'D:\claudelocal\gemx\dl')
GEMX_HOST = os.environ.get('GEMX_HOST', r'D:\claudelocal\gemx\host')
TOOLS = os.environ.get('AXL_TOOLS', r'D:\claudelocal\tools-venv\mesa\Scripts')
HOSTCC = os.environ.get('AXL_LLVM', r'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64') + r'\bin\clang.exe'
DEBIAN = 'https://deb.debian.org/debian/'

TARGETS = {     # NAME: triple, the libraries' prefix, meson's system, cpu family, the packages
    'freebsd-riscv64': ('riscv64-unknown-freebsd14.5', '/usr/local', 'freebsd', 'riscv64',
                        ['xorgproto', 'xcb-proto', 'libxau', 'libxdmcp', 'xtrans', 'libxcb', 'libx11', 'libxext',
                         'libxrender', 'expat', 'libpng', 'freetype', 'fontconfig', 'pixman', 'fribidi', 'cairo']),
    'netbsd-riscv32': ('riscv32-unknown-netbsd11.1', '/usr/pkg', 'netbsd', 'riscv32', ['libpng', 'fribidi', 'cairo']),
}
X11 = {     # Debian 13's source packages (their .orig tarballs are upstream's)
    'xorgproto': 'pool/main/x/xorgproto/xorgproto_2024.1.orig.tar.gz',
    'xcb-proto': 'pool/main/x/xcb-proto/xcb-proto_1.17.0.orig.tar.gz',
    'libxau': 'pool/main/libx/libxau/libxau_1.0.11.orig.tar.gz',
    'libxdmcp': 'pool/main/libx/libxdmcp/libxdmcp_1.1.5.orig.tar.gz',
    'xtrans': 'pool/main/x/xtrans/xtrans_1.4.0.orig.tar.gz',
    'libxcb': 'pool/main/libx/libxcb/libxcb_1.17.0.orig.tar.gz',
    'libx11': 'pool/main/libx/libx11/libx11_1.8.12.orig.tar.gz',
    'libxext': 'pool/main/libx/libxext/libxext_1.3.4.orig.tar.gz',
    'libxrender': 'pool/main/libx/libxrender/libxrender_0.9.12.orig.tar.gz',
}
GEMX = {'expat': 'expat', 'libpng': 'libpng', 'freetype': 'freetype', 'fontconfig': 'fontconfig', 'pixman': 'pixman',
        'fribidi': 'fribidi', 'cairo': 'cairo'}     # (GemX's dl\pkg folders)
STYLE = {'xorgproto': 'meson', 'expat': 'cmake', 'libpng': 'cmake', 'freetype': 'cmake', 'fontconfig': 'meson',
         'pixman': 'meson', 'fribidi': 'meson', 'cairo': 'meson'}       # (the rest: autotools)
OPTIONS = {
    'xorgproto': ['-Dlegacy=false'],
    'xcb-proto': [],
    'libxau': ['--disable-static'],
    'libxdmcp': ['--disable-static', '--disable-docs'],
    'xtrans': ['--disable-docs'],
    'libxcb': ['--disable-static', '--disable-devel-docs', '--without-doxygen', '--enable-xinput=no'],
    'libx11': ['--disable-static', '--disable-specs', '--without-xmlto', '--without-fop', '--without-xsltproc',
               '--disable-xf86bigfont', '--enable-malloc0returnsnull'],
    'libxext': ['--disable-static', '--disable-specs', '--without-xmlto', '--without-fop', '--without-xsltproc',
                '--enable-malloc0returnsnull'],
    'libxrender': ['--disable-static', '--enable-malloc0returnsnull'],
    'expat': ['-DEXPAT_BUILD_TOOLS=OFF', '-DEXPAT_BUILD_EXAMPLES=OFF', '-DEXPAT_BUILD_TESTS=OFF',
              '-DEXPAT_BUILD_DOCS=OFF', '-DEXPAT_SHARED_LIBS=ON'],
    'libpng': ['-DPNG_STATIC=OFF', '-DPNG_TESTS=OFF', '-DPNG_TOOLS=OFF', '-DPNG_FRAMEWORK=OFF'],
    'freetype': ['-DBUILD_SHARED_LIBS=ON', '-DFT_DISABLE_HARFBUZZ=ON', '-DFT_DISABLE_BROTLI=ON',
                 '-DFT_DISABLE_BZIP2=ON', '-DFT_REQUIRE_PNG=ON', '-DFT_REQUIRE_ZLIB=ON'],
    'fontconfig': ['-Ddoc=disabled', '-Dtests=disabled', '-Dtools=disabled', '-Dcache-build=disabled',
                   '-Dnls=disabled', '-Dxml-backend=expat'],
    'pixman': ['-Dtests=disabled', '-Ddemos=disabled', '-Dgtk=disabled', '-Dlibpng=disabled', '-Dopenmp=disabled'],
    'fribidi': ['-Ddocs=false', '-Dtests=false', '-Dbin=false'],
    'cairo': ['-Dtests=disabled', '-Dglib=disabled', '-Dspectre=disabled', '-Dlzo=disabled',
              '-Dgtk2-utils=disabled', '-Dsymbol-lookup=disabled', '-Dxlib=enabled', '-Dxcb=enabled',
              '-Dzlib=enabled', '-Dpng=enabled', '-Dfreetype=enabled', '-Dfontconfig=enabled'],
}
fw = lambda p: p.replace('\\', '/')


def die(msg):
    print('cairo-cross: ' + msg, flush=True)
    sys.exit(1)


def x11_tarball(name):
    """Debian's .orig tarball of X11[NAME] in AXL_SYSROOTS\\dl\\x11src, checked against Sources.xz's SHA256"""
    dl = os.path.join(SYSROOTS, 'dl', 'x11src')
    path = X11[name]
    to = os.path.join(dl, path.rsplit('/', 1)[1])
    idx = os.path.join(dl, 'Sources.xz')
    if not os.path.exists(idx):
        os.makedirs(dl, exist_ok=True)
        with urllib.request.urlopen(DEBIAN + 'dists/trixie/main/source/Sources.xz') as r:
            open(idx, 'wb').write(r.read())
    text = lzma.decompress(open(idx, 'rb').read()).decode('utf-8', 'replace')
    m = re.search(r'^ ([0-9a-f]{64}) (\d+) %s$' % re.escape(path.rsplit('/', 1)[1]), text, re.M)
    if not m:
        die('%s: not in trixie\'s Sources' % path)
    sha, size = m.group(1), int(m.group(2))
    good = lambda: (os.path.exists(to) and os.path.getsize(to) == size and
                    hashlib.sha256(open(to, 'rb').read()).hexdigest() == sha)
    if not good():
        with urllib.request.urlopen(DEBIAN + path) as r, open(to + '.part', 'wb') as f:
            shutil.copyfileobj(r, f)
        os.replace(to + '.part', to)
        if not good():
            die('%s: not the size or SHA256 trixie\'s Sources gives' % path)
    return to


def source(name, work):
    """the package's source tree (unpacked once into WORK\\src)"""
    if name in X11:
        tarball = x11_tarball(name)
    else:
        got = glob.glob(os.path.join(GEMX_DL, 'pkg', GEMX[name], '*.tar.*'))
        if len(got) != 1:
            die('%s: GemX\'s dl\\pkg\\%s has %d tarballs' % (name, GEMX[name], len(got)))
        tarball = got[0]
    top = os.path.join(work, 'src', name)
    if not os.path.exists(os.path.join(top, '.unpacked')):
        shutil.rmtree(top, ignore_errors=True)
        os.makedirs(top)
        with tarfile.open(tarball) as t:
            t.extractall(top, filter='data')
        open(os.path.join(top, '.unpacked'), 'w').close()
    subs = [d for d in os.listdir(top) if os.path.isdir(os.path.join(top, d))]
    if len(subs) != 1:
        die('%s: %d folders in its tarball' % (name, len(subs)))
    return os.path.join(top, subs[0])


def run(cmd, cwd, env, log):
    exe = cmd[0] if os.path.isabs(cmd[0]) else shutil.which(cmd[0], path=env['PATH'])
    if not exe:
        die('no %s on the PATH' % cmd[0])
    with open(log, 'a', encoding='utf-8', errors='replace') as f:
        f.write('\n$ %s\n' % ' '.join(cmd))
        f.flush()
        r = subprocess.run([exe] + cmd[1:], cwd=cwd, env=env, stdout=f, stderr=subprocess.STDOUT)
    if r.returncode:
        print(open(log, encoding='utf-8', errors='replace').read()[-4000:])
        die('failed: %s (log %s)' % (' '.join(cmd[:3]), log))


class Build:
    def __init__(self, name):
        self.name = name
        self.triple, self.prefix, self.system, self.cpu, self.packages = TARGETS[name]
        self.root = os.path.join(SYSROOTS, name)
        self.work = os.path.join(CTOP, 'cairo-cross', name)
        r, p = fw(self.root), self.prefix
        self.cc = [fw(os.path.join(CLANG, 'clang.exe')), '--target=' + self.triple, '--sysroot=' + r]
        self.cflags = ['-O2', '-fPIC', '-I' + r + p + '/include']
        x = []
        if self.system == 'netbsd':     # (NetBSD's X: /usr/X11R7)
            self.cflags += ['-I' + r + '/usr/X11R7/include']
            x = ['-L' + r + '/usr/X11R7/lib', '-Wl,-rpath-link,' + r + '/usr/X11R7/lib']
        if self.system == 'freebsd':    # (14.5's base packages have no bsm\, sys/ucred.h's: cross.py -extra's)
            self.cflags += ['-isystem', fw(os.path.join(CTOP, 'sysroot-extra', name, 'usr', 'include'))]
        self.ldflags = ['-fuse-ld=lld', '-L' + r + p + '/lib', '-Wl,-rpath-link,' + r + p + '/lib'] + x
        if self.system == 'netbsd':
            self.ldflags += ['-Wl,-rpath,/usr/pkg/lib:/usr/X11R7/lib']
        pc = [r + p + '/lib/pkgconfig', r + p + '/share/pkgconfig', r + p + '/libdata/pkgconfig',
              r + '/usr/libdata/pkgconfig', r + '/usr/lib/pkgconfig']
        if self.system == 'netbsd':
            pc += [r + '/usr/X11R7/lib/pkgconfig', r + '/usr/X11R7/share/pkgconfig']
        e = dict(os.environ)
        e['PATH'] = os.pathsep.join([TOOLS, os.path.join(GEMX_HOST, 'bin'), CLANG, os.path.dirname(HOSTCC),
                                     os.path.join(os.environ['SystemRoot'], 'System32')])
        e.update({'PKG_CONFIG': fw(os.path.join(GEMX_HOST, 'bin', 'pkg-config.exe')),
                  'PKG_CONFIG_LIBDIR': ';'.join(pc), 'PKG_CONFIG_SYSROOT_DIR': r,
                  'BB_OVERRIDE_APPLETS': 'make', 'BB_GLOBBING': '0', 'NINJA': fw(os.path.join(TOOLS, 'ninja.exe'))})
        for k in ('MAKEFLAGS', 'MFLAGS', 'MAKELEVEL', 'SHELL', 'CC', 'CFLAGS', 'LDFLAGS', 'CPPFLAGS'):
            e.pop(k, None)
        self.env = e

    def meson(self, name, src, obj, log):
        cross = os.path.join(obj, 'cross.ini')
        q = lambda l: '[' + ', '.join("'%s'" % a for a in l) + ']'
        tools = fw(CLANG)
        open(cross, 'w').write(
            '[binaries]\nc = %s\ncpp = %s\nar = \'%s/llvm-ar.exe\'\nstrip = \'%s/llvm-strip.exe\'\n'
            'pkg-config = \'%s\'\n\n[built-in options]\nc_args = %s\ncpp_args = %s\nc_link_args = %s\n'
            'cpp_link_args = %s\n\n[properties]\nneeds_exe_wrapper = true\n\n'
            '[host_machine]\nsystem = \'%s\'\ncpu_family = \'%s\'\ncpu = \'%s\'\nendian = \'little\'\n' % (
                q(self.cc), q([self.cc[0].replace('clang.exe', 'clang++.exe')] + self.cc[1:]), tools, tools,
                self.env['PKG_CONFIG'], q(self.cflags), q(self.cflags), q(self.ldflags), q(self.ldflags),
                self.system, self.cpu, self.cpu))
        run([os.path.join(TOOLS, 'meson.exe'), 'setup', '--cross-file=' + fw(cross), '--prefix=' + self.prefix,
             '--libdir=lib', '--buildtype=release', '-Ddefault_library=shared', '--wrap-mode=nofallback']
            + OPTIONS[name] + [fw(obj), fw(src)], obj, self.env, log)
        run([os.path.join(TOOLS, 'ninja.exe'), '-C', fw(obj)], obj, self.env, log)
        e = dict(self.env, DESTDIR=fw(self.root))
        run([os.path.join(TOOLS, 'meson.exe'), 'install', '-C', fw(obj), '--no-rebuild'], obj, e, log)

    def cmake(self, name, src, obj, log):
        r = fw(self.root)
        sysname = {'freebsd': 'FreeBSD', 'netbsd': 'NetBSD'}[self.system]
        run([os.path.join(TOOLS, 'cmake.exe'), '-G', 'Ninja', '-S', fw(src), '-B', fw(obj),
             '-DCMAKE_MAKE_PROGRAM=' + fw(os.path.join(TOOLS, 'ninja.exe')), '-DCMAKE_BUILD_TYPE=Release',
             '-DCMAKE_SYSTEM_NAME=' + sysname, '-DCMAKE_SYSTEM_PROCESSOR=' + self.cpu,
             '-DCMAKE_C_COMPILER=' + self.cc[0], '-DCMAKE_C_COMPILER_TARGET=' + self.triple,
             # (the target in the flags too: libpng's genout.cmake runs the compiler with them, not CMake's target)
             '-DCMAKE_SYSROOT=' + r, '-DCMAKE_C_FLAGS=' + ' '.join(['--target=' + self.triple] + self.cflags),
             '-DCMAKE_EXE_LINKER_FLAGS=' + ' '.join(self.ldflags),
             '-DCMAKE_SHARED_LINKER_FLAGS=' + ' '.join(self.ldflags),
             '-DCMAKE_AR=' + fw(os.path.join(CLANG, 'llvm-ar.exe')),
             '-DCMAKE_RANLIB=' + fw(os.path.join(CLANG, 'llvm-ranlib.exe')),
             '-DCMAKE_FIND_ROOT_PATH=' + r + self.prefix, '-DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER',
             '-DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY', '-DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY',
             '-DCMAKE_INSTALL_PREFIX=' + self.prefix, '-DCMAKE_INSTALL_LIBDIR=lib'] + OPTIONS[name], obj, self.env, log)
        run([os.path.join(TOOLS, 'ninja.exe')], obj, self.env, log)
        run([os.path.join(TOOLS, 'cmake.exe'), '--install', '.'], obj, dict(self.env, DESTDIR=r), log)
        if name == 'libpng':        # (its .pc files and libpng.so not installed when the build machine is Windows)
            lib = os.path.join(self.root, *self.prefix.strip('/').split('/'), 'lib')
            os.makedirs(os.path.join(lib, 'pkgconfig'), exist_ok=True)
            for pc in ('libpng.pc', 'libpng16.pc'):
                shutil.copy(os.path.join(obj, pc), os.path.join(lib, 'pkgconfig', pc))
            shutil.copy(os.path.join(lib, 'libpng16.so'), os.path.join(lib, 'libpng.so'))

    def autotools(self, name, src, obj, log):
        bb = os.path.join(GEMX_HOST, 'bin', 'busybox.exe')
        tools = fw(CLANG)
        e = dict(self.env)
        e.update({'CC': ' '.join(self.cc), 'CFLAGS': ' '.join(self.cflags), 'LDFLAGS': ' '.join(self.ldflags),
                  'AR': tools + '/llvm-ar.exe', 'RANLIB': tools + '/llvm-ranlib.exe', 'NM': tools + '/llvm-nm.exe',
                  'STRIP': tools + '/llvm-strip.exe', 'LD': tools + '/ld.lld.exe',
                  'OBJDUMP': tools + '/llvm-objdump.exe',
                  'CC_FOR_BUILD': fw(HOSTCC), 'CPP_FOR_BUILD': fw(HOSTCC) + ' -E', 'CFLAGS_FOR_BUILD': '-O1',
                  'LDFLAGS_FOR_BUILD': '', 'SH': fw(os.path.join(GEMX_HOST, 'bin', 'sh.exe')),
                  'PYTHON': fw(sys.executable),
                  'TMPDIR': fw(os.path.join(self.work, 'tmp')),
                  'SED': 'sed', 'GREP': 'grep', 'EGREP': 'grep -E', 'FGREP': 'grep -F', 'AWK': 'awk',
                  'MKDIR_P': 'mkdir -p', 'ac_cv_path_SED': 'sed', 'ac_cv_path_GREP': 'grep',
                  'ac_cv_path_EGREP': 'grep -E', 'ac_cv_path_FGREP': 'grep -F',
                  'ac_cv_path_EGREP_TRADITIONAL': 'grep -E', 'gl_cv_posix_shell': 'sh'})
        os.makedirs(e['TMPDIR'], exist_ok=True)
        # X.Org's RAWCPP (libX11's locale files): the preprocessor on its standard input, which clang reads as "-"
        raw = os.path.join(self.work, 'tmp', 'rawcpp')
        open(raw, 'w', newline='\n').write('#!/bin/sh\nexec %s -E -x c "$@" -\n' % ' '.join(self.cc))
        e['RAWCPP'] = fw(raw)
        rel = os.path.relpath(src, obj).replace('\\', '/')
        args = ['--host=' + self.triple, '--build=x86_64-w64-mingw32', '--prefix=' + self.prefix,
                '--libdir=%s/lib' % self.prefix] + OPTIONS[name]
        if name == 'libx11':        # (its keysym headers where pkg-config says, /usr/local/include/X11: in the sysroot)
            args.append('--with-keysymdefdir=%s%s/include/X11' % (fw(self.root), self.prefix))
        if name == 'xcb-proto':     # (its Python package wherever the host's Python is: the host's, not the system's)
            args = ['--prefix=' + self.prefix, '--build=x86_64-w64-mingw32', '--host=x86_64-w64-mingw32']
        run([bb, 'sh', '-c', '%s/configure %s' % (rel, ' '.join("'%s'" % a for a in args))], obj, e, log)
        make = os.path.join(GEMX_HOST, 'bin', 'make.exe')
        run([make, '-j8'], obj, e, log)
        run([make, 'install', 'DESTDIR=' + fw(self.root)], obj, e, log)
        # libtool's archives name their dependencies by the system's paths (/usr/local/lib/libXau.la), which the next
        # package's libtool then reads on Windows: gone, as the distributions' packages have none
        for la in glob.glob(os.path.join(self.root, *self.prefix.strip('/').split('/'), 'lib', '*.la')):
            os.remove(la)

    def package(self, name):
        src = source(name, self.work)
        obj = os.path.join(self.work, 'obj', name)
        shutil.rmtree(obj, ignore_errors=True)
        os.makedirs(obj)
        log = os.path.join(self.work, name + '.log')
        if os.path.exists(log):
            os.remove(log)
        getattr(self, STYLE.get(name, 'autotools'))(name, src, obj, log)
        print('cairo-cross: %s: %s built and installed into %s%s' % (self.name, name, self.root, self.prefix),
              flush=True)


def main(argv):
    if not argv or argv[0] not in TARGETS:
        die('usage: cairo-cross.py NAME [PACKAGE ...] (NAME: %s)' % ', '.join(TARGETS))
    b = Build(argv[0])
    for p in argv[1:]:
        if p not in b.packages:
            die('%s: no package %s (%s)' % (argv[0], p, ' '.join(b.packages)))
    for p in argv[1:] or b.packages:
        b.package(p)


if __name__ == '__main__':
    main(sys.argv[1:])
