# g5test.py - the BGI's window on X11 (A11 G5): lang\tests\bgiwin\winkeys.c played in a target's VM
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\g5test.py NAME
#
# NAME a target of linux\cross.py's.  winkeys.c is cross-built on Windows with the BGI's own sources (lang\src\bgi:
# the tree's, not the kit's libbgi.a), and xplay.c (an X client: the BSDs' VMs have no xdotool nor ImageMagick); both
# are sent to the VM (AXL_VM, AXL_PORT, as linux\test.py's) with the sysroot's libraries it lacks (test.send_libs:
# libX11 for a 32-bit program on a 64-bit BSD), and run there on an Xvfb with no window manager.  xplay reads the
# window's pixels (the picture 1:1, 640x480: blue, the red block in the middle; its picture into AXL_CROSS\NAME\g5\
# shot.png), then plays it: two clicks (left, right), then keys -- a, Shift+B, F1, Ctrl+C, Alt+X, Left, Return,
# Escape.  What winkeys printed must be WANT.  Then winkeys again, and its close box (WM_DELETE_WINDOW): it must end
# (exit 0) without its own end ("closed").
import glob, io, os, subprocess, sys, tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import build, cross, test  # noqa: E402

REMOTE = 'axg5'
WANT = ['graph: 640x480', 'drawn',
        'mouse: press 100,100 buttons 1', 'mouse: release 100,100 buttons 0',
        'mouse: press 400,300 buttons 2', 'mouse: release 400,300 buttons 0',
        'key: 61', 'key: 42', 'key: 00 3B', 'key: 03', 'key: 00 2D', 'key: 00 4B', 'key: 0D', 'key: 1B', 'closed']
# (the BGI's default palette, the VGA's 6-bit DAC's: BLUE 0000A8, RED A80000)
PIXELS = [((20, 20), (0, 0, 0xA8)), ((320, 240), (0xA8, 0, 0)), ((630, 470), (0, 0, 0xA8))]

SCRIPT = r'''cd ~/%(r)s || exit 1
export DISPLAY=:9
pkill -x Xvfb; (Xvfb :9 -screen 0 1024x768x24 -nolisten tcp >/dev/null 2>&1 &); sleep 1
run() {  # run N: winkeys, its output in outN.txt, errN.txt, codeN.txt; until it has drawn
    (%(env)s ./winkeys >out$1.txt 2>err$1.txt; echo $? >code$1.txt) &
    i=0; while [ $i -lt 100 ] && ! grep -q drawn out$1.txt 2>/dev/null; do sleep 0.1; i=$((i+1)); done
    sleep 0.5
}
ended() {  # ended N: up to 5 s for it
    i=0; while [ $i -lt 50 ] && [ ! -s code$1.txt ]; do sleep 0.1; i=$((i+1)); done
    [ -s code$1.txt ] || { pkill -x winkeys; echo timeout >code$1.txt; }
}
run 1
%(env)s ./xplay winkeys %(pixels)s shot:shot.ppm click:100,100,1 click:400,300,3 key:a key:b,s key:F1 key:c,c key:x,a \
    key:Left key:Return key:Escape >pixels.txt 2>xplay.txt
ended 1
run 2
%(env)s ./xplay winkeys close 2>>xplay.txt
ended 2
pkill -x Xvfb
'''


def png(ppm, path):
    """xplay's PPM as a PNG"""
    import struct, zlib
    head = ppm.split(b'\n', 3)
    w, h = (int(v) for v in head[1].split())
    data = head[3]
    raw = b''.join(b'\0' + data[y * w * 3:(y + 1) * w * 3] for y in range(h))

    def chunk(t, b):
        return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b) & 0xFFFFFFFF)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) +
                           chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))


