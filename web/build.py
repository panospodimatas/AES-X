# build.py - AESXCL for the web (A10): GemX's VDI, AES and AES server built with Emscripten, and the pages that try them
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\build.py            the libraries, the fonts and the pages
#
# As spike\build.ps1 does for Windows: GemX's sources (AXWEB_GEMX, default D:\claudelocal\wt\GemX) are copied into the
# build -- gem\lib\{vdi,aes,theme,sys} and gem\server as lib\... and server\, GemX's own layout, so that their own
# relative includes hold -- and changed there (patch()); GemX's files stay as they are.  The VDI's libraries are
# web\deps.py's (AXWEB_DEPS).  The fonts are a GemX disk's /System/Fonts (AXWEB_FONTS), those named in FONTS, preloaded
# into the page's /System/Fonts, where libvdi looks.  Everything goes to AXWEB_TOP\out (default D:\claudelocal\aesxcl-web):
#   lib\libaxvdi.a   W1: GemX's libvdi, web\gemsys_web.c (the screen a canvas, the TOS calls)
#   lib\libaxaes.a   W2: GemX's libaes and its theme, GEM.PRG's window manager, menu bar and shell (server\wind.c,
#                    menu.c, shel.c) with web\gem_web.c in place of its gem.c: the AES's server inside the page
#   fonts\, and a folder a page (index.html, its .js, .wasm and .data); web\serve.py serves them.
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
SKIP_AES = ('xlate.c',)                 # messages' pointers copied between processes: one process here (aes_stub_web.c)
SERVER = ('wind.c', 'menu.c', 'shel.c')     # GEM.PRG's own; web\gem_web.c is its gem.c
COMPAT = ('osbind.h', 'mintbind.h', 'sound.h', 'libintl.h')     # spike\compat's TOS headers (threads.h ... musl's own)
FONTS = ('UNIFONT.OTF', 'NOTOSANS.TTF', 'NOTOSANB.TTF', 'FIRACODE.TTF', 'FIRACODB.TTF',
         'OFL-UNIFONT.TXT', 'OFL-NOTO.TXT', 'OFL-FIRA.TXT')
DEPLIBS = ['-lcairo', '-lpixman-1', '-lfreetype', '-lpng16', '-lz', '-lfribidi']
CFLAGS = ['-O2', '-g0', '-std=gnu11', '-D_GNU_SOURCE', '-w']


def die(msg):
    print('build: ' + msg)
    sys.exit(1)


def run(cmd, env):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    if r.returncode:
        print('build: failed: ' + os.path.basename(cmd[0]) + ' ' + ' '.join(cmd[1:])[-300:])
        print((r.stdout + r.stderr)[-3000:])
        return False
    return True


def patch(path, old, new):
    """a change to a vendored file, as a string replaced: it must find its text (GemX's files have CRLF)"""
    t = open(path, encoding='utf-8', newline='').read()
    if '\r\n' in t:
        old, new = old.replace('\n', '\r\n'), new.replace('\n', '\r\n')
    if old not in t:
        die('patch: "%s" not found in %s' % (old.split('\n')[0], path))
    open(path, 'w', encoding='utf-8', newline='').write(t.replace(old, new))


def vendor():
    """GemX's sources into out\\src, in GemX's layout; spike's TOS headers; the changes they need here"""
    shutil.rmtree(SRC, ignore_errors=True)
    g = os.path.join(GEMX, 'gem')
    if not os.path.isdir(g):
        die('no %s (AXWEB_GEMX: a GemX checkout)' % g)
    for d in ('vdi', 'aes', 'theme', 'sys'):
        shutil.copytree(os.path.join(g, 'lib', d), os.path.join(SRC, 'lib', d))
    shutil.copy(os.path.join(g, 'lib', 'aes', 'gemshm.h'), os.path.join(SRC, 'lib', 'vdi', 'gemshm.h'))
    os.makedirs(os.path.join(SRC, 'server'))
    for n in SERVER + ('gemsrv.h',):
        shutil.copy(os.path.join(g, 'server', n), os.path.join(SRC, 'server', n))
    os.makedirs(os.path.join(SRC, 'tos'))
    shutil.copy(os.path.join(GEMX, 'lib', 'tos', 'include', 'basepage.h'), os.path.join(SRC, 'tos', 'basepage.h'))
    os.makedirs(os.path.join(SRC, 'compat'))
    for n in COMPAT:
        shutil.copy(os.path.join(REPO, 'spike', 'compat', n), os.path.join(SRC, 'compat', n))
    # the object library's hooks GEM.PRG's menu.c has for itself (its screen, no window clipping) are libaes's here:
    # one object library in the page, the program's
    m = os.path.join(SRC, 'server', 'menu.c')
    for kind, name, body in (('short', 'wind_get_grect', '(short handle, short field, GRECT *r)\n{\n    (void)handle'),
                             ('short', 'aes_screen_handle', '(void)\n{\n    return vh;'),
                             ('int', 'aes_screen_width', '(void)\n{\n    return (int)gs->width;'),
                             ('int', 'aes_screen_height', '(void)\n{\n    return (int)gs->height;')):
        patch(m, '%s %s%s' % (kind, name, body), 'static __attribute__((unused)) %s srv_%s%s' % (kind, name, body))
    # a page is one program: its bar is that program's menus alone -- not GemX's system status at the right (the
    # keyboard in force, the network, the sound, the clock: the browser's and the computer's own)
    patch(m, 'static void status_layout(void)\n{\n',
          'static void status_layout(void)\n{\n    st_left = (short)gs->width;                 /* (a page: no system status) */\n'
          '    if (st_left)\n        return;\n')
    patch(m, 'static void status_paint(short from)\n{\n',
          'static void status_paint(short from)\n{\n    if (from >= (short)gs->width)              /* (a page: no system status) */\n'
          '        return;\n')


