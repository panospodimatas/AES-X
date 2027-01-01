# gxtest.py - gxBasic and gxPascal on a target (A11 G2): their tests cross-built on Windows, run on the target's VM
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\gxtest.py NAME [-only REGEX] [-nobuild] [-norun] [-jobs N]
#
# NAME a target of linux\cross.py's (linux-x64 ... netbsd-arm32), its kit made first (cross.py NAME: libaesxcl.so
# and gx's libraries in AXL_CROSS\targets\NAME).  The compilers are Windows's (spike\out\lang\bin: lang\build.ps1):
# gxpascal with -T NAME (the target's {$IFDEF} names), gxbasic, vbimport.  The cases are lang\tests' as
# lang\tests\pascal.ps1, lang\tests\basic.ps1 and gx\basic.ps1 run them on Windows:
#   pascal       tests\pascal\*.pas with a .out; errors\*.pas that say "// runtime: TEXT"
#   pascal-gui   tests\pascal\gui\*.dpr with a .out (forms, run with no window: GXRT_GUI_HIDDEN); projects\*\*.dpr;
#                examples\pascal-*\*.dpr with an .xfm (they print nothing)
#   tv           tests\pascal\tv\*.pas and Free Pascal's examples with a .keys (no console: NPCON_TEST, NPCON_KEYS)
#   graph        tests\pascal\graph\*.pas, *.c, Free Pascal's graph demos with a .screen (no window: frames as checksums)
#   basic        tests\basic\*.bas with a .out ("' only: linux" on Linux alone, windows and gemx nowhere here; gxbasic
#                with -T NAME, its #If constants);
#                errors\*.bas that say "' runtime: TEXT" or "' stderr: TEXT"
#   basic-gui    tests\basic\gui\*.bas with a .out; vb6\*\*.vbp (vbimport first)
# Built into AXL_CROSS\NAME\gx\NAME-OF-CASE (its gen\ and its program); the lot sent to the VM's ~/axgx (AXL_VM,
# AXL_PORT, as linux\test.py's), run there by one script on an Xvfb (the forms' programs need a display, hidden or
# not), each in its own folder, 60 s at most; what it printed, its exit code and its screen brought back and compared
# with what Windows's suites want -- or a system's own: NAME.SYSTEM.out (linux, freebsd, netbsd), else NAME.unix.out.  The sysroot's libraries the VM lacks are sent as linux\test.py -cross sends them.
import concurrent.futures, glob, io, json, os, re, shutil, subprocess, sys, tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build, cross, test  # noqa: E402

REPO = build.REPO
LANG = os.path.join(REPO, 'lang')
TESTS = os.path.join(LANG, 'tests')
FPC = os.path.join(LANG, 'third_party', 'fpc')
BIN = os.path.join(REPO, 'spike', 'out', 'lang', 'bin')
GXPASCAL, GXBASIC, VBIMPORT = (os.path.join(BIN, n + '.exe') for n in ('gxpascal', 'gxbasic', 'vbimport'))
RTL = ['-I', os.path.join(LANG, 'rtl'), '-F', os.path.join(FPC, 'objects'), '-F', os.path.join(FPC, 'fv'),
       '-I', os.path.join(FPC, 'rtl-console')]
WARN = ['-Wall', '-Wno-unused-label', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-parentheses-equality',
        '-Wno-unused-but-set-variable', '-Werror=incompatible-pointer-types', '-Werror=int-conversion',
        '-Wno-incompatible-pointer-types-discards-qualifiers',
        '-Wno-unaligned-access']    # (ARM's note on a packed record's fields: clang reads them safely)
REMOTE = '~/axgx'


def first_line(path):
    with open(path, encoding='utf-8', errors='replace') as f:
        return f.readline().strip()


def lines(text):
    """a program's or a .out's lines as the suites compare them: each line's end blanks off, the last empty ones off"""
    got = [l.rstrip() for l in text.replace('\r\n', '\n').split('\n')]
    while got and got[-1] == '':
        got.pop()
    return got


SYSTEM = None      # (main: linux, freebsd, netbsd -- NAME's first part)
TARGET = None      # (main: NAME)

