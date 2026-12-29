# gxtest.py - AES-X A12: gxBasic and gxPascal on Atari TOS -- their tests cross-built on Windows, run on Hatari's TTs
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I tos\gxtest.py [-only REGEX] [-nobuild] [-norun] [-jobs N] [-alone MACHINE]
#
# The kit first (py -I tos\build.py: libaesxcl.a and gx's libraries in AXL_CROSS\targets\tos-m68k), the compilers
# Windows's (spike\out\lang\bin: lang\build.ps1) with -T tos-m68k.  The cases are linux\gxtest.py's -- lang\tests' as
# its suites find them, "// not: tos" and "' only: ..." heeded -- and so is the check (compare): what a program printed,
# its exit code, its screen (Turbo Vision's and the BGI's, NPCON_TEST), against NAME.tos.out, else NAME.gemx.out (GemX's: the
# run times' Atari ways are TOS's too), else NAME.unix.out, else NAME.out.  Each program is built by the m68k GCC as lib\gx.txt says (NAME.PRG: the AES starts each, the run time's
# calls into GEM -- its scrap, the desktop's size -- being a GEM program's), in a folder of its own (the case's name:
# D: is VFAT) on D:, and the cases are shared among AXL_TOS_JOBS (4) TTs at once (tos\hatari\run.py, autorun's
# "split on": stdout and stderr apart), each case AXL_GX_SECS (600) at most.  Built into AXL_CROSS\tos-m68k\gx.
# -alone MACHINE (tos\hatari\alone.py's): EmuTOS alone, a boot for each case; "TOS" for what TOS itself has not (LIMITS).
import concurrent.futures, glob, os, re, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(REPO, 'linux'))
import gxtest as lg  # noqa: E402  (linux\gxtest.py: its cases and its compare)
import importlib.util  # noqa: E402


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


tb = load('tosbuild', os.path.join(HERE, 'build.py'))
NAME = tb.NAME
TOP = os.path.join(tb.CTOP, NAME, 'gx')
JOBS = int(os.environ.get('AXL_TOS_JOBS', '4'))
SECS = int(os.environ.get('AXL_GX_SECS', '600'))    # (regex3: some 300-600 s of the emulated TT's time)


def build_case(c):
    """gxpascal or gxbasic, then the m68k GCC: c.dir\\NAME.PRG, or c.problem"""
    c.dir = os.path.join(TOP, c.name)
    shutil.rmtree(c.dir, ignore_errors=True)
    gen = os.path.join(c.dir, 'gen')
    os.makedirs(gen)
    basic = c.kind.startswith('basic')
    gui = c.kind.endswith('-gui')
    cfiles = []
    if c.kind == 'graph' and c.src.endswith('.c'):
        cfiles = [c.src]
    elif basic:
        srcs = c.src
        if c.vbp:
            code, text = lg.tool([lg.VBIMPORT, '-o', gen, c.vbp])
            if code:
                c.problem = 'vbimport: ' + text
                return
            nproj = glob.glob(os.path.join(gen, '*.nproj'))[0]
            srcs = [os.path.join(gen, m) for m in re.findall(r'(?m)^\s*file "(.*)"', lg.read(nproj))
                    if not m.endswith('.xfm')]
        code, text = lg.tool([lg.GXBASIC, '-o', gen, '-T', NAME] + srcs)
        if code:
            c.problem = 'gxbasic: ' + text
            return
    else:
        code, text = lg.tool([lg.GXPASCAL, '-o', gen, '-T', NAME] + c.more + lg.RTL + [c.src])
        if code:
            c.problem = 'gxpascal: ' + text
            return
    if not cfiles:
        cfiles = sorted(glob.glob(os.path.join(gen, '*.c')))
    kind = ('basic' if basic else 'pascal') + ('-gui' if gui else '')
    libs = tb.GX_LIBS[kind]
    if c.kind == 'graph' and c.src.endswith('.c'):
        libs = tb.GX_LIBS['c-bgi']
    inc = ['-I' + os.path.join(tb.SDK, *i.split('/')) for i in tb.GX_INC] + ['-I' + gen]
    prog = os.path.join(c.dir, c.prog + '.PRG')
    args = tb.CPU + tb.GX_CFLAGS + tb.GX_PROG + ['-O1', '-w'] + inc + cfiles + tb.GX_LDFLAGS + \
        ['-L' + os.path.join(tb.SDK, 'lib'), '-Wl,--start-group'] + libs + \
        ['-lgem', '-lm', '-Wl,--end-group', '-o', prog]
    rsp = os.path.join(c.dir, 'cc.rsp')
    with open(rsp, 'w', encoding='utf-8') as f:
        f.write('\n'.join('"%s"' % a.replace('\\', '/') for a in args))
    code, text = lg.tool([tb.tool('gcc'), '@' + rsp])
    if code:
        c.problem = 'gcc: ' + text[-3000:]


