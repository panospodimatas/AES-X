# test.py - AESXCL for the web (A10): its pages run in a headless Edge, their output checked
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I web\test.py [-only NAME,...]
#
# W3: also AESXCL's demos by gate ax0's cases -- GemX's tests\qemu\ax0cases.py (AXWEB_GEMX's: AES-X's spike\test.ps1
# as GemX's own AES answers it, read, not changed), each its script played by the page (?inject=, web\shell.html)
# with AXTRACE=1 and GEMTRACE=1, its arguments ?args=, until the program ends ("GEM: ended") -- named ax:CASE.
# Not here: the rsc-hrd, -def, -dfn cases (their names files are made by ax0.py).
# Each case: a page of web\build.py's (AXWEB_TOP\out\NAME), served by web\serve.py's handler on a free port and opened
# with ?log in Edge (AXWEB_EDGE; headless, its own profile, the window's size given), until its "ended" line or the
# case's time; then every expected line must be among the page's lines (~TEXT: a line holding TEXT; TEXT~: one starting
# with it), none of the absent ones.  The lines go to AXWEB_TOP\out\NAME.log, and pictures of the page to NAME*.png.
import os, shutil, socket, subprocess, sys, tempfile, threading, time, http.server
from urllib.parse import quote

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import serve  # noqa: E402
GEMX = os.environ.get('AXWEB_GEMX', r'D:\claudelocal\wt\GemX')

