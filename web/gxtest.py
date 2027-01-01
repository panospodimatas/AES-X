# gxtest.py - gxBasic and gxPascal for the web (A11 G4): their console tests built with Emscripten, run under node
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\gxtest.py [-only REGEX] [-nobuild] [-jobs N] [-noforms]
#
# linux\gxtest.py's cases (lang\tests' as the Windows suites run them), each made by gxpascal -T web or gxbasic -T web
# (spike\out\lang\bin: lang\build.ps1) and compared as on a target: NAME.web.out, else NAME.out.
#   console  pascal, its errors, tv (Free Vision; NPCON_TEST, NPCON_KEYS), graph (the BGI's frames as checksums),
#            basic: their C compiled with emcc, linked with web\build.py's gx libraries (py -I web\build.py gx) into
#            NAME.js for node (NODERAWFS: the program sees this machine's files, its folder its own), run by emsdk's
#            node with the case's environment (GXRT_LOCALE ...: copied into the program's ENV), 60 s at most.  Built
#            into AXWEB_TOP\out\gx\NAME-OF-CASE.
#   forms    pascal-gui, basic-gui (-noforms: not these): a page each (web\build.py's page(), AESXCL's libraries and
#            gx's), AXWEB_TOP\out\gxp\NAME-OF-CASE, opened in a headless Edge as web\test.py opens its pages, with
#            ?log and its environment (?env=GXRT_GUI_HIDDEN=...), until it ends (90 s at most); the lines it printed
#            are its output.
import concurrent.futures, glob, http.server, os, re, shutil, subprocess, sys, tempfile, threading

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build, emenv, serve, test  # noqa: E402
sys.path.insert(0, os.path.join(build.REPO, 'linux'))
import gxtest as gx  # noqa: E402

TOP = os.path.join(build.OUT, 'gx')
LIB = os.path.join(build.OUT, 'lib')
KINDS = ('pascal', 'tv', 'graph', 'basic')
FORMS = ('pascal-gui', 'basic-gui')
PAGES = os.path.join(build.OUT, 'gxp')
# (the case's environment into the program's: emscripten's ENV is its own, not node's)
PRE = """Module['preRun'] = (Module['preRun'] || []).concat([function () {
    for (var k in process.env)
        if (/^(GXRT_|NPCON_)/.test(k))
            ENV[k] = process.env[k];
}]);
"""


def own_files(c):
    """a case with the files a page has, in memory, and not this machine's: SQLite's Unix files don't take D:\\..."""
    return any('web: files in memory' in open(f, encoding='utf-8', errors='replace').read(2000) for f in c.src if os.path.isfile(f)) \
        if isinstance(c.src, list) else 'web: files in memory' in open(c.src, encoding='utf-8', errors='replace').read(2000)


def build_case(c, env):
    c.dir = os.path.join(TOP, c.name)
    shutil.rmtree(c.dir, ignore_errors=True)
    gen = os.path.join(c.dir, 'gen')
    os.makedirs(gen)
    basic = c.kind == 'basic'
    cfiles = []
    if c.kind == 'graph' and c.src.endswith('.c'):
        cfiles = [c.src]
    elif basic:
        code, text = gx.tool([gx.GXBASIC, '-o', gen, '-T', 'web'] + c.src)
        if code:
            c.problem = 'gxbasic: ' + text
            return
    else:
        code, text = gx.tool([gx.GXPASCAL, '-o', gen, '-T', 'web'] + c.more + gx.RTL + [c.src])
        if code:
            c.problem = 'gxpascal: ' + text
            return
    cfiles = cfiles or sorted(glob.glob(os.path.join(gen, '*.c')))
    if basic:
        libs = ['-lgxrt']
    else:
        libs = (['-lnprt', '-lgxrt'] if not (c.kind == 'graph' and c.src.endswith('.c')) else []) + ['-lbgi_node']
    pre = os.path.join(c.dir, 'env.js')
    open(pre, 'w').write(PRE)
    args = ['-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-w', '-I' + build.GX_INC, '-I' + gen] + cfiles + ['-L' + LIB] + libs + \
        ['-lm', '-sFORCE_FILESYSTEM' if own_files(c) else '-sNODERAWFS', '-sEXIT_RUNTIME', '-sALLOW_MEMORY_GROWTH', '-sSTACK_SIZE=1MB', '-sENVIRONMENT=node',
         '-sEXPORTED_RUNTIME_METHODS=ENV', '--pre-js', pre, '-o', os.path.join(c.dir, c.prog + '.js')]
    rsp = os.path.join(c.dir, c.prog + '.rsp')
    with open(rsp, 'w', encoding='utf-8') as f:
        f.write('\n'.join('"%s"' % a.replace('\\', '/') for a in args))
    r = subprocess.run([emenv.tools()['emcc'], '@' + rsp], capture_output=True, text=True, errors='replace', env=env)
    if r.returncode:
        c.problem = 'emcc: ' + r.stdout + r.stderr