def script(cs, at):
    """a machine's AUTORUN.TXT: each case's environment, then its program; AT[line] = case"""
    lines = ['split on', 'env GXRT_LEAKS=1']
    for c in cs:
        lines.append('env GXRT_LOCALE=%s' % c.locale)
        lines.append('env GXRT_GUI_HIDDEN=%s' % c.hidden if c.hidden else 'unset GXRT_GUI_HIDDEN')
        if c.kind in ('tv', 'graph'):
            lines.append('env NPCON_TEST=/d/OUT/%s.SCR' % c.name)
            lines.append('env NPCON_KEYS=%s' % c.keys)
        else:
            lines += ['unset NPCON_TEST', 'unset NPCON_KEYS']
        lines.append('run %d %s\\%s.PRG' % (SECS, c.name, c.prog))
        at[len(lines)] = c
    return '\r\n'.join(lines) + '\r\n'


def run_all(built):
    """the cases on JOBS machines at once; {case.stdout / .stderr / .code / .screen: text}"""
    run = load('tosrun', os.path.join(HERE, 'hatari', 'run.py'))
    jobs = max(1, min(JOBS, len(built)))
    groups = [built[i::jobs] for i in range(jobs)]
    res = {}

    def one(i):
        d = os.path.join(TOP, '_job%d' % i)
        shutil.rmtree(d, ignore_errors=True)
        os.makedirs(d)
        at = {}
        path = os.path.join(d, 'AUTORUN.TXT')
        with open(path, 'w', newline='') as f:
            f.write(script(groups[i], at))
        files = []
        for c in groups[i]:
            cd = os.path.join(d, c.name)
            os.makedirs(cd)
            shutil.copyfile(os.path.join(c.dir, c.prog + '.PRG'), os.path.join(cd, c.prog + '.PRG'))
            if c.data:
                for f in glob.glob(os.path.join(c.data, '*')):
                    if os.path.isfile(f) and not f.endswith(('.pp', '.inc')):
                        shutil.copyfile(f, os.path.join(cd, os.path.basename(f)))
            files.append(cd)
        got = os.path.join(d, 'got')
        run.run(path, got, files, tt=os.path.join(tb.CTOP, NAME, 'tt%d' % i), timeout=180 + SECS * len(groups[i]))
        return at, got
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        done = list(ex.map(one, range(jobs)))
    for at, got in done:
        codes = {}
        p = os.path.join(got, 'RESULT.TXT')
        if os.path.exists(p):
            for line in open(p):
                w = line.split()
                if len(w) >= 3:
                    codes[int(w[0])] = int(w[-1])

        def text(n):
            q = os.path.join(got, n)
            return open(q, encoding='utf-8', errors='replace').read() if os.path.exists(q) else ''
        for n, c in at.items():
            res[c.name + '.stdout'] = text('%d.TXT' % n)
            res[c.name + '.stderr'] = text('%d.ERR' % n)
            code = codes.get(n)
            res[c.name + '.code'] = 'not run' if code is None else '124' if code == -1 else str(code)
            scr = [f for f in os.listdir(got) if f.upper() == (c.name + '.SCR').upper()]
            if scr:
                res[c.name + '.screen'] = text(scr[0])
    return res


# what TOS without MiNT has not, whatever the run times do: these cases' differences are expected there
LIMITS = {
    'pas-sufiles': "GEMDOS cannot make a file shorter (Truncate)",
    'pas-gui-canvastest': "8.3 names: X.png.none is X.png",
    'bas-files': "8.3 names: Dir's",
    'bas-gui-filestest': "names in capitals: b.TXT is b.txt",
    'bas-vb6lib': "no shell for Shell's command line"}
LIMITS_ST = {
    'pas-json3': "5 MB for its 700 KB text",
    'pas-regex3': "4 MB: a block of 655 KB, with 1.3 MB in use",
    'pas-zstream1': "4 MB: a block of 1.2 MB, twice",
    'bas-filesystem': "no battery clock: a new file's date is TOS's own",
    'bas-regexp': "4 MB: its longest text",
    'bas-xmlfile': "4 MB: a document of 20000 elements",
    'pas-zipper1': "no battery clock: today is EmuTOS's own date"}


