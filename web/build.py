# build.py - AESXCL for the web (A10): GemX's VDI, AES and AES server built with Emscripten, and the pages that try them
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\build.py [PAGE...]  the libraries, the fonts and the pages (PAGE...: those of the demos and apps alone)
#
# As spike\build.ps1 does for Windows: GemX's sources (AXWEB_GEMX, default D:\claudelocal\wt\GemX) are copied into the
# build -- gem\lib\{vdi,aes,theme,sys} and gem\server as lib\... and server\, GemX's own layout, so that their own
# relative includes hold -- and changed there (patch()); GemX's files stay as they are.  The VDI's libraries are
# web\deps.py's (AXWEB_DEPS).  The fonts are a GemX disk's /System/Fonts (AXWEB_FONTS), those named in FONTS, preloaded
# into the page's /System/Fonts, where libvdi looks.  Everything goes to AXWEB_TOP\out (default D:\claudelocal\aesxcl-web):
#   lib\libaxvdi.a   W1: GemX's libvdi, web\gemsys_web.c (the screen a canvas, the TOS calls)
#   lib\libaxaes.a   W2: GemX's libaes and its theme, GEM.PRG's window manager, menu bar and shell (server\wind.c,
#                    menu.c, shel.c) with web\gem_web.c in place of its gem.c: the AES's server inside the page
#   lib\libaxxcl.a   W3: AESXCL (aesxcl\: its C, the GemX side ax_*_gemx.c, ncomp\, form\ and the C++Builder layer
#                    cpp\), as GemX's tools\aesxcl.py builds it
#   lib\libaxsci.a   W4: Scintilla and Lexilla (GemX's package cache, AXWEB_PKG), for Notepad: kept between builds
#   bundles\NAME.gbx  W4: a GemX app's bundle as GemX makes it (its words, its forms), preloaded into the page at
#                    /System/Apps/NAME.gbx, where the app finds it beside its program (/proc/self/exe)
#   lib\libgxrt.a, libnprt.a, libbgi.a, libgx.a, libgxbasic.a, libgxpgui.a   (A11 G4) gxBasic's and gxPascal's run
#                    times and forms, as linux\cross.py makes them for a target (lang\src, gx\); their headers in
#                    out\gxinc.  py -I web\build.py gx: these alone (AESXCL's libraries built first)
#   sysfonts\, and a folder a page (index.html, its .js, .wasm and .data); web\serve.py serves them.  The pages: vditest,
#   aestest, and AESXCL's demos (aesxcl\demo, one page each, files they read preloaded where they look).
import concurrent.futures, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import emenv  # noqa: E402
sys.path.insert(0, os.path.join(REPO, 'lang', 'src', 'third'))
import third  # noqa: E402

GEMX = os.environ.get('AXWEB_GEMX', r'D:\claudelocal\wt\GemX')
TOP = os.environ.get('AXWEB_TOP', r'D:\claudelocal\aesxcl-web')
DEPS = os.environ.get('AXWEB_DEPS', os.path.join(TOP, 'deps', 'usr'))
FONTSRC = os.environ.get('AXWEB_FONTS', r'D:\claudelocal\gemx\out\disk\base0\slot\System\Fonts')
PKG = os.environ.get('AXWEB_PKG', r'D:\claudelocal\gemx\src\pkg')     # GemX's unpacked sources (tools\pkg.py)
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
CXXFLAGS = ['-O2', '-g0', '-std=c++17', '-D_GNU_SOURCE', '-fdeclspec', '-w']
AX = os.path.join(REPO, 'aesxcl')
AX_SKIP = ('ax_code.c', 'ax_code_ot.c')  # TCodeEdit: with Scintilla's headers (code_sources)
AX_INC = ['-I' + AX] + ['-I' + os.path.join(AX, d) for d in ('form', 'ncomp', 'posix')]
# AESXCL's demos (GemX's tools\aesxcl.py DEMOS; cppdemo the C++Builder project demo\cpp): NAME -> (sources, the files
# it reads, preloaded: (host path, the page's path))
DEMOS = {n: ([os.path.join(AX, 'demo', n + '.c')], ()) for n in
         ('form1', 'lists', 'layout', 'views', 'tools', 'bars', 'dates', 'canvas', 'paint', 'fonts', 'print', 'order')}
