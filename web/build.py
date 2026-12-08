# build.py - AESXCL for the web (A10): GemX's libvdi built with Emscripten, and the pages that try it
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\build.py            libaxweb.a (W1: libvdi, gemsys_web.c), the fonts, the page vditest
#
# As spike\build.ps1 does for Windows: GemX's sources (AXWEB_GEMX, default D:\claudelocal\wt\GemX: gem\lib\vdi, its
# headers) are copied into the build and changed there, GemX's own files stay as they are.  The VDI's libraries are
# web\deps.py's (AXWEB_DEPS).  The fonts are a GemX disk's /System/Fonts (AXWEB_FONTS), those named in FONTS, preloaded
# into the page's /System/Fonts, where libvdi looks.  Everything goes to AXWEB_TOP\out (default D:\claudelocal\aesxcl-web):
# lib\libaxweb.a, fonts\, and a folder a page (index.html, its .js, .wasm and .data); web\serve.py serves them.
import os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import emenv  # noqa: E402

GEMX = os.environ.get('AXWEB_GEMX', r'D:\claudelocal\wt\GemX')
TOP = os.environ.get('AXWEB_TOP', r'D:\claudelocal\aesxcl-web')
DEPS = os.environ.get('AXWEB_DEPS', os.path.join(TOP, 'deps', 'usr'))
FONTSRC = os.environ.get('AXWEB_FONTS', r'D:\claudelocal\gemx\out\disk\base0\slot\System\Fonts')
OUT = os.path.join(TOP, 'out')
SRC = os.path.join(OUT, 'src')
OBJ = os.path.join(OUT, 'obj')

SKIP_VDI = ('vdiprint.c', 'meta.c')     # printing and metafiles: none on the web yet (prn_stub.c)
COMPAT = ('osbind.h', 'mintbind.h', 'sound.h', 'libintl.h')     # spike\compat's TOS headers (threads.h ... musl's own)
FONTS = ('UNIFONT.OTF', 'NOTOSANS.TTF', 'NOTOSANB.TTF', 'FIRACODE.TTF', 'FIRACODB.TTF',
         'OFL-UNIFONT.TXT', 'OFL-NOTO.TXT', 'OFL-FIRA.TXT')
DEPLIBS = ['-lcairo', '-lpixman-1', '-lfreetype', '-lpng16', '-lz', '-lfribidi']
CFLAGS = ['-O2', '-g0', '-std=gnu11', '-w']


def die(msg):
    print('build: ' + msg)
    sys.exit(1)


def run(cmd, env):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode:
        print('build: failed: ' + ' '.join(os.path.basename(c) if i == 0 else c for i, c in enumerate(cmd[:1])) +
              ' ' + ' '.join(cmd[1:])[-300:])
        print((r.stdout + r.stderr)[-3000:])
        return False
    return True


def vendor():
    """GemX's sources into out\\src: vdi, the headers it takes from aes, sys and tos; spike's TOS headers"""
    shutil.rmtree(SRC, ignore_errors=True)
    g = os.path.join(GEMX, 'gem', 'lib')
    if not os.path.isdir(g):
        die('no %s (AXWEB_GEMX: a GemX checkout)' % g)
    shutil.copytree(os.path.join(g, 'vdi'), os.path.join(SRC, 'vdi'))
    for sub, names in (('sys', ('gemsys.h',)), ('aes', ('gemshm.h',)), ('theme', ())):
        os.makedirs(os.path.join(SRC, sub), exist_ok=True)
        for n in names:
            shutil.copy(os.path.join(g, sub, n), os.path.join(SRC, sub, n))
    shutil.copy(os.path.join(g, 'aes', 'gemshm.h'), os.path.join(SRC, 'vdi', 'gemshm.h'))
    os.makedirs(os.path.join(SRC, 'tos'))
    shutil.copy(os.path.join(GEMX, 'lib', 'tos', 'include', 'basepage.h'), os.path.join(SRC, 'tos', 'basepage.h'))
    os.makedirs(os.path.join(SRC, 'compat'))
    for n in COMPAT:
        shutil.copy(os.path.join(REPO, 'spike', 'compat', n), os.path.join(SRC, 'compat', n))


def includes():
    d = DEPS
    return (['-I' + os.path.join(SRC, s) for s in ('compat', 'vdi', 'sys', 'tos')] +
            ['-I' + os.path.join(d, 'include', s) for s in ('', 'cairo', 'freetype2', 'pixman-1', 'fribidi')])


def compile_lib(env):
    """libaxweb.a: libvdi and gemsys_web.c"""
    shutil.rmtree(OBJ, ignore_errors=True)
    os.makedirs(OBJ)
    cc = emenv.tools()['emcc']
    srcs = [os.path.join(SRC, 'vdi', f) for f in sorted(os.listdir(os.path.join(SRC, 'vdi')))
            if f.endswith('.c') and f not in SKIP_VDI]
    srcs += [os.path.join(HERE, 'gemsys_web.c'), os.path.join(REPO, 'spike', 'prn_stub.c')]
    objs, failed = [], []
    for s in srcs:
        o = os.path.join(OBJ, os.path.splitext(os.path.basename(s))[0] + '.o')
        if run([cc] + CFLAGS + includes() + ['-c', s, '-o', o], env):
            objs.append(o)
        else:
            failed.append(os.path.basename(s))
    if failed:
        die('%d failed: %s' % (len(failed), ' '.join(failed)))
    lib = os.path.join(OUT, 'lib', 'libaxweb.a')
    os.makedirs(os.path.dirname(lib), exist_ok=True)
    if os.path.exists(lib):
        os.remove(lib)
    if not run([emenv.tools()['emar'], 'rcs', lib] + objs, env):
        die('emar')
    print('build: %s (%d objects)' % (lib, len(objs)))
    return lib


def fonts():
    d = os.path.join(OUT, 'fonts')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    for n in FONTS:
        p = os.path.join(FONTSRC, n)
        if not os.path.exists(p):
            die('no %s (AXWEB_FONTS: a GemX disk\'s /System/Fonts)' % p)
        shutil.copy(p, os.path.join(d, n))
    return d


def page(name, sources, lib, fontdir, env, extra=()):
    """a page: index.html (web\\shell.html), the program's .js, .wasm and the fonts' .data"""
    d = os.path.join(OUT, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    cmd = ([emenv.tools()['emcc']] + CFLAGS + includes() + list(sources) + [lib, '-L' + os.path.join(DEPS, 'lib')] +
           DEPLIBS + ['-sASYNCIFY', '-sALLOW_MEMORY_GROWTH', '-sINITIAL_MEMORY=64MB', '-sSTACK_SIZE=1MB',
                      '-sASYNCIFY_STACK_SIZE=65536', '--shell-file', os.path.join(HERE, 'shell.html'),
                      '--preload-file', fontdir.replace('\\', '/') + '@/System/Fonts',
                      '-o', os.path.join(d, 'index.html')] + list(extra))
    if not run(cmd, env):
        die('page ' + name)
    print('build: %s' % os.path.join(d, 'index.html'))


def main(argv):
    env = emenv.environ()
    if not os.path.exists(os.path.join(DEPS, 'lib', 'libcairo.a')):
        die('no %s (py -I web\\deps.py first)' % os.path.join(DEPS, 'lib', 'libcairo.a'))
    vendor()
    lib = compile_lib(env)
    fd = fonts()
    page('vditest', [os.path.join(HERE, 'vditest.c')], lib, fd, env)


if __name__ == '__main__':
    main(sys.argv[1:])