# Cases a target's VM cannot run right, not the program's fault: reported as "qemu", not FAIL, and not passed.
# QEMU 11.1's 32-bit ARM (TCG) multiplies wrongly by a constant 1 it knows: smull and smmlar by it give the operand
# as the product's high word (2 * 1: 2, not 0), so a Long's overflow check after "x * 1" -- Counter.Bump's Optional
# 1 -- sees an overflow (real ARM hardware does not)
QEMU = {('arm32', 'bas-classes'): 'QEMU 11.1 ARM32: smull by a constant 1 (Counter.Bump times = 1)'}


def expected(out):
    """the .out (or .screen) a case wants here: NAME.TARGET.out (one target's: none now), else NAME.SYSTEM.out
    (as lang\\tests has linux's, gemx's, web's), else NAME.unix.out (any Unix's), else NAME.out (Windows's)"""
    if out:
        stem, ext = os.path.splitext(out)
        for alt in (('.%s' % TARGET,) if TARGET else ()) + ('.%s' % SYSTEM,) + (('.unix',) if SYSTEM != 'web' else ()):
            if os.path.exists(stem + alt + ext):
                return stem + alt + ext
    return out


def read(path):
    return open(path, encoding='utf-8-sig', errors='replace').read() if os.path.exists(path) else ''


class Case:
    def __init__(self, kind, name, **kw):
        self.kind, self.name = kind, name
        self.src = kw.get('src')            # the program (.pas, .dpr, .c) or the Basic files
        self.more = kw.get('more', [])      # gxpascal's other flags (-I, -M, a .flags file's)
        self.out = kw.get('out')            # the .out its output must be (None: print nothing)
        self.screen = kw.get('screen')      # the .screen its screen must be (tv, graph)
        self.keys = kw.get('keys', '')      # NPCON_KEYS
        self.hidden = kw.get('hidden')      # GXRT_GUI_HIDDEN (a program with forms)
        self.locale = kw.get('locale', 'en-US')
        self.runtime = kw.get('runtime')    # (errors) stderr must hold this, the exit code 1 (stderr: 0)
        self.code = kw.get('code', 0)
        self.vbp = kw.get('vbp')            # (basic-gui) a VB6 project: vbimport first
        self.data = kw.get('data')          # a folder whose files go beside it (Free Pascal's graph demos)
        self.both = kw.get('both', False)   # stdout and stderr together (gx\basic.ps1's way)
        self.dir = None
        first = self.vbp or (self.src[0] if isinstance(self.src, list) else self.src)
        self.prog = os.path.splitext(os.path.basename(first))[0]     # (App.EXEName, ParamStr(0): as on Windows)
        self.problem = None                 # why it failed to build


def not_here(src, target):
    """a test that says "// not: SYSTEM ..." (a Pascal one: what that system cannot do) is not TARGET's"""
    m = re.search(r'(?m)^// not: ([a-z ]+)', read(src))
    return bool(m) and target.split('-')[0] in m.group(1).split()


