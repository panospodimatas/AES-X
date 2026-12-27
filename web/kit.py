# kit.py - AESXCL's kit for the web (A12): what a GemX machine needs to make a page without Emscripten's emcc (a
# Python program, and Node for its JS), its own clang and wasm-ld (the WebAssembly back end, GemX's devkit) and
# binaryen's wasm-emscripten-finalize and wasm-opt (GemX's pkg binaryen) doing the rest
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\kit.py [DIR]          (default AXWEB_KIT, else D:\claudelocal\aesxcl-sdk\targets\web)
#
# An Emscripten link's steps after the compiler: wasm-ld, llvm-objcopy, wasm-emscripten-finalize, its JS made by
# Emscripten's compiler.mjs (Node), wasm-opt (Asyncify).  The JS is the part a GemX machine cannot make; here it is
# made once, for every program: a link of all AESXCL's libraries (--whole-archive, --no-gc-sections: every EM_JS of
# theirs, whose JS is the page's) with -sINCLUDE_FULL_LIBRARY (all of Emscripten's JS library), its index.js then any program's.  So a
# program's own C has no EM_JS or EM_ASM of its own (AESXCL's and gx's have only EM_JS, imports by name).
#
# DIR\
#   bin\aesxcl-web      the driver (web\aesxcl-web.sh): aesxcl-cc.py's -o -n --gx -I -D and SOURCE..., POSIX sh
#   sysroot\            Emscripten's (its cache: include, lib\wasm32-emscripten's libraries the link names)
#   include\            AESXCL's, the AES's, the VDI's, gx's and the GUI libraries' headers (aesxcl-cc.py's -I)
#   lib\                web\build.py's libraries (libaxxcl.a ..., gx's) and the GUI libraries' (cairo ...)
#   share\              cflags, cxxflags, link, opt: the steps' arguments, one a line (@KIT@ the kit, @OBJS@ the
#                       program's objects, @LIBS@ its libraries, @WASM@ the .wasm); index.js, index.html (shell.html),
#                       index.data (the fonts, /System/Fonts), libemscripten_js_symbols.so (the JS's functions)
import glob, os, re, shlex, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402
import emenv  # noqa: E402

AXLIBS = ['libaxxcl', 'libaxaes', 'libaxvdi']   # (not libaxsci: TCodeEdit's platform layer is not the web's yet)
GXLIBS = ['libgxpgui', 'libgxbasic', 'libgx', 'libnprt', 'libgxrt', 'libbgi']
HEADERS = ('.h', '.hpp', '.hh', '.inc', '.def')


def die(msg):
    sys.exit('kit: ' + msg)


def run(cmd, env, what):
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace')
    if r.returncode:
        out = r.stdout + r.stderr       # (EMCC_DEBUG's: its errors among much else)
        errs = [l for l in out.splitlines() if re.search(r'error|undefined symbol', l, re.I) and 'DEBUG' not in l]
        die('%s failed:\n%s' % (what, '\n'.join(errs[:30]) or out[-3000:]))
    return r.stdout + r.stderr


def executed(log, tool, having=''):
    """the arguments of the step that ran TOOL with an argument HAVING (EMCC_DEBUG's 'successfully executed'
    lines; not its probes, wasm-opt --version), / paths"""
    for l in log.splitlines():
        if 'successfully executed' in l and re.search(r"[\\/]%s(\.exe)?'" % re.escape(tool), l):
            args = shlex.split(l.split('successfully executed ', 1)[1].replace('\\', '/'))[1:]
            if not having or having in args:
                return args
    die('no %s %s step in the link' % (tool, having))


def headers(src, dst):
    for root, _, files in os.walk(src):
        for f in files:
            if f.endswith(HEADERS):
                to = os.path.join(dst, os.path.relpath(root, src), f)
                os.makedirs(os.path.dirname(to), exist_ok=True)
                shutil.copy2(os.path.join(root, f), to)