DEMOS['lang'] = ([os.path.join(AX, 'demo', 'lang.c')], ((os.path.join(AX, 'demo', 'lang'), '/home/web_user/lang'),))
DEMOS['cppdemo'] = ([os.path.join(AX, 'demo', 'cpp', n) for n in ('Project1.cpp', 'Unit1.cpp')],   # (tchar.h: AX_INC's posix)
                    ((os.path.join(AX, 'demo', 'cpp', 'Unit1.dfm'), '/home/web_user/Unit1.dfm'),))
DEMOS['rsc'] = ([os.path.join(AX, 'demo', 'rsc.c')], ((os.path.join(REPO, 'spike', 'testdata', 'rsc'), '/home/web_user/rsc'),))
DEMOS['desc'] = ([os.path.join(AX, 'demo', 'desc.c')],    # (its file list's ItemIndex 1: a second file beside the
                 ((os.path.join(AX, 'demo', 'desc.c'), '/home/web_user/desc.c'),))   # picture it writes, as ax0's folder has)
# W8: a TSelectDirectoryDialog in a page (web\axfolder.c, the web's own test program): lang's folder there to be chosen
DEMOS['axfolder'] = ([os.path.join(HERE, 'axfolder.c')], ((os.path.join(AX, 'demo', 'lang'), '/home/web_user/lang'),))
# (a page's working folder is /home/web_user, its HOME (web\shell.html): the files where the demos look, as
# ax0's ~/axdemos)

# W4: GemX's apps (AXWEB_GEMX's apps\NAME, read as they are), as GemX's tools\axapps.py builds them: NAME -> its natural
# name (the bundle's, NAME.gbx\NAME.prg) and whether it is Notepad's kind (Scintilla, Lexilla: tools\axnotepad.py)
APPS = {'notepad': ('Notepad', True)}
LEXERS = ['LexCPP', 'LexMarkdown', 'LexPython', 'LexMake', 'LexProps', 'LexBash', 'LexBatch', 'LexDiff', 'LexAsm',
          'LexNull',                    # (tools\axnotepad.py's)
          'LexPascal', 'LexVB']         # (and TCodeEdit's: aesxcl\ax_code_lex.cxx)
SCI_FLAGS = ['-DPTRDIFF_DOESNT_ALIAS_INT']      # (WebAssembly's ptrdiff_t: a long as wide as an int, RunStyles.cxx's case)


def die(msg):
    print('build: ' + msg)
    sys.exit(1)