def cases(target):
    """every case for TARGET, as the Windows suites find them"""
    got = []
    p = os.path.join(TESTS, 'pascal')
    for src in sorted(glob.glob(os.path.join(p, '*.pas'))):
        out = src[:-4] + '.out'
        if os.path.exists(out) and not not_here(src, target):
            m = re.search(r'locale:\s*([A-Za-z-]+)', first_line(src))
            got.append(Case('pascal', 'pas-' + os.path.basename(src)[:-4], src=src, out=out, locale=m.group(1) if m else 'en-US'))
    for src in sorted(glob.glob(os.path.join(p, 'errors', '*.pas'))):
        m = re.match(r'^//\s*runtime:\s*(.+)$', first_line(src))
        if m:
            got.append(Case('pascal', 'pas-errors-' + os.path.basename(src)[:-4], src=src, runtime=m.group(1).strip(),
                            code=None))
    for src in sorted(glob.glob(os.path.join(p, 'gui', '*.dpr'))):
        out = src[:-4] + '.out'
        if os.path.exists(out) and not not_here(src, target) and not re.search(r"(?m)^\{ inject: ", read(src)):   # (as Basic's, below)
            m = re.search(r'hidden:\s*(\d+)', first_line(src))
            got.append(Case('pascal-gui', 'pas-gui-' + os.path.basename(src)[:-4], src=src, out=out, hidden=m.group(1) if m else '1'))
    projects = [d for d in sorted(glob.glob(os.path.join(p, 'projects', '*', '*.dpr'))) if os.path.exists(d[:-4] + '.out')]
    projects += [d for d in sorted(glob.glob(os.path.join(LANG, 'examples', 'pascal-*', '*.dpr')))
                 if glob.glob(os.path.join(os.path.dirname(d), '*.xfm'))]
    for d in projects:
        inc = []
        for root, dirs, _ in os.walk(os.path.dirname(d)):
            inc += [x for s in sorted(dirs) for x in ('-I', os.path.join(root, s))]
        out = d[:-4] + '.out'
        got.append(Case('pascal-gui', 'pas-project-' + os.path.basename(os.path.dirname(d)), src=d, more=inc,
                        out=out if os.path.exists(out) else None, hidden='1'))
    tv = os.path.join(p, 'tv')
    progs = sorted(glob.glob(os.path.join(tv, '*.pas')))
    progs += [s for s in sorted(glob.glob(os.path.join(FPC, 'examples', '*.pas')))
              if os.path.exists(os.path.join(tv, os.path.basename(s)[:-4] + '.keys'))]
    for src in progs:
        base = os.path.splitext(os.path.basename(src))[0]
        exp = os.path.join(tv, base)
        got.append(Case('tv', 'pas-tv-' + base, src=src, more=['-M', 'fpc'] if os.path.dirname(src) != tv else [],
                        out=exp + '.out' if os.path.exists(exp + '.out') else None,
                        screen=exp + '.screen' if os.path.exists(exp + '.screen') else None,
                        keys=read(exp + '.keys').strip()))
    gdir = os.path.join(p, 'graph')
    demo = os.path.join(FPC, 'demo', 'graph')
    progs = sorted(glob.glob(os.path.join(gdir, '*.pas')) + glob.glob(os.path.join(gdir, '*.c')))
    progs += [s for s in sorted(glob.glob(os.path.join(demo, '*.pp')))
              if os.path.exists(os.path.join(gdir, os.path.splitext(os.path.basename(s))[0] + '.screen'))]
    for src in progs:
        base = os.path.splitext(os.path.basename(src))[0]
        exp = os.path.join(gdir, base)
        more = read(exp + '.flags').split() + (['-M', 'fpc'] if os.path.dirname(src) == demo else [])
        got.append(Case('graph', 'pas-graph-' + base, src=src, more=more,
                        out=exp + '.out' if os.path.exists(exp + '.out') else None,
                        screen=exp + '.screen' if os.path.exists(exp + '.screen') else None,
                        keys=read(exp + '.keys').strip(), data=demo if os.path.dirname(src) == demo else None))
    b = os.path.join(TESTS, 'basic')

    def modules(bas, folder):
        m = re.search(r"(?m)^' modules: (.*)$", read(bas))
        return [bas] + ([os.path.join(folder, x) for x in m.group(1).split()] if m else [])

    def only(files):
        text, name = '\n'.join(read(f) for f in files), target.split('-')[0]
        m = re.search(r"(?m)^' only: (windows|linux|web|gemx)", text)
        n = re.search(r"(?m)^' not: ([a-z ]+)", text)       # (what that system cannot do, as Pascal's "// not:")
        return m and m.group(1) != name or n and name in n.group(1).split()     # (one system alone: linux, web, gemx ...)
    for bas in sorted(glob.glob(os.path.join(b, '*.bas'))):
        out = bas[:-4] + '.out'
        srcs = modules(bas, b)
        if os.path.exists(out) and not only(srcs):
            m = re.search(r"(?m)^' locale: (\S+)", read(bas))
            got.append(Case('basic', 'bas-' + os.path.basename(bas)[:-4], src=srcs, out=out, locale=m.group(1) if m else 'en-US',
                            both=True))
    for bas in sorted(glob.glob(os.path.join(b, 'errors', '*.bas'))):
        m = re.match(r"^' (runtime|stderr): (.*)$", first_line(bas))
        if m and not only([bas]):
            got.append(Case('basic', 'bas-errors-' + os.path.basename(bas)[:-4], src=[bas], runtime=m.group(2),
                            code=1 if m.group(1) == 'runtime' else 0, both=True))
    for bas in sorted(glob.glob(os.path.join(b, 'gui', '*.bas'))):
        out = bas[:-4] + '.out'
        srcs = modules(bas, os.path.join(b, 'gui'))
        # (A13: "' inject:" -- AES-X's test AES as its user, Windows's alone -- and "' only:" are skipped here)
        if os.path.exists(out) and not only(srcs) and not re.search(r"(?m)^' inject: ", read(bas)):
            m = re.search(r"(?m)^' hidden: (\d+)", read(bas))
            got.append(Case('basic-gui', 'bas-gui-' + os.path.basename(bas)[:-4], src=modules(bas, os.path.join(b, 'gui')),
                            out=out, hidden=m.group(1) if m else '1', both=True))
    for vbp in sorted(glob.glob(os.path.join(b, 'vb6', '*', '*.vbp'))):
        out = os.path.join(os.path.dirname(vbp), os.path.basename(vbp)[:-4] + '.out')
        its = [g for x in ('bas', 'frm', 'ctl') for g in glob.glob(os.path.join(os.path.dirname(vbp), '*.' + x))]
        m = re.search(r"(?m)^' hidden: (\d+)", '\n'.join(read(g) for g in its))
        if os.path.exists(out) and not only(glob.glob(os.path.join(os.path.dirname(vbp), '*.bas')) +
                                            glob.glob(os.path.join(os.path.dirname(vbp), '*.frm'))):
            got.append(Case('basic-gui', 'bas-vb6-' + os.path.basename(vbp)[:-4], vbp=vbp, out=out, hidden=m.group(1) if m else '1', both=True))
    return got