def build_page(c, env):
    """a forms case's page: its C (vbimport first for a VB6 project) with AESXCL's libraries and gx's"""
    c.dir = os.path.join(PAGES, c.name)
    shutil.rmtree(c.dir, ignore_errors=True)
    gen = os.path.join(build.OBJ, 'gxp_' + c.name)
    shutil.rmtree(gen, ignore_errors=True)
    os.makedirs(gen)
    basic = c.kind == 'basic-gui'
    if basic:
        srcs = c.src
        if c.vbp:
            code, text = gx.tool([gx.VBIMPORT, '-o', gen, c.vbp])
            if code:
                c.problem = 'vbimport: ' + text
                return
            nproj = glob.glob(os.path.join(gen, '*.nproj'))[0]
            srcs = [os.path.join(gen, m) for m in re.findall(r'(?m)^\s*file "(.*)"', gx.read(nproj)) if not m.endswith('.xfm')]
        code, text = gx.tool([gx.GXBASIC, '-o', gen, '-T', 'web'] + srcs)
        tool = 'gxbasic'
    else:
        code, text = gx.tool([gx.GXPASCAL, '-o', gen, '-T', 'web'] + c.more + gx.RTL + [c.src])
        tool = 'gxpascal'
    if code:
        c.problem = tool + ': ' + text
        return
    names = ['libgxbasic', 'libgx', 'libgxrt'] if basic else ['libgxpgui', 'libgxbasic', 'libgx', 'libnprt', 'libgxrt',
                                                               'libbgi']
    libs = [os.path.join(LIB, n + '.a') for n in names + ['libaxxcl', 'libaxsci', 'libaxaes', 'libaxvdi']]
    try:
        # (its program's name the case's, as App.EXEName is elsewhere: the page's own file is index.html)
        build.page(c.name, sorted(glob.glob(os.path.join(gen, '*.c'))), libs, os.path.join(build.OUT, 'sysfonts'), env,
                   ['-I' + build.GX_INC, '-I' + gen] + build.AX_INC, program='/' + c.prog, where=c.dir)
    except SystemExit as x:
        c.problem = 'page: %s' % x


class Logged(serve.Handler):
    """web\\serve.py's, quiet, the exit code kept too"""
    def take(self, text):
        srv = self.server
        if self.path == '/__log':
            with open(srv.logfile, 'a', encoding='utf-8') as f:
                f.write(text + '\n')
        elif self.path == '/__exit':
            srv.code = text.strip()
            srv.done.set()