def run(cmd, env, cwd=None):
    r = subprocess.run(cmd, env=env, cwd=cwd, capture_output=True, text=True)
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
          '    kb_x = net_x = snd_x = clock_x = (short)(st_left + 100);   /* (its places, and so its hints: none) */\n'
          '    kb_w = clock_w = 0;\n'
          '    if (st_left)\n        return;\n')
    patch(m, 'static short st_left, kb_x, kb_w, net_x, snd_x, clock_x, clock_w;',   # (before a bar is laid out too)
          'static short st_left = 30000, kb_x = 30000, kb_w, net_x = 30000, snd_x = 30000, clock_x = 30000, clock_w;')
    patch(m, 'static void status_paint(short from)\n{\n',
          'static void status_paint(short from)\n{\n    if (from >= (short)gs->width)              /* (a page: no system status) */\n'
          '        return;\n')
    # W5: the browser's look (web\look_web.c) over the theme look() reads, as spike\build.ps1 puts Windows's
    lk = os.path.join(SRC, 'lib', 'aes', 'look.c')
    patch(lk, 'static struct theme the;', 'void aes_native_theme(struct theme *t);\nstatic struct theme the;')
    patch(lk, '    loaded = 1;', '    aes_native_theme(&the);\n    loaded = 1;')
    #   the AES's objects in the browser's controls' font (the theme's UI font), not Noto Sans 10pt by name
    ob = os.path.join(SRC, 'lib', 'aes', 'objc.c')
    patch(ob, 'if (!strcmp(name, "Noto Sans")) {', 'if (!strcmp(name, look()->font[TF_UI].family)) {')
    patch(ob, '        vst_point(vh, 10, &cw, &ch, &bw, &bh);',
          '        vst_point(vh, (short)(look()->font[TF_UI].points > 0 ? look()->font[TF_UI].points : 10), &cw, &ch, &bw, &bh);')
    # W6: the page resized -- GEM.PRG's screen and desktop rectangles set again (web\gem_web.c's page_resized), as
    # wind_init sets them, without its fonts loaded again
    wd = os.path.join(SRC, 'server', 'wind.c')
    patch(wd, 'void wind_init(int w, int h)\n{\n',
          'void wind_screen_size(int w, int h)            /* (AES-X web\\build.py: the page resized) */\n{\n'
          '    screen = (struct wrect){ 0, 0, (int16_t)w, (int16_t)h };\n'
          '    desk = deskall = (struct wrect){ 0, WF_MENU_H, (int16_t)w, (int16_t)(h - WF_MENU_H) };\n}\n\n'
          'void wind_init(int w, int h)\n{\n')
    # W7: the wheel -- the window under the mouse and its owner, for web\gem_web.c's WM_WHEEL (wind_find's window_at)
    patch(wd, 'int wind_mouse_owner(void)\n{\n',
          'int wind_at_owner(int16_t x, int16_t y, int16_t *handle)   /* (AES-X web\\build.py: the wheel) */\n{\n'
          '    int h = window_at(x, y);\n    *handle = (int16_t)h;\n'
          '    return h > 0 && !win[h].hidden && gem_alive(win[h].owner) ? win[h].owner : -1;\n}\n\n'
          'int wind_mouse_owner(void)\n{\n')
    # W8: the windows kept on a smaller page -- each open window that runs past the desktop asked back (WM_MOVED, GEM's
    # way: its program moves it, wind_set) to where it fits, its size kept; one larger than the desktop to its top left
    patch(wd, 'int wind_mouse_owner(void)\n{\n',
          'int wind_keep_in(void)                    /* (AES-X web\\build.py: the page made smaller) */\n{\n'
          '    int asked = 0;\n'
          '    for (int k = 0; k < norder; k++) {\n'
          '        int h = order[k];\n'
          '        if (h <= 0 || win[h].hidden || !gem_alive(win[h].owner))\n            continue;\n'
          '        struct wrect r = win[h].cur;\n'
          '        int x = r.x + r.w > desk.x + desk.w ? desk.x + desk.w - r.w : r.x;\n'
          '        int y = r.y + r.h > desk.y + desk.h ? desk.y + desk.h - r.h : r.y;\n'
          '        if (x < desk.x)\n            x = desk.x;\n'
          '        if (y < desk.y)\n            y = desk.y;\n'
          '        if (x == r.x && y == r.y)\n            continue;\n'
          '        r.x = (int16_t)x, r.y = (int16_t)y;\n'
          '        message(win[h].owner, WM_MOVED, (int16_t)h, r);\n'
          '        asked++;\n    }\n    return asked;\n}\n\n'
          'int wind_mouse_owner(void)\n{\n')
    #   the AES's screen (form_center's, a pop-up's room) is the page's view, not the VDI's framebuffer
    ae = os.path.join(SRC, 'lib', 'aes', 'aes.c')
    for side in ('width', 'height'):
        patch(ae, 'int aes_screen_%s(void)\n{\n    screen_handle();\n    return screen_%s;\n}' % (side, side[0]),
              'void gemsys_view(unsigned *w, unsigned *h);\n'
              'int aes_screen_%s(void)\n{\n    screen_handle();\n    unsigned vw_, vh_;\n    gemsys_view(&vw_, &vh_);\n'
              '    return (int)%s;\n}' % (side, 'vw_' if side == 'width' else 'vh_'))


