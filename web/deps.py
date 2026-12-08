# deps.py - the VDI's libraries for the web (A10, W1): zlib (zlib-ng's compatible build), libpng, FreeType, FriBidi,
# pixman and cairo, built with Emscripten into one prefix of static libraries
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\deps.py [NAME ...]          all of them, or the ones named (in this order)
#
# The sources are GemX's (its package cache, as its tools/pkg.py unpacked them: AXWEB_SRC, default
# D:\claudelocal\gemx\src\pkg), built out of their trees; nothing is written there.  The prefix is AXWEB_DEPS (default
# D:\claudelocal\aesxcl-web\deps), the build folders beside it.  The tools: Emscripten (AXWEB_EMSDK, default
# D:\claudelocal\emsdk, activated), meson and ninja (AXWEB_MESON: a Python with meson, default GemX's venv), CMake on
# the PATH, pkg-config (AXWEB_PKGCONFIG, default GemX's host one).
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import emenv  # noqa: E402

SRC = os.environ.get('AXWEB_SRC', r'D:\claudelocal\gemx\src\pkg')
TOP = os.environ.get('AXWEB_TOP', r'D:\claudelocal\aesxcl-web')
DEPS = os.environ.get('AXWEB_DEPS', os.path.join(TOP, 'deps'))
USR = os.path.join(DEPS, 'usr')         # (prefix /usr, installed under DEPS: meson wants a prefix with no drive)
BUILD = os.path.join(TOP, 'build')
PY = os.environ.get('AXWEB_MESON', r'D:\claudelocal\tools-venv\mesa\Scripts\python.exe')
NINJA = os.path.join(os.path.dirname(PY), 'ninja.exe')
PKGCONFIG = os.environ.get('AXWEB_PKGCONFIG', r'D:\claudelocal\gemx\host\bin\pkg-config.exe')
# the build machine's C compiler, for a library's generators run while it builds (FriBidi's tables)
HOSTCC = os.environ.get('AXWEB_HOSTCC', r'D:\claudelocal\llvm-mingw\llvm-mingw-20261020-ucrt-x86_64\bin\clang.exe')
CFLAGS = ['-O2']

# name: (style, source folder, options)
DEPLIST = [
    ('zlib', 'cmake', 'zlib-ng', ['-DZLIB_COMPAT=ON', '-DZLIB_ENABLE_TESTS=OFF', '-DZLIBNG_ENABLE_TESTS=OFF',
                                  '-DWITH_GTEST=OFF', '-DWITH_OPTIM=OFF', '-DWITH_NATIVE_INSTRUCTIONS=OFF']),
    ('libpng', 'cmake', 'libpng', ['-DPNG_SHARED=OFF', '-DPNG_TESTS=OFF', '-DPNG_TOOLS=OFF', '-DPNG_HARDWARE_OPTIMIZATIONS=OFF',
                                   # (Emscripten's toolchain looks in its own sysroot only: zlib's place given)
                                   '-DZLIB_LIBRARY=' + USR.replace('\\', '/') + '/lib/libz.a',
                                   '-DZLIB_INCLUDE_DIR=' + USR.replace('\\', '/') + '/include']),
    ('freetype', 'meson', 'freetype', ['-Dbrotli=disabled', '-Dbzip2=disabled', '-Dharfbuzz=disabled', '-Dmmap=disabled',
                                       '-Dpng=enabled', '-Dzlib=system', '-Dtests=disabled']),
    ('fribidi', 'meson', 'fribidi', ['-Ddocs=false', '-Dtests=false', '-Dbin=false']),
    ('pixman', 'meson', 'pixman', ['-Dgnu-inline-asm=disabled', '-Dlibpng=disabled', '-Dgtk=disabled', '-Dopenmp=disabled',
                                   '-Dtests=disabled', '-Ddemos=disabled', '-Dtls=disabled', '-Dtimers=false',
                                   '-Dmmx=disabled', '-Dsse2=disabled', '-Dssse3=disabled', '-Dvmx=disabled',
                                   '-Darm-simd=disabled', '-Dneon=disabled', '-Da64-neon=disabled',
                                   '-Dmips-dspr2=disabled', '-Dloongson-mmi=disabled', '-Drvv=disabled']),
    ('cairo', 'meson', 'cairo', ['-Dfontconfig=disabled', '-Dfreetype=enabled', '-Dpng=enabled', '-Dzlib=enabled',
                                 '-Dtee=disabled', '-Dxcb=disabled', '-Dxlib=disabled', '-Dquartz=disabled',
                                 '-Ddwrite=disabled', '-Dtests=disabled', '-Dlzo=disabled', '-Dglib=disabled',
                                 '-Dspectre=disabled', '-Dsymbol-lookup=disabled']),
]

# libraries whose own programs do not link for the web (cairo's script tools ask for threads): only these targets are
# built, and only the files tagged devel installed
TARGETS = {'cairo': ['src/cairo:static_library', 'util/cairo-script/cairo-script-interpreter:static_library']}


def die(msg):
    print('deps: ' + msg)
    sys.exit(1)