def tool(args):
    r = subprocess.run(args, capture_output=True, text=True, errors='replace')
    return r.returncode, r.stdout + r.stderr


def build_case(t, c, top):
    """gxpascal or gxbasic, then the target's clang: c.dir/prog, or c.problem"""
    c.dir = os.path.join(top, c.name)
    shutil.rmtree(c.dir, ignore_errors=True)
    gen = os.path.join(c.dir, 'gen')
    os.makedirs(gen)
    kit = t.sdk
    inc = ['-I' + os.path.join(kit, 'include'), '-I' + os.path.join(kit, 'include', 'aesxcl'), '-I' + gen]
    basic = c.kind.startswith('basic')
    gui = c.kind.endswith('-gui')
    cfiles = []
    if c.kind == 'graph' and c.src.endswith('.c'):
        cfiles = [c.src]
    elif basic:
        srcs = c.src
        if c.vbp:
            code, text = tool([VBIMPORT, '-o', gen, c.vbp])
            if code:
                c.problem = 'vbimport: ' + text
                return
            nproj = glob.glob(os.path.join(gen, '*.nproj'))[0]
            srcs = [os.path.join(gen, m) for m in re.findall(r'(?m)^\s*file "(.*)"', read(nproj)) if not m.endswith('.xfm')]
        code, text = tool([GXBASIC, '-o', gen, '-T', t.name] + srcs)
        if code:
            c.problem = 'gxbasic: ' + text
            return
    else:
        code, text = tool([GXPASCAL, '-o', gen, '-T', t.name] + c.more + RTL + [c.src])
        if code:
            c.problem = 'gxpascal: ' + text
            return
    if not cfiles:
        cfiles = sorted(glob.glob(os.path.join(gen, '*.c')))
    if basic:
        libs = (['-lgxbasic', '-lgx'] if gui else []) + ['-lgxrt']
    else:
        libs = (['-lgxpgui', '-lgxbasic', '-lgx'] if gui else []) + (['-lnprt', '-lgxrt'] if c.kind != 'graph' or
                                                                     not c.src.endswith('.c') else []) + ['-lbgi']
    gl = ['-laesxcl'] + t.ldpath + t.libs if gui else []
    lib = os.path.join(kit, 'lib')
    prog = os.path.join(c.dir, c.prog)
    args = t.base + t.gxflags + t.cxxlib + ['-std=gnu11', '-O1', '-fwrapv', '-fno-strict-aliasing', '-ffp-contract=off'] + (['-w'] if basic or gui else WARN) + inc + \
        (['-x', 'c'] + cfiles + ['-x', 'none'] if gui else cfiles) + ['-L' + lib] + libs + gl + ['-lm', '-lpthread', '-Wl,-rpath,$ORIGIN/../lib', '-o', prog]
    if t.netbsd:
        args += ['-Wl,-rpath,/usr/pkg/lib:/usr/X11R7/lib']
    rsp = prog + '.rsp'
    with open(rsp, 'w', encoding='utf-8') as f:
        f.write('\n'.join('"%s"' % a.replace('\\', '/') for a in args))
    code, text = tool([os.path.join(cross.LLVM, 'bin', 'clang++.exe' if gui else 'clang.exe'), '@' + rsp])
    if code:
        c.problem = 'clang: ' + text
        return
    warn = [l for l in text.splitlines() if 'warning:' in l]
    if warn and not (basic or gui):
        c.problem = 'warnings in the C: ' + '\n'.join(warn[:10])
        return
    # what it carries of zlib and SQLite is its own: a library of the system's must not find it there
    code, text = tool([os.path.join(cross.LLVM, 'bin', 'llvm-nm.exe'), '-D', '--defined-only', prog])
    seen = sorted(set(re.findall(r'(?m) [A-Z] ((?:in|de)flate\w*|crc32\w*|adler32\w*|gz\w+|sqlite3\w*)$', text)))
    if code or seen:
        c.problem = 'seen outside the program: ' + (' '.join(seen[:10]) or text)