def includes():
    d = DEPS
    return (['-I' + os.path.join(HERE, 'compat'), '-I' + os.path.join(SRC, 'compat')] +
            ['-I' + os.path.join(SRC, 'lib', s) for s in ('vdi', 'aes', 'theme', 'sys')] +
            ['-I' + os.path.join(SRC, s) for s in ('server', 'tos')] +
            ['-I' + os.path.join(d, 'include', s) for s in ('', 'cairo', 'freetype2', 'pixman-1', 'fribidi')])


def library(env, name, srcs, extra=(), more=()):
    """lib\\NAME.a from the sources (C, or C++ for .cpp), their objects in obj\\NAME (several at once); MORE: (source,
    its own flags) pairs into it too"""
    tools = emenv.tools()
    od = os.path.join(OBJ, name)
    shutil.rmtree(od, ignore_errors=True)
    os.makedirs(od)

    def one(s):
        s, own = s if isinstance(s, tuple) else (s, [])
        o = os.path.join(od, os.path.basename(os.path.dirname(s)) + '_' + os.path.splitext(os.path.basename(s))[0] + '.o')
        cxx = s.endswith(('.cpp', '.cxx'))
        return o if run([tools['em++' if cxx else 'emcc']] + (CXXFLAGS if cxx else CFLAGS) + includes() + list(extra) +
                        own + ['-c', s, '-o', o], env) else None
    srcs = list(srcs) + list(more)
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        done = list(pool.map(one, srcs))
    objs = [o for o in done if o]
    failed = [os.path.basename(s[0] if isinstance(s, tuple) else s) for s, o in zip(srcs, done) if not o]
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
    d = os.path.join(OUT, 'sysfonts')             # (not 'fonts': the fonts demo's page)
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    for n in FONTS:
        p = os.path.join(FONTSRC, n)
        if not os.path.exists(p):
            die('no %s (AXWEB_FONTS: a GemX disk\'s /System/Fonts)' % p)
        shutil.copy(p, os.path.join(d, n))
    return d


def page(name, sources, libs, fontdir, env, extra=(), files=(), program=None, where=None):
    """a page: index.html (web\\shell.html), the program's .js, .wasm and the fonts' .data; FILES (host path, the page's
    path) preloaded too; PROGRAM: the program's file in the page (argv[0], /proc/self/exe).  Its sources compiled apart
    (C with emcc, C++ with em++), linked with em++ when AESXCL's C++ is in.  WHERE: its folder, made if need be and
    not emptied (aesxcl-cc.py's -o); else OUT\\NAME, made anew.  No folder of this machine is named in it: the link
    runs in the page's folder (the file packager's name for the .data is the -o's), __FILE__ (assert's) starts at ."""
    tools = emenv.tools()
    d = where or os.path.join(OUT, name)
    if not where:
        shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d, exist_ok=True)
    od = os.path.join(OBJ, 'page_' + name)
    shutil.rmtree(od, ignore_errors=True)
    os.makedirs(od)
    objs = []
    dirs = [os.path.dirname(s) for s in sources] + [i[2:] for i in extra if i.startswith('-I')]
    extra = list(extra) + ['-fmacro-prefix-map=%s=.' % i for i in sorted(set(dirs))]
    for s in sources:
        cxx = s.endswith(('.cpp', '.cxx'))
        o = os.path.join(od, os.path.splitext(os.path.basename(s))[0] + '.o')
        if not run([tools['em++' if cxx else 'emcc']] + (CXXFLAGS if cxx else CFLAGS) + includes() + list(extra) +
                   ['-c', s, '-o', o], env):
            die('page %s: %s' % (name, os.path.basename(s)))
        objs.append(o)
    pre = []
    for host, there in files:
        pre += ['--preload-file', host.replace('\\', '/') + '@' + there]
    if program:                     # (web\shell.html: /proc/self/exe made a link to it)
        js = os.path.join(od, 'program.js')
        open(js, 'w').write("Module['thisProgram'] = Module['axwProgram'] = '%s';\n" % program)
        pre += ['--pre-js', js]
    link = 'em++' if any(s.endswith(('.cpp', '.cxx')) for s in sources) or any('axxcl' in l for l in libs) else 'emcc'
    cmd = ([tools[link], '-O2', '-g0'] + objs + list(libs) + ['-L' + os.path.join(DEPS, 'lib')] + DEPLIBS +
           ['-sASYNCIFY', '-sALLOW_MEMORY_GROWTH', '-sINITIAL_MEMORY=64MB', '-sSTACK_SIZE=1MB',
            '-sASYNCIFY_STACK_SIZE=65536', '-sEXPORTED_RUNTIME_METHODS=ENV,FS', '-sEXIT_RUNTIME',
            '--shell-file', os.path.join(HERE, 'shell.html'),
            '--preload-file', fontdir.replace('\\', '/') + '@/System/Fonts',
            '-o', 'index.html'] + pre)
    if not run(cmd, env, d):
        die('page ' + name)
    print('build: %s' % os.path.join(d, 'index.html'))


