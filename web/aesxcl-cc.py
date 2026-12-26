# aesxcl-cc.py - AESXCL's compiler for the web (A10 W4): a GemX program's sources to a page, as GemX's aesxcl-cc
# makes a .prg -- its C and C++ with AESXCL's, the AES's and the VDI's headers, linked with web\build.py's libraries
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\aesxcl-cc.py [-o DIR] [-n NAME] [-b BUNDLE] [-f HOST@PATH]... [-I DIR]... [-D NAME[=V]]... [--sci]
#                          SOURCE...
#
#   -o DIR       the page's folder (default AXWEB_TOP\out\NAME): index.html, its .js, .wasm and .data
#   -n NAME      the program's name (default the first source's); with -b its bundle is /System/Apps/NAME.gbx and the
#                program NAME.prg in it (/proc/self/exe), where a GemX app finds its words and forms
#   -b BUNDLE    a folder made as GemX's bundles are (lang\strings.msg, lang\po, forms ...), preloaded as the bundle
#   -f HOST@PATH a file or folder preloaded into the page at PATH (the home is /home/web_user)
#   --sci        with Scintilla and Lexilla (Notepad's kind: lib\libaxsci.a, their headers)
#   --gx KIND    (A11 G4) a gxBasic or gxPascal program, KIND basic or pascal: its run times and forms (web\build.py
#                gx's lib\libgx*.a, libnprt, libbgi) and their headers (out\gxinc); a SOURCE that is a folder -- the
#                compiler's -o, as gxbasic -T web or gxpascal -T web made it -- is its .c files, its headers beside them
#
# web\build.py first: its libraries (lib\libaxxcl.a, libaxaes.a, libaxvdi.a, libaxsci.a) and its copy of GemX's
# headers (out\src) are what this compiles against.  web\serve.py serves the page.
import argparse, glob, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build  # noqa: E402
import emenv  # noqa: E402


def main(argv):
    ap = argparse.ArgumentParser(prog='aesxcl-cc', description='a GemX program as a web page (AESXCL)')
    ap.add_argument('-o', dest='out')
    ap.add_argument('-n', dest='name')
    ap.add_argument('-b', dest='bundle')
    ap.add_argument('-f', dest='files', action='append', default=[])
    ap.add_argument('-I', dest='inc', action='append', default=[])
    ap.add_argument('-D', dest='defs', action='append', default=[])
    ap.add_argument('--sci', action='store_true')
    ap.add_argument('--gx', choices=('basic', 'pascal'))
    ap.add_argument('sources', nargs='+')
    a = ap.parse_args(argv)
    lib = os.path.join(build.OUT, 'lib')
    gx = {None: [], 'basic': ['libgxbasic', 'libgx', 'libgxrt'],
          'pascal': ['libgxpgui', 'libgxbasic', 'libgx', 'libnprt', 'libgxrt', 'libbgi']}[a.gx]
    libs = [os.path.join(lib, n + '.a') for n in (gx + ['libaxxcl'] + (['libaxsci'] if a.sci else []) + ['libaxaes', 'libaxvdi'])]
    missing = [l for l in libs if not os.path.exists(l)]
    if missing or not os.path.isdir(build.SRC):
        build.die('no %s (py -I web\\build.py first)' % (missing[0] if missing else build.SRC))
    name = a.name or os.path.splitext(os.path.basename(a.sources[0].rstrip('\\/')))[0]
    files = []
    for f in a.files:
        host, _, there = f.rpartition('@')
        if not host or not there.startswith('/'):
            build.die('-f %s: HOST@/PATH' % f)
        files.append((os.path.abspath(host), there))
    program = None
    if a.bundle:
        gbx = '/System/Apps/%s.gbx' % name
        files.append((os.path.abspath(a.bundle), gbx))
        program = gbx + '/' + name + '.prg'
    dirs = [os.path.abspath(s) for s in a.sources if os.path.isdir(s)]
    # (gx's C: integers wrap, and memory is reused under other types)
    extra = (['-fwrapv', '-fno-strict-aliasing', '-I' + build.GX_INC] if a.gx else []) + ['-I' + d for d in dirs] + build.AX_INC + \
        ['-I' + os.path.abspath(i) for i in a.inc] + ['-D' + d for d in a.defs] + (build.sci_includes() if a.sci else [])
    srcs = []
    for s in a.sources:
        srcs += sorted(glob.glob(os.path.join(os.path.abspath(s), '*.c'))) if os.path.isdir(s) else [os.path.abspath(s)]
    if not srcs:
        build.die('no sources (%s)' % ' '.join(a.sources))
    page_dir = os.path.abspath(a.out) if a.out else None
    build.page(name, srcs, libs, os.path.join(build.OUT, 'sysfonts'), emenv.environ(), extra, files, program,
               page_dir)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