def run_page(c):
    """a forms case's page in Edge (web\\test.py's way): what it printed, its exit code"""
    log = os.path.join(c.dir, 'page.log')
    if os.path.exists(log):
        os.remove(log)
    port = test.free_port()
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', port), lambda *x, **k: Logged(*x, directory=build.OUT, **k))
    srv.logfile, srv.until, srv.done, srv.code = log, None, threading.Event(), None
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    profile = tempfile.mkdtemp(prefix='axweb-gx-')
    envq = 'GXRT_LOCALE=%s;GXRT_LEAKS=1' % c.locale + (';GXRT_GUI_HIDDEN=%s' % c.hidden if c.hidden else '')
    url = 'http://localhost:%d/gxp/%s/index.html?log&env=%s' % (port, c.name, test.quote(envq, safe='=;'))
    edge = subprocess.Popen([test.EDGE, '--headless=new', '--disable-gpu', '--autoplay-policy=no-user-gesture-required', '--mute-audio',
                             '--no-first-run', '--no-default-browser-check',
                             '--user-data-dir=' + profile, '--window-size=1024,768', url],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ended = srv.done.wait(90)
    test.end_edge(edge)
    srv.shutdown()
    shutil.rmtree(profile, ignore_errors=True)
    # (not the page's own lines: its AES's server's, the theme's, its look's; its end, "GEM: ended", the program's
    # own exit -- not a page stopped by an error)
    got = gx.read(log).splitlines()
    lines = [l for l in got if not re.match(r'(GEM: |theme: |AXW )', l)]
    code = (srv.code or '0') if ended and 'GEM: ended' in got else '124'
    return {c.name + '.stdout': '\n'.join(lines), c.name + '.stderr': '', c.name + '.code': code}


def run_case(c, env, node):
    """its output as a target's run brings it back: NAME.stdout, .stderr, .code, .screen"""
    e = dict(env, GXRT_LOCALE=c.locale, GXRT_LEAKS='1')
    # its own: node's readdir gives up when another program deletes a file of the PC's TEMP meanwhile
    temp = os.path.join(c.dir, 'temp')
    os.makedirs(temp, exist_ok=True)
    e.update(TEMP=temp, TMP=temp, TMPDIR=temp)
    screen = os.path.join(c.dir, 'screen.txt')
    if os.path.exists(screen):
        os.remove(screen)
    if c.kind in ('tv', 'graph'):
        e.update(NPCON_TEST=screen.replace('\\', '/'), NPCON_KEYS=c.keys)
    if c.data:
        for f in glob.glob(os.path.join(c.data, '*')):
            if os.path.isfile(f) and not f.endswith(('.pp', '.inc')):
                shutil.copyfile(f, os.path.join(c.dir, os.path.basename(f)))
    fonts = os.path.join(c.dir, 'fonts')
    try:
        r = subprocess.run([node, c.prog + '.js'], cwd=c.dir, input=b'\n', capture_output=True, env=e, timeout=60)
        res = {c.name + '.stdout': r.stdout.decode('utf-8', 'replace'), c.name + '.stderr': r.stderr.decode('utf-8', 'replace'),
               c.name + '.code': str(r.returncode)}
    except subprocess.TimeoutExpired:
        res = {c.name + '.code': '124'}
    if os.path.exists(screen):
        res[c.name + '.screen'] = open(screen, encoding='utf-8', errors='replace').read()
    return res


def main(argv):
    gx.SYSTEM = 'web'
    only = argv[argv.index('-only') + 1] if '-only' in argv else None
    jobs = int(argv[argv.index('-jobs') + 1]) if '-jobs' in argv else os.cpu_count() or 4
    for f in (gx.GXPASCAL, gx.GXBASIC, os.path.join(LIB, 'libgxrt.a')):
        if not os.path.exists(f):
            sys.exit('gxtest: no %s (lang\\build.ps1; py -I web\\build.py gx)' % f)
    env = emenv.environ()
    node = emenv.node()
    kinds = KINDS + (() if '-noforms' in argv else FORMS)
    cs = [c for c in gx.cases('web') if c.kind in kinds and (not only or re.search(only, c.name))]
    if '-nobuild' not in argv:
        os.makedirs(TOP, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            list(ex.map(lambda c: build_page(c, env) if c.kind in FORMS else build_case(c, env), cs))
    else:
        for c in cs:
            c.dir = os.path.join(PAGES if c.kind in FORMS else TOP, c.name)
            if not os.path.exists(os.path.join(c.dir, 'index.html' if c.kind in FORMS else c.prog + '.js')):
                c.problem = 'not built'
    built = [c for c in cs if not c.problem]
    print('gxtest: web: %d cases, %d built' % (len(cs), len(built)), flush=True)
    failed = [(c.name, 'build: ' + c.problem.strip().splitlines()[0][:300] if c.problem.strip() else 'build')
              for c in cs if c.problem]
    console = [c for c in built if c.kind not in FORMS]
    pages = [c for c in built if c.kind in FORMS]
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        results = list(ex.map(lambda c: run_case(c, env, node), console))
    with concurrent.futures.ThreadPoolExecutor(3) as ex:      # (Edges at once)
        results += list(ex.map(run_page, pages))
    for c, res in zip(console + pages, results):
        why = gx.compare(c, res)
        if why:
            failed.append((c.name, why))
        else:
            print('ok   %s' % c.name, flush=True)
    for n, why in failed:
        print('FAIL %s: %s' % (n, why), flush=True)
    print('gxtest: web: %d of %d passed' % (len(cs) - len(failed), len(cs)), flush=True)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