def sci_library(env):
    """lib\\libaxsci.a: Scintilla's and Lexilla's sources as they are (GemX's package cache), compiled once and kept"""
    tools = emenv.tools()
    sci, lex = os.path.join(PKG, 'scintilla'), os.path.join(PKG, 'lexilla')
    if not os.path.isdir(sci) or not os.path.isdir(lex):
        die('no %s or %s (AXWEB_PKG: GemX\'s src\\pkg, its scintilla and lexilla unpacked)' % (sci, lex))
    srcs = [os.path.join(sci, 'src', f) for f in sorted(os.listdir(os.path.join(sci, 'src'))) if f.endswith('.cxx')]
    srcs += [os.path.join(lex, 'lexlib', f) for f in sorted(os.listdir(os.path.join(lex, 'lexlib'))) if f.endswith('.cxx')]
    srcs += [os.path.join(lex, 'lexers', l + '.cxx') for l in LEXERS]
    lib = os.path.join(OUT, 'lib', 'libaxsci.a')
    if os.path.exists(lib) and os.path.getmtime(lib) > max(os.path.getmtime(s) for s in srcs + [os.path.abspath(__file__)]):
        return lib
    od = os.path.join(OBJ, 'libaxsci')
    os.makedirs(od, exist_ok=True)

    def one(s):
        o = os.path.join(od, os.path.splitext(os.path.basename(s))[0] + '.o')
        if not run([tools['em++']] + CXXFLAGS + sci_includes() + ['-c', s, '-o', o], env):
            die('libaxsci: ' + os.path.basename(s))
        return o
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        objs = list(pool.map(one, srcs))
    os.makedirs(os.path.dirname(lib), exist_ok=True)
    if os.path.exists(lib):
        os.remove(lib)
    if not run([tools['emar'], 'rcs', lib] + objs, env):
        die('emar libaxsci')
    print('build: %s (%d objects)' % (lib, len(objs)))
    return lib


def code_sources():
    """TCodeEdit's (its Scintilla: libaxsci), taken by a program that has one"""
    return [(os.path.join(AX, n), sci_includes()) for n in AX_SKIP + ('ax_code_sci.cxx', 'ax_code_plat.cxx', 'ax_code_lex.cxx')]


def sci_includes():
    sci, lex = os.path.join(PKG, 'scintilla'), os.path.join(PKG, 'lexilla')
    return SCI_FLAGS + ['-I' + os.path.join(sci, 'include'), '-I' + os.path.join(sci, 'src'),
                        '-I' + os.path.join(lex, 'include'), '-I' + os.path.join(lex, 'lexlib')]