def main(argv):
    if len(argv) != 1 or argv[0] not in cross.TARGETS:
        sys.exit('g5test: py -I linux\\g5test.py NAME (%s)' % ', '.join(cross.TARGETS))
    t = cross.Target(argv[0])
    bgi = os.path.join(build.REPO, 'lang', 'src', 'bgi')
    out = os.path.join(cross.CTOP, t.name, 'g5')
    os.makedirs(out, exist_ok=True)
    prog = os.path.join(out, 'winkeys')
    own = [a for i, a in enumerate(t.inc) if a != '-include' and (i == 0 or t.inc[i - 1] != '-include')]
    args = [os.path.join(cross.LLVM, 'bin', 'clang.exe')] + t.base + \
        ['-std=gnu11', '-O1', '-fwrapv', '-ffp-contract=off', '-w', '-I' + bgi, '-I' + os.path.join(build.REPO, 'lang', 'src')] + \
        own + sorted(glob.glob(os.path.join(bgi, '*.c'))) + [os.path.join(build.REPO, 'lang', 'tests', 'bgiwin', 'winkeys.c'),
                                                             '-lm', '-lpthread', '-o', prog]
    if t.netbsd:     # (netbsd-arm32: lld's own emulation, as cross.py's cxxlib gives it)
        args += ['-Wl,-rpath,/usr/pkg/lib:/usr/X11R7/lib'] + [a for a in t.cxxlib if a.startswith('-Wl,-m,')]
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        sys.exit('g5test: %s: build: %s' % (t.name, (r.stdout + r.stderr)[:3000]))
    xplay = os.path.join(out, 'xplay')
    args = [os.path.join(cross.LLVM, 'bin', 'clang.exe')] + t.base + ['-std=gnu11', '-O1', '-w'] + own + \
        [os.path.join(build.REPO, 'lang', 'tests', 'bgiwin', 'xplay.c'), '-o', xplay] + t.ldpath + ['-lX11']
    if t.netbsd:     # (netbsd-arm32: lld's own emulation, as cross.py's cxxlib gives it)
        args += ['-Wl,-rpath,/usr/pkg/lib:/usr/X11R7/lib'] + [a for a in t.cxxlib if a.startswith('-Wl,-m,')]
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode:
        sys.exit('g5test: %s: xplay: %s' % (t.name, (r.stdout + r.stderr)[:3000]))
    test.send_libs(t.name)
    pixels = ' '.join('pixel:%d,%d' % p for p, _ in PIXELS)
    script = (SCRIPT % {'r': REMOTE, 'env': ('env ' + test.RUNENV.strip()) if test.RUNENV.strip() else '',
                        'pixels': pixels}).encode()
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w:gz') as tar:
        for path, arc, mode in ((prog, 'winkeys', 0o755), (xplay, 'xplay', 0o755)):
            data = open(path, 'rb').read()
            info = tarfile.TarInfo(arc)
            info.size, info.mode = len(data), mode
            tar.addfile(info, io.BytesIO(data))
        info = tarfile.TarInfo('run.sh')
        info.size, info.mode = len(script), 0o755
        tar.addfile(info, io.BytesIO(script))
    code, text = test.ssh('rm -rf %s && mkdir -p %s && tar xzf - -C %s' % (REMOTE, REMOTE, REMOTE), buf.getvalue(), 300)
    if code:
        sys.exit('g5test: could not send to the VM: ' + text)
    test.ssh('sh %s/run.sh >%s/run.log 2>&1' % (REMOTE, REMOTE), timeout=120)
    raw = subprocess.run(build.SSH + [test.PATHS + 'cd %s && tar czf - out1.txt err1.txt code1.txt out2.txt err2.txt '
                                      'code2.txt pixels.txt xplay.txt run.log shot.ppm 2>/dev/null' % REMOTE], capture_output=True, timeout=120).stdout
    res = {}
    with tarfile.open(fileobj=io.BytesIO(raw), mode='r:gz') as tar:
        for m in tar.getmembers():
            if m.isfile():
                res[m.name] = tar.extractfile(m).read()
    if 'shot.ppm' in res:
        png(res['shot.ppm'], os.path.join(out, 'shot.png'))
    txt = {k: v.decode('utf-8', 'replace') for k, v in res.items() if k != 'shot.ppm'}
    problems = []
    if txt.get('xplay.txt', '').strip():
        problems.append('xplay: ' + txt['xplay.txt'].strip()[:500])
    got = [l.rstrip() for l in txt.get('out1.txt', '').splitlines()]
    if txt.get('code1.txt', '').strip() != '0':
        problems.append('exit %s: %s' % (txt.get('code1.txt', '').strip(), txt.get('err1.txt', '').strip()[:500]))
    if got != WANT:
        problems.append('output: want %s, got %s' % (WANT, got))
    seen = {tuple(int(v) for v in l.split()[1].split(',')): int(l.split()[2], 16)
            for l in txt.get('pixels.txt', '').splitlines() if l.startswith('pixel ')}
    for p, want in PIXELS:
        c = seen.get(p)
        if c is None or (c >> 16, (c >> 8) & 0xFF, c & 0xFF) != want:
            problems.append('pixel %d,%d: want %02X%02X%02X, got %s' % (p + want + ('%06X' % c if c is not None else 'none',)))
    got2 = [l.rstrip() for l in txt.get('out2.txt', '').splitlines()]
    if txt.get('code2.txt', '').strip() != '0' or got2 != WANT[:2]:
        problems.append('the close box: exit %s, output %s' % (txt.get('code2.txt', '').strip(), got2))
    if not res:
        problems.append('nothing came back: ' + txt.get('run.log', ''))
    print('g5test: %s: %s' % (t.name, 'passed' if not problems else 'FAILED\n  ' + '\n  '.join(problems)), flush=True)
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