def runner(cs, env):
    """the VM's script: each case in its folder, its output into its .stdout, .stderr, .code"""
    sh = ['cd %s || exit 1' % REMOTE, 'T=$(command -v timeout || command -v gtimeout)', 'export DISPLAY=:9 GXRT_LEAKS=1 AX_SOUND=null']   # (the media player plays to nobody)
    for c in cs:
        if c.problem:
            continue
        e = ['GXRT_LOCALE=%s' % c.locale]
        if c.hidden:
            e.append('GXRT_GUI_HIDDEN=%s' % c.hidden)
        if c.kind in ('tv', 'graph'):
            e += ['NPCON_TEST=$PWD/screen.txt', "NPCON_KEYS='%s'" % c.keys.replace("'", "'\\''")]
        sh.append('(cd %s && rm -f screen.txt && ln -sfn %s/fonts fonts && echo | %s env %s $T 60 ./%s >../%s.stdout '
                  '2>../%s.stderr; echo $? >../%s.code)' % (c.name, REMOTE, env, ' '.join(e), c.prog, c.name, c.name,
                                                           c.name))
    return '\n'.join(sh) + '\n'


def compare(c, res):
    """None, or why the case failed"""
    out = lines(res.get(c.name + '.stdout', ''))
    err = [l for l in lines(res.get(c.name + '.stderr', '')) if l and not l.startswith('theme: ')]
    code = res.get(c.name + '.code', '').strip()
    if code == '124':
        return 'did not end in time (killed; its last output may be missing)'
    if c.runtime is not None:
        allof = out + err
        if (c.code is None and code == '0') or (c.code is not None and code != str(c.code)) or \
                not any(c.runtime in l for l in allof):
            return 'exit %s, not "%s": %s' % (code, c.runtime, ' | '.join(allof[:6]))
        return None
    if code != '0':
        return 'exit code %s: %s' % (code, ' | '.join((err + out)[:8]))
    if c.both:
        out = lines('\n'.join(out + err))
    elif err:
        return 'stderr: ' + ' | '.join(err[:8])
    want = lines(read(expected(c.out))) if c.out else []
    if out != want and (c.out or c.kind not in ('tv', 'graph')):
        diff = ['line %d: want %r got %r' % (i + 1, want[i] if i < len(want) else None, out[i] if i < len(out) else None)
                for i in range(max(len(out), len(want))) if (want[i:i + 1] != out[i:i + 1])]
        return 'output: ' + '; '.join(diff[:6])
    if c.screen:
        got = lines(re.sub(r'\d\d:\d\d:\d\d', 'HH:MM:SS', res.get(c.name + '.screen', '')))
        want = lines(read(expected(c.screen)))
        if got != want:
            diff = ['line %d' % (i + 1) for i in range(max(len(got), len(want))) if want[i:i + 1] != got[i:i + 1]]
            return 'screen: lines ' + ', '.join(diff[:8])
    return None