def app_page(name, libs, fd, env):
    """GemX's apps\\NAME as a page: its C and C++ with AESXCL (Notepad's kind: Scintilla's too), its bundle (its
    words: lang\\strings.msg, lang\\po; its forms) preloaded at /System/Apps/Nat.gbx, the program Nat.prg there"""
    nat, sci = APPS[name]
    d = os.path.join(GEMX, 'apps', name)
    srcs = [os.path.join(d, f) for f in sorted(os.listdir(d)) if f.endswith(('.c', '.cxx'))]
    b = os.path.join(OUT, 'bundles', nat + '.gbx')
    shutil.rmtree(b, ignore_errors=True)
    os.makedirs(b)
    msg = os.path.join(d, 'res', 'res_' + name, 'strings.msg')
    if os.path.exists(msg):
        os.makedirs(os.path.join(b, 'lang', 'po'))
        shutil.copyfile(msg, os.path.join(b, 'lang', 'strings.msg'))
        po = os.path.join(d, 'po')
        for f in sorted(os.listdir(po)) if os.path.isdir(po) else []:
            if f.endswith('.po'):
                shutil.copyfile(os.path.join(po, f), os.path.join(b, 'lang', 'po', f))
    for f in sorted(os.listdir(d)):
        if f.endswith('.xfm'):
            shutil.copyfile(os.path.join(d, f), os.path.join(b, f))
    gbx = '/System/Apps/%s.gbx' % nat
    page(name, srcs, libs, fd, env, AX_INC + ['-I' + d, '-I' + os.path.join(GEMX, 'gem', 'desktop')] +
         (sci_includes() if sci else []), ((b, gbx),), program=gbx + '/' + nat + '.prg')


GX_INC = os.path.join(OUT, 'gxinc')     # (A11 G4) gx's headers, as a target's kit has them (include\gxrt ...)


def gx_libraries(env):
    """(A11 G4) gxBasic's and gxPascal's libraries, as linux\\cross.py's Target.gx(): lib\\libgxrt.a ...; their
    headers into GX_INC"""
    lang, gx = os.path.join(REPO, 'lang', 'src'), os.path.join(REPO, 'gx')
    inc = ['-I' + lang, '-I' + os.path.join(gx, 'include')] + AX_INC
    libs = [('gxrt', cfiles(os.path.join(lang, 'gxrt'))), ('nprt', cfiles(os.path.join(lang, 'nprt'))),
            ('bgi', cfiles(os.path.join(lang, 'bgi'))), ('gx', cfiles(gx)),
            ('gxbasic', cfiles(os.path.join(gx, 'basic')) + [os.path.join(lang, 'ncomp', 'ncdialog.c')]),
            ('gxpgui', cfiles(os.path.join(gx, 'pascal')))]
    # (gxPascal group 4: zlib-ng's C in libnprt.a, linked when used, with its own flags)
    more = {'nprt': [(s, f) for _, srcs, f in third.groups('web') for s in srcs]}
    got = [library(env, 'lib' + n, srcs, inc, more.get(n, ())) for n, srcs in libs]
    # (G5) the BGI without its window (BGI_NO_WINDOW), for a program node runs (gxtest.py's console cases): no page, no
    # GemX AES nor VDI to link with
    got.append(library(env, 'libbgi_node', cfiles(os.path.join(lang, 'bgi')), inc + ['-DBGI_NO_WINDOW']))
    for sub, files in (('gxrt', [os.path.join(lang, 'gxrt', 'gxrt.h'), os.path.join(lang, 'gxrt', 'gxrt.inl')]),
                       ('nprt', [os.path.join(lang, 'nprt', 'nprt.h')]),
                       ('osapp', [os.path.join(gx, 'include', 'osapp', 'osmain.h')]),
                       ('ncomp', [os.path.join(AX, 'ncomp', 'ncomp.h'), os.path.join(AX, 'ncomp', 'ncompc.h'),
                                  os.path.join(gx, 'include', 'ncomp', 'ncomprt.h')]),
                       ('', [os.path.join(lang, 'bgi', 'graphics.h')])):
        os.makedirs(os.path.join(GX_INC, sub), exist_ok=True)
        for f in files:
            shutil.copyfile(f, os.path.join(GX_INC, sub, os.path.basename(f)))
    return got