def includes():
    d = DEPS
    return (['-I' + os.path.join(HERE, 'compat'), '-I' + os.path.join(SRC, 'compat')] +
            ['-I' + os.path.join(SRC, 'lib', s) for s in ('vdi', 'aes', 'theme', 'sys')] +
            ['-I' + os.path.join(SRC, s) for s in ('server', 'tos')] +
            ['-I' + os.path.join(d, 'include', s) for s in ('', 'cairo', 'freetype2', 'pixman-1', 'fribidi')])


def library(env, name, srcs):
    """lib\\NAME.a from the sources, their objects in obj\\NAME"""
    cc = emenv.tools()['emcc']
    od = os.path.join(OBJ, name)
    shutil.rmtree(od, ignore_errors=True)
    os.makedirs(od)
    objs, failed = [], []
    for s in srcs:
        o = os.path.join(od, os.path.basename(os.path.dirname(s)) + '_' + os.path.splitext(os.path.basename(s))[0] + '.o')
        if run([cc] + CFLAGS + includes() + ['-c', s, '-o', o], env):
            objs.append(o)
        else:
            failed.append(os.path.basename(s))
    if failed:
        die('%d failed: %s' % (len(failed), ' '.join(failed)))
    lib = os.path.join(OUT, 'lib', name + '.a')
    os.makedirs(os.path.dirname(lib), exist_ok=True)
    if os.path.exists(lib):
        os.remove(lib)
    if not run([emenv.tools()['emar'], 'rcs', lib] + objs, env):
        die('emar')
    print('build: %s (%d objects)' % (lib, len(objs)))
    return lib


def cfiles(d, skip=()):
    return [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith('.c') and f not in skip]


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


def page(name, sources, libs, fontdir, env, extra=()):
    """a page: index.html (web\\shell.html), the program's .js, .wasm and the fonts' .data"""
    d = os.path.join(OUT, name)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    cmd = ([emenv.tools()['emcc']] + CFLAGS + includes() + list(sources) + list(libs) +
           ['-L' + os.path.join(DEPS, 'lib')] + DEPLIBS +
           ['-sASYNCIFY', '-sALLOW_MEMORY_GROWTH', '-sINITIAL_MEMORY=64MB', '-sSTACK_SIZE=1MB',
            '-sASYNCIFY_STACK_SIZE=65536', '-sEXPORTED_RUNTIME_METHODS=ENV',
            '--shell-file', os.path.join(HERE, 'shell.html'),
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
    lib = os.path.join(SRC, 'lib')
    vdi = library(env, 'libaxvdi', cfiles(os.path.join(lib, 'vdi'), SKIP_VDI) +
                  [os.path.join(HERE, 'gemsys_web.c'), os.path.join(REPO, 'spike', 'prn_stub.c')])
    aes = library(env, 'libaxaes', cfiles(os.path.join(lib, 'aes'), SKIP_AES) + cfiles(os.path.join(lib, 'theme')) +
                  [os.path.join(SRC, 'server', n) for n in SERVER] +
                  [os.path.join(HERE, 'gem_web.c'), os.path.join(HERE, 'aes_stub_web.c')])
    fd = fonts()
    page('vditest', [os.path.join(HERE, 'vditest.c')], [vdi], fd, env)
    page('aestest', [os.path.join(HERE, 'aestest.c')], [aes, vdi], fd, env)


if __name__ == '__main__':
    main(sys.argv[1:])