def main(argv):
    names = [a for a in argv if not a.startswith('-') and a in cross.TARGETS]
    if len(names) != 1:
        sys.exit('usage: gxtest.py NAME [-only REGEX] [-nobuild] [-norun] (NAME: %s)' % ', '.join(cross.TARGETS))
    t = cross.Target(names[0])
    global SYSTEM, TARGET
    SYSTEM, TARGET = t.name.split('-')[0], t.name
    only = argv[argv.index('-only') + 1] if '-only' in argv else None
    jobs = int(argv[argv.index('-jobs') + 1]) if '-jobs' in argv else os.cpu_count() or 4
    for f in (GXPASCAL, GXBASIC, os.path.join(t.sdk, 'lib', 'libgxrt.a')):
        if not os.path.exists(f):
            sys.exit('gxtest: no %s (lang\\build.ps1; linux\\cross.py %s)' % (f, t.name))
    top = os.path.join(cross.CTOP, t.name, 'gx')
    cs = [c for c in cases(t.name) if not only or re.search(only, c.name)]
    if '-nobuild' not in argv:
        os.makedirs(top, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            list(ex.map(lambda c: build_case(t, c, top), cs))
    else:
        for c in cs:
            c.dir = os.path.join(top, c.name)
            if not os.path.exists(os.path.join(c.dir, c.prog)):
                c.problem = 'not built'
    built = [c for c in cs if not c.problem]
    print('gxtest: %s: %d cases, %d built' % (t.name, len(cs), len(built)), flush=True)
    qemu = []
    failed = [(c.name, 'build: ' + c.problem.strip().splitlines()[0][:300] if c.problem.strip() else 'build')
              for c in cs if c.problem]
    if '-norun' not in argv and built:
        buf = io.BytesIO()
        with tarfile.open(fileobj=buf, mode='w:gz') as tar:
            def add(path, arc, mode=0o644):
                data = open(path, 'rb').read()
                info = tarfile.TarInfo(arc)
                info.size, info.mode = len(data), mode
                tar.addfile(info, io.BytesIO(data))
            add(os.path.join(t.sdk, 'lib', 'libaesxcl.so'), 'lib/libaesxcl.so', 0o755)
            for f in glob.glob(os.path.join(t.sdk, 'fonts', '*')):
                add(f, 'fonts/' + os.path.basename(f))
            for c in built:
                add(os.path.join(c.dir, c.prog), c.name + '/' + c.prog, 0o755)
                if c.data:
                    for f in glob.glob(os.path.join(c.data, '*')):
                        if os.path.isfile(f) and not f.endswith(('.pp', '.inc')):
                            add(f, c.name + '/' + os.path.basename(f))
            test.send_libs(t.name)
            env = test.RUNENV
            script = runner(built, env.strip()).encode()
            info = tarfile.TarInfo('run.sh')
            info.size, info.mode = len(script), 0o755
            tar.addfile(info, io.BytesIO(script))
        r, text = test.ssh('rm -rf %s && mkdir -p %s && gzip -dc | tar xf - -C %s' % (REMOTE, REMOTE, REMOTE), buf.getvalue(), 600)
        if r:
            sys.exit('gxtest: could not send to the VM: ' + text)
        test.ssh('pkill -x Xvfb; (Xvfb :9 -screen 0 1024x768x24 -nolisten tcp >/dev/null 2>&1 &); sleep 1', timeout=30)
        test.ssh('sh %s/run.sh >/dev/null 2>&1' % REMOTE, timeout=7200)
        test.ssh('pkill -x Xvfb', timeout=30)
        res = {}
        raw = subprocess.run(build.SSH + [test.PATHS + 'cd %s && tar cf - *.stdout *.stderr *.code $(ls -d */screen.txt '
                                          '2>/dev/null) | gzip -c' % REMOTE], capture_output=True, timeout=600).stdout
        with tarfile.open(fileobj=io.BytesIO(raw), mode='r:gz') as tar:
            for m in tar.getmembers():
                if m.isfile():
                    n = m.name.replace('/screen.txt', '.screen')
                    res[n] = tar.extractfile(m).read().decode('utf-8', 'replace')
        for c in built:
            why = compare(c, res)
            known = QEMU.get((t.name.split('-')[1], c.name))
            if why and known:
                qemu.append((c.name, known))
            elif why:
                failed.append((c.name, why))
            else:
                print('ok   %s' % c.name, flush=True)
    for n, why in qemu:
        print('qemu %s: %s' % (n, why), flush=True)
    for n, why in failed:
        print('FAIL %s: %s' % (n, why), flush=True)
    print('gxtest: %s: %d of %d passed%s' % (t.name, len(cs) - len(failed) - len(qemu), len(cs),
                                            ', %d the VM\'s fault' % len(qemu) if qemu else '') if '-norun' not in argv else
          'gxtest: %s: %d built, %d failed to build' % (t.name, len(built), len(cs) - len(built)), flush=True)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