def main(argv):
    env = emenv.environ()
    if not os.path.exists(os.path.join(DEPS, 'lib', 'libcairo.a')):
        die('no %s (py -I web\\deps.py first)' % os.path.join(DEPS, 'lib', 'libcairo.a'))
    vendor()
    if argv == ['gx']:
        gx_libraries(env)
        # (A11 G5) the BGI's window: lang\tests\bgiwin\winkeys.c as a page (test.py's ax:bgi-window, ax:bgi-close)
        lib = os.path.join(OUT, 'lib')
        page('winkeys', [os.path.join(REPO, 'lang', 'tests', 'bgiwin', 'winkeys.c')],
             [os.path.join(lib, n + '.a') for n in ('libbgi', 'libaxxcl', 'libaxaes', 'libaxvdi')],
             os.path.join(OUT, 'sysfonts'), env, ['-I' + GX_INC] + AX_INC)
        return
    lib = os.path.join(SRC, 'lib')
    vdi = library(env, 'libaxvdi', cfiles(os.path.join(lib, 'vdi'), SKIP_VDI) +
                  [os.path.join(HERE, 'gemsys_web.c'), os.path.join(HERE, 'fc_web.c'),
                   os.path.join(REPO, 'spike', 'prn_stub.c')])
    aes = library(env, 'libaxaes', cfiles(os.path.join(lib, 'aes'), SKIP_AES) + cfiles(os.path.join(lib, 'theme')) +
                  [os.path.join(SRC, 'server', n) for n in SERVER] +
                  [os.path.join(HERE, 'gem_web.c'), os.path.join(HERE, 'aes_stub_web.c'),
                   os.path.join(HERE, 'look_web.c')])     # (W5: the browser's look)
    fd = fonts()
    only = [a for a in argv if a in DEMOS or a in APPS or a in ('vditest', 'aestest')]
    if not only or 'vditest' in only:
        page('vditest', [os.path.join(HERE, 'vditest.c')], [vdi], fd, env)
    if not only or 'aestest' in only:
        page('aestest', [os.path.join(HERE, 'aestest.c')], [aes, vdi], fd, env)
    ax = library(env, 'libaxxcl', [s for s in cfiles(AX, AX_SKIP) if not s.endswith('_win.c')] +
                 cfiles(os.path.join(AX, 'ncomp')) + cfiles(os.path.join(AX, 'form')) +
                 [os.path.join(AX, 'cpp', f) for f in sorted(os.listdir(os.path.join(AX, 'cpp'))) if f.endswith('.cpp')] +
                 [os.path.join(HERE, 'files_web.c')],     # (W4: its Open and Save dialogs, the browser's)
                 AX_INC, code_sources())
    if not only:
        gx_libraries(env)
    sci = sci_library(env)                  # (TCodeEdit's and Notepad's)
    with concurrent.futures.ThreadPoolExecutor(4) as pool:     # (a page's link, ASYNCIFY's, is most of a minute)
        jobs = [pool.submit(page, n, srcs, [ax, aes, vdi], fd, env, AX_INC, files)
                for n, (srcs, files) in sorted(DEMOS.items()) if not only or n in only]
        jobs += [pool.submit(app_page, n, ([ax, sci] if APPS[n][1] else [ax]) + [aes, vdi], fd, env)
                 for n in sorted(APPS) if not only or n in only]
        for j in jobs:
            j.result()


if __name__ == '__main__':
    main(sys.argv[1:])
