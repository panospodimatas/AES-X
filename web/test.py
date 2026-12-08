# test.py - AESXCL for the web (A10): its pages run in a headless Edge, their output checked
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\test.py [-only NAME,...]
#
# Each case: a page of web\build.py's (AXWEB_TOP\out\NAME), served by web\serve.py's handler on a free port and opened
# with ?log in Edge (AXWEB_EDGE; headless, its own profile, the window's size given), until its "ended" line or the
# case's time; then every expected line must be among the page's lines (~TEXT: a line holding TEXT), none of the absent
# ones.  The lines go to AXWEB_TOP\out\NAME.log, and a picture of the page to NAME.png.
import os, shutil, socket, subprocess, sys, tempfile, threading, time, http.server

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import serve  # noqa: E402

TOP = serve.TOP
OUT = os.path.join(TOP, 'out')
EDGE = os.environ.get('AXWEB_EDGE', r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')

# name, expected lines, absent ones, seconds
CASES = [
    ('vditest', ['workstation: ok', 'screen size: ok', 'fonts loaded: ok', 'red bar: ok', 'green bar: ok', 'blue bar: ok',
                 'line: ok', 'rounded box: ok', 'ellipse: ok', 'system font text: ok', 'outline font text: ok',
                 'ended: 0 failed'], ['~FAIL'], 60),
]


def free_port():
    s = socket.socket()
    s.bind(('127.0.0.1', 0))
    p = s.getsockname()[1]
    s.close()
    return p


def shot(name, png, profile):
    """a picture of the page: a second run of it that Edge itself ends (--screenshot, after its time budget)"""
    port = free_port()
    handler = lambda *x, **k: serve.Handler(*x, directory=OUT, **k)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', port), handler)
    srv.logfile, srv.until, srv.done = None, None, threading.Event()
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    if os.path.exists(png):
        os.remove(png)
    try:
        subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--user-data-dir=' + profile, '--window-size=1024,768',
                        '--virtual-time-budget=10000', '--screenshot=' + png,
                        'http://localhost:%d/%s/index.html' % (port, name)],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=120)
    except subprocess.TimeoutExpired:
        pass
    srv.shutdown()


def run_case(name, expect, absent, secs):
    log = os.path.join(OUT, name + '.log')
    if os.path.exists(log):
        os.remove(log)
    port = free_port()
    handler = lambda *x, **k: serve.Handler(*x, directory=OUT, **k)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', port), handler)
    srv.logfile, srv.until, srv.done = log, 'ended', threading.Event()
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    profile = tempfile.mkdtemp(prefix='axweb-edge-')
    png = os.path.join(OUT, name + '.png')
    url = 'http://localhost:%d/%s/index.html?log' % (port, name)
    edge = subprocess.Popen([EDGE, '--headless=new', '--disable-gpu', '--no-first-run', '--no-default-browser-check',
                             '--user-data-dir=' + profile, '--window-size=1024,768', url],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ended = srv.done.wait(secs)
    edge.kill()
    edge.wait()
    srv.shutdown()
    if ended and os.environ.get('AXWEB_SHOTS', '1') != '0':
        shot(name, png, profile)
    shutil.rmtree(profile, ignore_errors=True)
    lines = open(log, encoding='utf-8').read().splitlines() if os.path.exists(log) else []

    def has(want):
        return any(want[1:] in l for l in lines) if want.startswith('~') else want in lines
    missing = [w for w in expect if not has(w)]
    present = [w for w in absent if has(w)]
    ok = ended and not missing and not present
    why = []
    if not ended:
        why.append('did not end in %d s' % secs)
    if missing:
        why.append('missing: ' + ' | '.join(missing))
    if present:
        why.append('present: ' + ' | '.join(present))
    print('%s %s%s' % ('PASS' if ok else 'FAIL', name, '' if ok else '  (' + '; '.join(why) + ')'))
    if not ok:
        print('    ' + '\n    '.join(lines[-20:]))
    return ok


def main(argv):
    only = None
    if '-only' in argv:
        only = argv[argv.index('-only') + 1].split(',')
    if not os.path.exists(EDGE):
        sys.exit('test: no Edge at %s (AXWEB_EDGE)' % EDGE)
    failed = [c[0] for c in CASES if (not only or c[0] in only) and not run_case(*c)]
    print('all passed' if not failed else '%d failed: %s' % (len(failed), ' '.join(failed)))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