def run_alone(built, machine):
    """the cases on MACHINE with EmuTOS alone (hatari\\alone.py), a boot each; as run_all's"""
    al = load('alone', os.path.join(HERE, 'hatari', 'alone.py'))
    res = {}

    def one(c):
        env = ['GXRT_LEAKS=1', 'GXRT_LOCALE=%s' % c.locale] + (['GXRT_GUI_HIDDEN=%s' % c.hidden] if c.hidden else [])
        if c.kind in ('tv', 'graph'):
            env += ['NPCON_TEST=/d/OUT/SCREEN.TXT', 'NPCON_KEYS=%s' % c.keys]
        fs = [os.path.join(c.dir, c.prog + '.PRG')]
        if c.data:
            fs += [f for f in glob.glob(os.path.join(c.data, '*')) if os.path.isfile(f) and not f.endswith(('.pp', '.inc'))]
        d = os.path.join(TOP, '_' + machine, c.name)
        code, out, err, note = al.run(d, machine, env, c.prog + '.PRG', '', fs, SECS, True)
        res[c.name + '.stdout'], res[c.name + '.stderr'] = out, err
        res[c.name + '.code'] = note if code is None else str(code)
        res[c.name + '.screen'] = al.read(os.path.join(d, 'hd', 'd', 'OUT', 'SCREEN.TXT'))
    with concurrent.futures.ThreadPoolExecutor(JOBS * 2) as ex:
        list(ex.map(one, built))
    return res


def expected(out):
    """the .out (or .screen) a case wants on TOS: NAME.tos.out, else GemX's (NAME.gemx.out: the run times' Atari ways,
    GX_ATARI's, are TOS's too -- its locale, the _IDT cookie's), else NAME.unix.out, else NAME.out"""
    if out:
        stem, ext = os.path.splitext(out)
        for alt in ('.tos', '.gemx', '.unix'):
            if os.path.exists(stem + alt + ext):
                return stem + alt + ext
    return out


def main(argv):
    lg.SYSTEM, lg.TARGET = 'tos', NAME
    lg.expected = expected
    only = argv[argv.index('-only') + 1] if '-only' in argv else None
    jobs = int(argv[argv.index('-jobs') + 1]) if '-jobs' in argv else os.cpu_count() or 4
    for f in (lg.GXPASCAL, lg.GXBASIC, os.path.join(tb.SDK, 'lib', 'libgxrt.a')):
        if not os.path.exists(f):
            sys.exit('gxtest: no %s (lang\\build.ps1; tos\\build.py)' % f)
    cs = [c for c in lg.cases(NAME) if not only or re.search(only, c.name)]
    if '-nobuild' not in argv:
        os.makedirs(TOP, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
            list(ex.map(build_case, cs))
    else:
        for c in cs:
            c.dir = os.path.join(TOP, c.name)
            if not os.path.exists(os.path.join(c.dir, c.prog + '.PRG')):
                c.problem = 'not built'
    built = [c for c in cs if not c.problem]
    print('gxtest: %s: %d cases, %d built' % (NAME, len(cs), len(built)), flush=True)
    failed = [(c.name, 'build: ' + (c.problem.strip().splitlines()[0][:300] if c.problem.strip() else ''))
              for c in cs if c.problem]
    if '-norun' not in argv and built:
        res = run_alone(built, argv[argv.index('-alone') + 1]) if '-alone' in argv else run_all(built)
        small = '-alone' in argv and re.match(r'st|tos[12]', argv[argv.index('-alone') + 1])    # an ST, an STE
        limits = {} if '-alone' not in argv else dict(LIMITS, **LIMITS_ST) if small else LIMITS
        known = []
        for c in built:
            why = 'not run (Hatari ended first)' if res.get(c.name + '.code') == 'not run' else lg.compare(c, res)
            if why and c.name in limits:
                known.append(c.name)
                print('TOS  %s: %s' % (c.name, limits[c.name]), flush=True)
            elif why:
                failed.append((c.name, why))
            else:
                print('ok   %s' % c.name, flush=True)
    for n, why in failed:
        print('FAIL %s: %s' % (n, why), flush=True)
    print('gxtest: %s: %d of %d passed%s' % (NAME, len(cs) - len(failed) - len(known), len(cs),
                                             ', %d TOS has not' % len(known) if known else '') if '-norun' not in argv else
          'gxtest: %s: %d built, %d failed to build' % (NAME, len(built), len(cs) - len(built)), flush=True)
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