TOP = serve.TOP
OUT = os.path.join(TOP, 'out')
EDGE = os.environ.get('AXWEB_EDGE', r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')

# name, the page's query (?log added; steps: web/shell.html's), expected lines, absent ones, seconds.  A case whose
# steps take the page's picture (shot:NAME) has it from them; the others from a second run of Edge's (shot())
AESTEST_STEPS = ';'.join([
    'until:redraw: ok', 'shot:aestest-1',
    'type:hi', 'until:key: i',                                  # keys to the window's owner
    'click:work', 'until:button: 1',                            # a click in the work area
    'click:File', 'until:drop-down', 'shot:aestest-2',          # GemX's menu bar: a drop-down
    'click:Alert...', 'wait:500', 'shot:aestest-3', 'key:Enter', 'until:alert: 1',
    'click:File', 'until:drop-down', 'click:Dialog...', 'until:AXW at dlgcancel', 'wait:300',
    'click:dlgcheck', 'type: web', 'wait:200', 'shot:aestest-4', 'click:dlgok', 'until:dialog:',
    'down:title', 'move:400,200', 'move:500,260', 'up', 'until:moved:',     # the window dragged by its title
    'wait:300', 'shot:aestest-5',
    'wheel:work,300', 'until:wheel: 9 lines', 'wheel:work,0,-100', 'until:wheel: -3 lines across',   # (W7) the wheel
    'resize:480,300', 'until:GEM: 1 window asked back in', 'until:moved: ok', 'wait:300', 'shot:aestest-6',  # (W8)
    'click:closer', 'until:ended'])
CASES = [
    ('vditest', '', ['workstation: ok', 'screen size: ok', 'fonts loaded: ok', 'red bar: ok', 'green bar: ok',
                     'blue bar: ok', 'line: ok', 'rounded box: ok', 'ellipse: ok', 'system font text: ok',
                     'outline font text: ok', 'ended: 0 failed'], ['~FAIL'], 60),
    ('aestest', 'env=GEMTRACE_MENU=1&steps=' + AESTEST_STEPS,
     ['appl_init: ok (1)', 'window: ok (1)', 'redraw: ok', '~key: h (0x2368', '~key: i (0x1769', 'button: 1 at ~',
      'alert: 1', '~dialog: OK, check off, text "AESXCL web"', '~moved: ok', '~wheel: 9 lines at ',
      '~wheel: -3 lines across at ', 'GEM: screen 480x300', 'GEM: 1 window asked back in', 'closed', 'ended: 0 failed'],
     ['~FAIL', '~steps: timeout', '~steps: no place', '~error:'], 90),
]
# W4: GemX's Notepad as a page -- typed into, saved (Ctrl+S: the browser's save dialog, named by the test), a file
# opened (Ctrl+O: its own word pack, in its bundle), ended (Ctrl+Q); spike's script language (?inject=)
NOTEPAD_SCRIPT = ';'.join([
    'wait:1500', 'clickw:200,100', 'type:GemX web', 'key:1C0D', 'type:line two', 'wait:200', 'shot',
    'file:web.txt', 'key:1F13,4', 'wait:800',
    'file:/System/Apps/Notepad.gbx/lang/strings.msg', 'key:180F,4', 'wait:1000', 'shot',
    'key:1011,4'])
CASES.append(('notepad', 'env=AXTRACE=1&name=notepad&inject=' + NOTEPAD_SCRIPT,
              ['~NOTEPAD: ready', 'AXW file dialog: save /home/web_user/web.txt',
               'NOTEPAD: saved /home/web_user/web.txt, 17 bytes', 'AXW saved web.txt 17 bytes (a download)',
               'AXW file dialog: open /System/Apps/Notepad.gbx/lang/strings.msg',
               '~NOTEPAD: opened /System/Apps/Notepad.gbx/lang/strings.msg, ', 'NOTEPAD: ended', 'GEM: ended'],
              ['~inject: unknown', '~error:', '~AXW save failed'], 90, None, 'GEM: ended'))
# W5: the browser's look -- form1 in the browser's light scheme, then its scheme changed to dark and back while it
# runs (the look read again, AESXCL told by AP_THEME, the form drawn anew); the pictures look-1 (light), look-2 (dark)
LOOK_STEPS = ';'.join([
    'until:AESXCL: form Form1', 'wait:400', 'shot:look-1',
    'scheme:dark', 'until:AESXCL: theme web-dark', 'wait:400', 'shot:look-2',
    'scheme:light', 'until:AESXCL: theme web-light', 'wait:200', 'click:ButtonClose', 'until:ended'])
CASES.append(('look', 'env=AXTRACE=1&scheme=light&steps=' + LOOK_STEPS,
              ['~AXW look scheme=light;canvas=', '~AXW look scheme=dark;canvas=', 'GEM: theme web-dark',
               'AESXCL: theme web-dark', 'AESXCL: theme web-light', 'click: ButtonClose', 'GEM: ended'],
              ['~steps: timeout', '~steps: no place', '~error:'], 90, 'form1', 'GEM: ended'))
# W7: text without keys -- form1's name: " wörld" put in as the browser's insertText (a tool's typing, dictation), then
# an input method's "日本語" (its composition ended); each character the program's, the non-ASCII ones by Unicode alone
TEXT_STEPS = ';'.join([
    'until:AESXCL: form Form1', 'wait:400', 'key:End', 'insert: wörld', 'until:AXW text: 6 characters',
    'compose:日本語', 'until:AXW text: 3 characters', 'wait:400', 'shot:text-1', 'click:ButtonClose', 'until:ended'])
CASES.append(('text', 'env=AXTRACE=1&scheme=light&steps=' + TEXT_STEPS,
              ['AXW text: 6 characters', 'AXW text: 3 characters', 'ended: Edit1 "AESXCL wörld日本語"', 'GEM: ended'],
              ['~steps: timeout', '~steps: no place', '~error:'], 90, 'form1', 'GEM: ended'))
# W8: a folder chosen (web\axfolder.c's TSelectDirectoryDialog): the page's lang folder named for the picker, written
# back as a picked folder is (folderwrite: a stand-in for the picker's handle); its files listed, NOTE.TXT written there
FOLDER_STEPS = ';'.join([
    'until:AESXCL: form Form1', 'wait:400', 'folderwrite:/home/web_user/lang', 'file:lang', 'click:ButtonFolder',
    'until:AXW folder: wrote', 'wait:300', 'shot:folder-1', 'click:ButtonClose', 'until:ended'])
CASES.append(('folder', 'env=AXTRACE=1&scheme=light&steps=' + FOLDER_STEPS,
              ['AXW file dialog: folder /home/web_user/lang', 'folder: /home/web_user/lang',
               'folder: 3 files: LangForm.xfm, po, strings.msg', 'folder: wrote NOTE.TXT',
               'AXW folder: wrote /home/web_user/lang/NOTE.TXT 32 bytes', 'ended'],
              ['~steps: timeout', '~steps: no place', '~error:', '~not written'], 60, 'axfolder', 'AESXCL: ended'))
# A13 V6: a PDF of a program's pages (demo\print.c), AESXCL's own print dialog, Return its OK
CASES.append(('print', 'env=AXTRACE=1&scheme=light&inject=' + 'wait:3000;key:1C0D;wait:1000',
              ['printers: ok', 'setup: ok', 'job: ok', 'page 1: ok', 'page 2: ok', "form's image: ok",
               "job's end: ok", 'file: ok', 'thrown away: ok', 'canvas: ok', "canvas's page: ok", 'dialog: 1 PDF file, pages 2 2-5, copies 3, orientation 2, paper 9, 2970x2100', 'ended'],
              ['FAIL', '~error:'], 60, 'print', 'AESXCL: ended'))
# letters typed at the same moment as a menu's item chosen, its key and the closer (demo\order.c, test.ps1's case)
CASES.append(('ax:order', 'env=AXTRACE=1&scheme=light&inject=' + quote(      # (ax:, its query quoted here)
    'wait:2500;type:abc;&menu:6;wait:500;type:d;&key:1F13,4;wait:500;type:ef;&close;wait:500', safe=''),
              ['save: "abc"', 'save: "abcd"', 'close: "abcdef"', 'ended'],
              ['save: ""', '~inject: unknown', '~error:'], 60, 'order', 'AESXCL: ended'))
# W6: Notepad's own copy and paste (Scintilla's text through AESXCL's clipboard, GEM's scrap): typed, Ctrl+A, Ctrl+C,
# " and paste" pasted after it; the case ends with its steps (Notepad would ask to save the change)
NOTEPAD_CLIP_STEPS = ';'.join([
    'until:AESXCL: control NotepadForm.Editor', 'wait:800', 'click:Editor', 'type:copy me', 'key:ctrl+KeyA',
    'wait:300', 'key:ctrl+KeyC', 'until:AXW clipboard: copied', 'key:End', 'paste: and paste',
    'until:AXW clipboard: pasted', 'wait:400', 'shot:notepad-clip'])
CASES.append(('notepad-clip', 'env=AXTRACE=1&scheme=light&steps=' + NOTEPAD_CLIP_STEPS,
              ['AESXCL: click NotepadForm.SelectAllItem', 'AESXCL: click NotepadForm.CopyItem',
               'AXW clipboard: copied 7 characters', 'AXW clipboard: pasted 10 characters', 'steps: done'],
              ['~steps: timeout', '~steps: no place', '~error:'], 60, 'notepad', 'steps: done'))
# W6: the page's window -- form1's name copied (Ctrl+C: GEM's scrap, and the browser's clipboard), " web" pasted after
# it (Ctrl+V with the browser's paste event: the scrap first, then the key), the page made smaller (the AES's screen
# and bar laid out again), the form closed by its button there; pictures clip-1 (the paste), clip-2 (900x600)
CLIP_STEPS = ';'.join([
    'until:AESXCL: form Form1', 'wait:400', 'key:ctrl+KeyC', 'until:AXW clipboard: copied', 'key:End',
    'paste: web', 'until:AXW clipboard: pasted', 'wait:400', 'shot:clip-1',
    'resize:900,600', 'until:GEM: screen 900x600', 'wait:400', 'shot:clip-2', 'click:ButtonClose', 'until:ended'])
CASES.append(('clip', 'env=AXTRACE=1&scheme=light&steps=' + CLIP_STEPS,
              ['AXW clipboard: copied 6 characters', 'AXW clipboard: pasted 4 characters', 'GEM: screen 900x600',
               'click: ButtonClose', 'ended: Edit1 "AESXCL web"', 'GEM: ended'],
              ['~steps: timeout', '~steps: no place', '~error:'], 90, 'form1', 'GEM: ended'))


AX_PAGES = {'FORM1.PRG': 'form1', 'LISTS.PRG': 'lists', 'BARS.PRG': 'bars', 'VIEWS.PRG': 'views', 'PAINT.PRG': 'paint',
            'DATES.PRG': 'dates', 'CANVAS.PRG': 'canvas', 'FONTS.PRG': 'fonts', 'LANG.PRG': 'lang', 'TOOLS.PRG': 'tools',
            'DESC.PRG': 'desc', 'RSC.PRG': 'rsc', 'CPPDEMO.PRG': 'cppdemo', 'LAYOUT.PRG': 'layout',
            'WINKEYS.PRG': 'winkeys'}     # (A11 G5: the BGI's window, web\build.py gx's page)
AX_SKIP = ('rsc-hrd', 'rsc-def', 'rsc-dfn')


# A13: a check box with AllowGrayed goes off, grayed, on, as Delphi's (gate ax0's form-keys as before: GemX's own says so
# once its pin has it)
GRAYED = {'click: CheckBox1 state 1': 'click: CheckBox1 state 2', 'click: CheckBox1 state 2': 'click: CheckBox1 state 1',
          'click: ButtonHello -> "Hello, World (large, maybe bold)"': 'click: ButtonHello -> "Hello, World (large, bold)"'}


def grayed(c, expect):
    """a case's expected lines in the order of now"""
    return [GRAYED.get(e, e) for e in expect] if c['name'] == 'form-keys' and 'maybe bold' in ''.join(expect) else expect


def ax_cases():
    """gate ax0's cases as this file's: (name, the page's query, expected, absent, seconds, page, the end's line)"""
    d = os.path.join(GEMX, 'tests', 'qemu')
    if not os.path.exists(os.path.join(d, 'ax0cases.py')):
        print('test: no %s (AXWEB_GEMX): no ax: cases' % os.path.join(d, 'ax0cases.py'))
        return []
    sys.path.insert(0, d)
    try:
        import ax0cases
    finally:
        sys.path.remove(d)
    out = []
    for c in ax0cases.CASES:
        if c['name'] in AX_SKIP or c['exe'] not in AX_PAGES:
            continue
        q = 'env=' + quote('AXTRACE=1;GEMTRACE=1', safe='') + '&name=' + quote('ax-' + c['name'], safe='')
        q += '&inject=' + quote(c['script'], safe='')
        if c['arg']:
            q += '&args=' + quote(' '.join(c['arg']), safe='')
        # (ax0's folder, ~/axdemos, is the page's working folder: /home/web_user)
        expect = [e.replace('/home/gate/axdemos/', '/home/web_user/') for e in c['expect']]
        # (A13 V7: the descriptors now, linux\test.py's)
        expect = [e.replace('62 components (0 not made), 675 members:', '66 components (0 not made), 716 members:') for e in expect]
        expect = grayed(c, expect)
        out.append(('ax:' + c['name'], q, expect + ['GEM: ended'],
                    list(c['absent']) + ['~inject: unknown', '~error:'], 90, AX_PAGES[c['exe']], 'GEM: ended'))
    return out


def end_edge(edge):
    """Edge ended with all its processes: its page's own lives on after the first one's end, and, the next case on
    the same port, its lines went into that case's (2026-12-09)"""
    subprocess.run(['taskkill', '/T', '/F', '/PID', str(edge.pid)], stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    try:
        edge.wait(10)
    except subprocess.TimeoutExpired:
        edge.kill()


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


def run_case(name, query, expect, absent, secs, page=None, until='ended'):
    page = page or name
    log = os.path.join(OUT, name.replace(':', '-') + '.log')
    if os.path.exists(log):
        os.remove(log)
    port = free_port()
    handler = lambda *x, **k: serve.Handler(*x, directory=OUT, **k)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', port), handler)
    srv.logfile, srv.until, srv.done = log, until, threading.Event()
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    profile = tempfile.mkdtemp(prefix='axweb-edge-')
    png = os.path.join(OUT, name.replace(':', '-') + '.png')
    if query and not name.startswith('ax:'):
        query = quote(query, safe='=&;:')
    url = 'http://localhost:%d/%s/index.html?log' % (port, page) + ('&' + query if query else '')
    edge = subprocess.Popen([EDGE, '--headless=new', '--disable-gpu', '--no-first-run', '--no-default-browser-check',
                             '--user-data-dir=' + profile, '--window-size=1024,768', url],
                            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ended = srv.done.wait(secs)
    end_edge(edge)
    srv.shutdown()
    if ended and 'shot' not in query and os.environ.get('AXWEB_SHOTS', '1') != '0':
        shot(page, png, profile)
    shutil.rmtree(profile, ignore_errors=True)
    lines = open(log, encoding='utf-8').read().splitlines() if os.path.exists(log) else []

    def has(want):
        if want.startswith('~'):
            return any(want[1:] in l for l in lines)
        if want.endswith('~'):
            return any(l.startswith(want[:-1]) for l in lines)
        return want in lines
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
    cases = CASES + ax_cases()
    failed = [c[0] for c in cases if (not only or c[0] in only or (c[0].startswith('ax:') and 'ax' in only))
              and not run_case(*c)]
    print('all passed' if not failed else '%d failed: %s' % (len(failed), ' '.join(failed)))
    return 1 if failed else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