def main(argv):
    kit = os.path.abspath(argv[0] if argv else os.environ.get('AXWEB_KIT', r'D:\claudelocal\aesxcl-sdk\targets\web'))
    lib = os.path.join(build.OUT, 'lib')
    libs = [os.path.join(lib, n + '.a') for n in AXLIBS + GXLIBS]
    missing = [l for l in libs if not os.path.exists(l)]
    if missing:
        die('no %s (py -I web\\build.py, build.py gx first)' % missing[0])
    tools = emenv.tools()
    env = emenv.environ()
    env['EMCC_DEBUG'] = '1'
    sysroot = os.path.join(os.path.dirname(os.path.dirname(tools['emcc'])), 'emscripten', 'cache', 'sysroot')
    if not os.path.isdir(sysroot):
        sysroot = os.path.join(os.path.dirname(tools['emcc']), 'cache', 'sysroot')
    shutil.rmtree(kit, ignore_errors=True)
    share = os.path.join(kit, 'share')
    os.makedirs(share)
    tmp = tempfile.mkdtemp(prefix='axkit')
    try:
        # the compiler's arguments: emcc's own to clang (-v), then aesxcl-cc.py's
        stub = os.path.join(tmp, 'stub.c')
        # (main(argc, argv), read: else the page's JS calls main(0, 0), a program's arguments (?args=) not passed)
        open(stub, 'w').write('int main(int argc, char **argv) { return argc > 99 ? argv[0][0] : 0; }\n')
        out = run([tools['emcc'], '-v', '-c', stub, '-o', os.path.join(tmp, 'stub.o')], env, 'emcc -v')
        line = [l for l in out.splitlines() if re.search(r'clang(\.exe)?"? .*-target wasm32', l)][0]
        em = shlex.split(line.replace('\\', '/'))[1:]
        em = em[:em.index('-v')]                       # (then the file, -c, -o)
        em = [('--sysroot=@KIT@/sysroot' if a.startswith('--sysroot=') else a) for a in em]
        inc = []
        mapped = [(os.path.join(build.DEPS, 'include'), 'deps'), (build.SRC, 'gem'), (build.GX_INC, 'gx'),
                  (os.path.join(HERE, 'compat'), 'webcompat'), (build.AX, 'aesxcl')]
        for flag in build.includes() + build.AX_INC + ['-I' + build.GX_INC]:
            p = os.path.normpath(flag[2:])
            for src, name in mapped:
                src = os.path.normpath(src)
                if p == src or p.startswith(src + os.sep):
                    inc.append('-I@KIT@/include/' + '/'.join([name] + os.path.relpath(p, src).split(os.sep)).rstrip('/.'))
                    break
            else:
                die('an include folder the kit has not: ' + p)
        for src, name in mapped:
            headers(src, os.path.join(kit, 'include', name))
        open(os.path.join(share, 'cflags'), 'w', newline='\n').write('\n'.join(em + build.CFLAGS + inc) + '\n')
        open(os.path.join(share, 'cxxflags'), 'w', newline='\n').write('\n'.join(em + build.CXXFLAGS + inc) + '\n')
        # the maximal page: every library whole, all of Emscripten's JS library
        page = os.path.join(tmp, 'page')
        os.makedirs(page)
        deps = [os.path.join(build.DEPS, 'lib')]
        # (--no-gc-sections: every function kept, so every EM_JS one calls is imported, its JS in the page's; the
        # programs' own links collect as usual)
        cmd = ([tools['em++'], '-O2', '-g0', stub, '-Wl,--no-gc-sections', '-Wl,--whole-archive'] + libs +
               ['-Wl,--no-whole-archive',
               '-L' + deps[0]] + build.DEPLIBS +
               ['-sASYNCIFY', '-sALLOW_MEMORY_GROWTH', '-sINITIAL_MEMORY=64MB', '-sSTACK_SIZE=1MB',
                '-sINCLUDE_FULL_LIBRARY', '-sASYNCIFY_STACK_SIZE=65536', '-sEXPORTED_RUNTIME_METHODS=ENV,FS',
                '-sEXIT_RUNTIME', '--shell-file', os.path.join(HERE, 'shell.html'),
                '--preload-file', os.path.join(build.OUT, 'sysfonts').replace('\\', '/') + '@/System/Fonts',
                '-o', os.path.join(page, 'index.html')])
        log = run(cmd, env, 'the maximal page')
        ld = executed(log, 'wasm-ld')
        js_syms = [a for a in ld if a.endswith('libemscripten_js_symbols.so')][0]
        shutil.copy(js_syms, os.path.join(share, 'libemscripten_js_symbols.so'))
        link, skip, used = [], False, set()
        sysroot_lib = os.path.normpath(os.path.join(sysroot, 'lib', 'wasm32-emscripten'))
        for i, a in enumerate(ld):
            if skip:
                skip = False
            elif a == '-o':
                link += ['-o', '@WASM@']
                skip = True
            elif a.endswith('libemscripten_js_symbols.so'):
                link.append('@KIT@/share/libemscripten_js_symbols.so')
            elif a.endswith('stub.o'):
                link.append('@OBJS@')
            elif a == '--whole-archive':
                link.append('@LIBS@')
            elif a in ('--no-whole-archive', '--no-gc-sections') or a.endswith('.a'):
                pass
            elif a.startswith('-L'):
                p = os.path.normpath(a[2:])
                if p == os.path.normpath(deps[0]):
                    link.append('-L@KIT@/lib')
                elif p == sysroot_lib:
                    link.append('-L@KIT@/sysroot/lib/wasm32-emscripten')
                # (else Emscripten's src\lib: its JS, no libraries)
            else:
                if a.startswith('-l'):
                    used.add(a[2:])
                link.append(a)
        open(os.path.join(share, 'link'), 'w', newline='\n').write('\n'.join(link) + '\n')
        opt = executed(log, 'wasm-opt', '--asyncify')
        wasm = [a for a in opt if a.endswith('index.wasm')]
        opt = ['@WASM@' if a in wasm else a for a in opt]
        open(os.path.join(share, 'opt'), 'w', newline='\n').write('\n'.join(opt) + '\n')
        # the page's files: its JS taking either main (a program's main(void) or main(argc, argv))
        js = open(os.path.join(page, 'index.js'), encoding='utf-8').read()
        m = re.findall(r'_main=Module\["_main"\]=wasmExports\["(?:main|__main_argc_argv)"\];', js)
        if len(m) != 1:
            die('index.js: no one main export to widen')
        js = js.replace(m[0], '_main=Module["_main"]=wasmExports["__main_argc_argv"]||wasmExports["main"];')
        # (its data file by name, not by this machine's temporary folder: the packager's names for it)
        js = js.replace(page.replace('\\', '/') + '/', '')
        if os.path.basename(tmp) in js or 'datafile_index.data' not in js:
            die('index.js: the temporary folder in it')
        open(os.path.join(share, 'index.js'), 'w', encoding='utf-8', newline='\n').write(js)
        for f in ('index.html', 'index.data'):
            shutil.copy(os.path.join(page, f), share)
        # the libraries: Emscripten's the link names, AESXCL's, the GUI libraries'
        os.makedirs(os.path.join(kit, 'sysroot', 'lib', 'wasm32-emscripten'))
        shutil.copytree(os.path.join(sysroot, 'include'), os.path.join(kit, 'sysroot', 'include'))
        for n in sorted(used):
            p = os.path.join(sysroot_lib, 'lib%s.a' % n)
            if os.path.exists(p):
                shutil.copy(p, os.path.join(kit, 'sysroot', 'lib', 'wasm32-emscripten'))
            elif not os.path.exists(os.path.join(deps[0], 'lib%s.a' % n)):
                die('no lib%s.a' % n)
        os.makedirs(os.path.join(kit, 'lib'))
        for l in libs:
            shutil.copy(l, os.path.join(kit, 'lib'))
        for n in build.DEPLIBS:
            shutil.copy(os.path.join(deps[0], 'lib%s.a' % n[2:]), os.path.join(kit, 'lib'))
        os.makedirs(os.path.join(kit, 'bin'))
        sh = open(os.path.join(HERE, 'aesxcl-web.sh'), encoding='utf-8').read()
        open(os.path.join(kit, 'bin', 'aesxcl-web'), 'w', encoding='utf-8', newline='\n').write(sh)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    size = sum(os.path.getsize(os.path.join(r, f)) for r, _, fs in os.walk(kit) for f in fs)
    print('kit: %s (%.1f MB)' % (kit, size / 1048576))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