def run(cmd, env, cwd=None):
    print('deps: ' + ' '.join(cmd))
    r = subprocess.run(cmd, env=env, cwd=cwd)
    if r.returncode:
        die('failed (%d): %s' % (r.returncode, cmd[0]))


def fw(p):
    return p.replace('\\', '/')


def cross_file(env):
    """meson's cross file for Emscripten: its compiler drivers, GemX's pkg-config over the prefix"""
    p = os.path.join(BUILD, 'emscripten.cross')
    tools = emenv.tools()
    q = lambda v: '[' + ', '.join("'%s'" % x for x in v) + ']'
    with open(p, 'w', newline='\n') as f:
        f.write("[binaries]\nc = '%s'\ncpp = '%s'\nar = '%s'\nranlib = '%s'\npkg-config = '%s'\n\n"
                % (fw(tools['emcc']), fw(tools['em++']), fw(tools['emar']), fw(tools['emranlib']), fw(PKGCONFIG)))
        f.write("[built-in options]\nc_args = %s\ncpp_args = %s\ndefault_library = 'static'\nbuildtype = 'release'\n"
                "prefix = '/usr'\nlibdir = 'lib'\n\n" % (q(CFLAGS), q(CFLAGS)))
        f.write("[host_machine]\nsystem = 'emscripten'\ncpu_family = 'wasm32'\ncpu = 'wasm32'\nendian = 'little'\n")
    return p


def pc_files(name):
    """CMake's pkg-config files as meson's are: prefix /usr, read through the sysroot (PKG_CONFIG_SYSROOT_DIR); libpng's
    static build writes none, so its own is made"""
    d = os.path.join(USR, 'lib', 'pkgconfig')
    os.makedirs(d, exist_ok=True)
    for f in os.listdir(d):
        p = os.path.join(d, f)
        t = open(p, encoding='utf-8').read()
        u = '\n'.join('prefix=/usr' if l.startswith('prefix=') else l.replace(fw(USR), '/usr') for l in t.split('\n'))
        if u != t:
            open(p, 'w', encoding='utf-8', newline='\n').write(u)
    if name == 'libpng' and not os.path.exists(os.path.join(d, 'libpng16.pc')):
        pc = ('prefix=/usr\nlibdir=${prefix}/lib\nincludedir=${prefix}/include/libpng16\n\nName: libpng\n'
              'Description: Loads and saves PNG files\nVersion: 1.6\nRequires.private: zlib\n'
              'Libs: -L${libdir} -lpng16\nCflags: -I${includedir}\n')
        for n in ('libpng16.pc', 'libpng.pc'):
            open(os.path.join(d, n), 'w', newline='\n').write(pc)


def build(name, style, src, opts, env):
    s = os.path.join(SRC, src)
    if not os.path.isdir(s):
        die('no %s (AXWEB_SRC: GemX\'s package cache)' % s)
    b = os.path.join(BUILD, name)
    shutil.rmtree(b, ignore_errors=True)
    os.makedirs(b)
    if style == 'cmake':
        tc = os.path.join(emenv.EMSDK, 'upstream', 'emscripten', 'cmake', 'Modules', 'Platform', 'Emscripten.cmake')
        run(['cmake', '-G', 'Ninja', '-DCMAKE_MAKE_PROGRAM=' + fw(NINJA), '-DCMAKE_TOOLCHAIN_FILE=' + fw(tc),
             '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_INSTALL_PREFIX=' + fw(USR), '-DCMAKE_PREFIX_PATH=' + fw(USR),
             '-DBUILD_SHARED_LIBS=OFF', '-DCMAKE_C_FLAGS=' + ' '.join(CFLAGS), '-S', s, '-B', b] + opts, env)
        run(['cmake', '--build', b], env)
        run(['cmake', '--install', b], env)
        pc_files(name)
    else:
        meson = [PY, '-m', 'mesonbuild.mesonmain']
        native = os.path.join(BUILD, 'native.ini')
        with open(native, 'w', newline='\n') as f:
            f.write("[binaries]\nc = '%s'\nar = '%s'\n" % (fw(HOSTCC), fw(os.path.join(os.path.dirname(HOSTCC), 'llvm-ar.exe'))))
        run(meson + ['setup', '--cross-file', cross_file(env), '--native-file', native, b, s] + opts, env)
        run(meson + ['compile', '-C', b] + TARGETS.get(name, []), env)
        run(meson + ['install', '-C', b, '--no-rebuild', '--destdir', fw(DEPS)] + (['--tags', 'devel'] if name in TARGETS else []), env)


def main(argv):
    names = [a for a in argv if not a.startswith('-')]
    env = emenv.environ()
    env['PKG_CONFIG_LIBDIR'] = os.path.join(USR, 'lib', 'pkgconfig')
    env['PKG_CONFIG_PATH'] = env['PKG_CONFIG_LIBDIR']
    env['PKG_CONFIG_SYSROOT_DIR'] = fw(DEPS)
    env['PATH'] = os.path.dirname(NINJA) + os.pathsep + env['PATH']
    os.makedirs(BUILD, exist_ok=True)
    for name, style, src, opts in DEPLIST:
        if not names or name in names:
            build(name, style, src, opts, env)
    print('deps: done, in ' + DEPS)


if __name__ == '__main__':
    main(sys.argv[1:])
