# build.py - AESXCL for Linux and the BSDs (A8): built and run in a QEMU VM, driven from Windows over SSH
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\build.py                   GemX's sources vendored and patched, sent to the VM with AES-X's linux\ and
#                                          web\ and the fonts, built there (linux\build.sh)
#   py -I linux\build.py run PROG [VAR=VALUE ...]
#                                          PROG run in the VM on a virtual display (Xvfb), its output shown and its
#                                          picture (AXL_SHOT) brought back to AXL_TOP\out\PROG.png
#
# As web\build.py: GemX's sources (AXL_GEMX, default D:\claudelocal\wt\GemX) are copied -- gem\lib\{vdi,aes,theme,sys}
# as src/lib/..., GemX's own layout -- and changed in the copy (patch()); GemX's files stay as they are.  The VM:
# AXL_VM, default Debian 12's (D:\98.VMs\Qemu\x64\Debian12: SSH on 127.0.0.1:2223, its ssh\id_ed25519, user panos);
# start it first (Debian12.bat headless).  In the VM the tree is ~/axl, the build's output ~/axl/out.
import io, os, shutil, subprocess, sys, tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
GEMX = os.environ.get('AXL_GEMX', r'D:\claudelocal\wt\GemX')
TOP = os.environ.get('AXL_TOP', r'D:\claudelocal\aesxcl-linux')
FONTSRC = os.environ.get('AXL_FONTS', r'D:\claudelocal\gemx\out\disk\base0\slot\System\Fonts')
VM = os.environ.get('AXL_VM', r'D:\98.VMs\Qemu\x64\Debian12')
PORT = os.environ.get('AXL_PORT', '2223')
USER = os.environ.get('AXL_USER', 'panos')
SRC = os.path.join(TOP, 'stage')
PKG = os.environ.get('AXL_PKG', r'D:\claudelocal\gemx\src\pkg')     # GemX's unpacked sources (its tools\pkg.py)
LEXERS = ('LexCPP', 'LexMarkdown', 'LexPython', 'LexMake', 'LexProps', 'LexBash', 'LexBatch', 'LexDiff', 'LexAsm',
          'LexNull')                    # (Notepad's: GemX's tools\axnotepad.py's, as web\build.py's)
CODELEXERS = ('LexPascal', 'LexVB')     # (TCodeEdit's besides: aesxcl\ax_code_lex.cxx)
FONTS = ('UNIFONT.OTF', 'NOTOSANS.TTF', 'NOTOSANB.TTF', 'FIRACODE.TTF', 'FIRACODB.TTF',
         'OFL-UNIFONT.TXT', 'OFL-NOTO.TXT', 'OFL-FIRA.TXT')
COMPAT = ('osbind.h', 'mintbind.h', 'sound.h')  # spike\compat's TOS headers: the calls linux\tos_posix.c makes;
                                                # sound.h GemX's sound API, silent (v_sound)
# gemsys.c's calls to GEM.PRG, which linux\aes_x11.c answers itself (renamed gemprg_* in the copy)
SERVER_CALLS = ('gemsys_gem', 'gemsys_ask', 'gemsys_wait', 'gemsys_wake', 'gemsys_screen', 'gemsys_dirty',
                'gemsys_shm_create', 'gemsys_shm_open', 'gemsys_shm_close')
SSH = ['ssh', '-o', 'BatchMode=yes', '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=/dev/null',
       '-o', 'LogLevel=ERROR', '-i', os.path.join(VM, 'ssh', 'id_ed25519'), '-p', PORT, USER + '@127.0.0.1']


def die(msg):
    print('build: ' + msg)
    sys.exit(1)


def patch(path, old, new):
    """a change to a vendored file, as a string replaced: it must find its text (GemX's files have CRLF)"""
    t = open(path, encoding='utf-8', newline='').read()
    if '\r\n' in t:
        old, new = old.replace('\n', '\r\n'), new.replace('\n', '\r\n')
    if old not in t:
        die('patch: "%s" not found in %s' % (old.split('\n')[0], path))
    open(path, 'w', encoding='utf-8', newline='').write(t.replace(old, new))


def vendor():
    """the tree the VM builds: GemX's sources (patched), AES-X's linux\\ and web\\, the fonts"""
    shutil.rmtree(SRC, ignore_errors=True)
    g = os.path.join(GEMX, 'gem')
    if not os.path.isdir(g):
        die('no %s (AXL_GEMX: a GemX checkout)' % g)
    s = os.path.join(SRC, 'src')
    for d in ('vdi', 'aes', 'theme', 'sys'):
        shutil.copytree(os.path.join(g, 'lib', d), os.path.join(s, 'lib', d))
    shutil.copy(os.path.join(g, 'lib', 'aes', 'gemshm.h'), os.path.join(s, 'lib', 'vdi', 'gemshm.h'))
    os.makedirs(os.path.join(s, 'tos'))
    shutil.copy(os.path.join(GEMX, 'lib', 'tos', 'include', 'basepage.h'), os.path.join(s, 'tos', 'basepage.h'))
    os.makedirs(os.path.join(s, 'compat'))
    for n in COMPAT:
        shutil.copy(os.path.join(REPO, 'spike', 'compat', n), os.path.join(s, 'compat', n))
    # printing (vdiprint.c) is not built yet: the spike's stub in its place
    shutil.copy(os.path.join(REPO, 'spike', 'prn_stub.c'), os.path.join(s, 'lib', 'vdi', 'prn_stub.c'))
    # GemX's own gemsys.c (Linux's already) keeps the keyboard's layout and the IDT as TOS cookies (Ssystem): the
    # cookie jar is linux\tos_posix.c's
    mb = os.path.join(s, 'compat', 'mintbind.h')
    patch(mb, '#endif', '#define S_GETCOOKIE 8                    /* (A8: gemsys.c\'s cookies) */\n'
                        '#define S_SETCOOKIE 9\nlong Ssystem(int mode, long arg1, long arg2);\n#endif')
    # libvdi's fonts: the folder fonts/ beside the program (as spike\build.ps1's cairo build), not GemX's /System/Fonts
    patch(os.path.join(s, 'lib', 'vdi', 'vditext.c'), '"/System/Fonts/"', '"fonts/"')
    # L2: the AES's server is the program's own (linux\aes_x11.c, as spike\aes_win.c on Windows): gemsys.c's calls to
    # GEM.PRG (its socket, its shared screen, its shared memory by name) renamed in the copy, out of the way -- the rest
    # of it (the keyboard's layout, the code pages, events, mutexes, the program's own path) is used as it is
    gs = os.path.join(s, 'lib', 'sys', 'gemsys.c')
    patch(gs, 'static size_t pages(size_t n)',
          '/* (AES-X linux\\build.py: the server is the program\'s own, linux\\aes_x11.c) */\n' +
          ''.join('#define %s gemprg_%s\n' % (n, n[7:]) for n in SERVER_CALLS) + '\nstatic size_t pages(size_t n)')
    a = os.path.join(s, 'lib', 'aes')
    #  - pointer-sized fields are `long` in libaes: intptr_t (as spike\build.ps1's; the same width on LP64, but so
    #    the copy is the one the other builds have)
    patch(os.path.join(a, 'aes.h'), 'long ub_parm;', 'intptr_t ub_parm;')
    patch(os.path.join(a, 'aes.h'), 'long pb_parm;', 'intptr_t pb_parm;')
    #  - wind_calc's sums are the native frame's (aes_x11.c: the window manager's frame, the menu bar in the window)
    wf = os.path.join(a, 'wframe.h')
    patch(wf, 'static inline struct wrect wf_calc(int type, int kind, struct wrect r)',
          'struct wrect aesw_calc(int type, int kind, struct wrect r);\n'
          'static inline struct wrect wf_calc_gem(int type, int kind, struct wrect r)')
    patch(wf, '/* The parts, as a click finds them */',
          'static inline struct wrect wf_calc(int type, int kind, struct wrect r) { return aesw_calc(type, kind, r); }\n'
          '/* The parts, as a click finds them */')
    #  - what is drawn on the screen in no window (a form_dial dialog, an alert: kind 0; a pop-up menu: kind 1) is told
    #    to the server (ops 150 and 151), which shows it in a window of its own (an overlay), as spike\build.ps1's
    patch(os.path.join(a, 'aes_int.h'), 'void aes_screen_keep(short x, short y, short w, short h);',
          'void aes_screen_keep(short x, short y, short w, short h, short kind);')
    fm = os.path.join(a, 'form.c')
    patch(fm, 'void aes_screen_keep(short x, short y, short w, short h)',
          'void aes_screen_keep(short x, short y, short w, short h, short kind)')
    patch(fm, '    nkept++;', '    nkept++;\n    { short in5[5] = { kind, x, y, w, h }; aes_server(150, in5, 5, NULL, 0); }')
    patch(fm, '    free(kept[nkept].pixels);',
          '    free(kept[nkept].pixels);\n    { short in1[1] = { 0 }; aes_server(151, in1, 1, NULL, 0); }')
    patch(fm, 'aes_screen_keep((short)(x - 3), (short)(y - 3), (short)(w + 6), (short)(h + 6));',
          'aes_screen_keep((short)(x - 3), (short)(y - 3), (short)(w + 6), (short)(h + 6), 0);')
    mn = os.path.join(a, 'menu.c')
    patch(mn, 'aes_screen_keep((short)(nx - 3), (short)(ny - 3), (short)(br.g_w + 6), (short)(br.g_h + 6));',
          'aes_screen_keep((short)(nx - 3), (short)(ny - 3), (short)(br.g_w + 6), (short)(br.g_h + 6), 1);')
    #  - L4: the desktop's look (linux\look_x11.c) over the theme look() reads, as web\build.py puts the browser's
    lk = os.path.join(s, 'lib', 'aes', 'look.c')
    patch(lk, 'static struct theme the;', 'void aes_native_theme(struct theme *t);\nstatic struct theme the;')
    patch(lk, '    loaded = 1;', '    aes_native_theme(&the);\n    loaded = 1;')
    #  - L4: an editor object with no frame (AESXCL's memo) in the theme's colours, as a framed one is already: its WHITE
    #    the window's ground, its BLACK the ink (a dark look's memo was white)
    ed = os.path.join(a, 'editdraw.c')
    patch(ed, '        fill(vh, x, y, w, h, e ? e->bcolour : WHITE);',
          '        fill(vh, x, y, w, h, e && e->bcolour != WHITE ? e->bcolour : LOOK_PEN(TC_WINDOW));')
    patch(ed, '                                                                      : LOOK_PEN(TC_INK)) : e->tcolour;',
          '                                                                      : LOOK_PEN(TC_INK))\n'
          '                        : e->tcolour != BLACK ? e->tcolour : LOOK_PEN(TC_INK);')
    #  - L3: form_alert's buttons told to the shell (where they are, their words), for its tests' dlg:N (as GemX's
    #    gate ax0 reads GEMTRACE's "AES: alert button" lines)
    patch(fm, '    if (getenv("GEMTRACE")) {                   /* C9b5d: where its buttons are, for the gates */',
          '    {                                           /* (AES-X linux\build.py: the buttons, for the shell) */\n'
          '        void aesw_alert_buttons(int n, const char *words, int room, const short *xywh);\n'
          '        short r_[4 * 8];\n'
          '        for (int k = 0; k < nb && k < 8; k++)\n'
          '            r_[4 * k] = (short)(x + t[firstbut + k].ob_x), r_[4 * k + 1] = (short)(y + t[firstbut + k].ob_y),\n'
          '            r_[4 * k + 2] = t[firstbut + k].ob_width, r_[4 * k + 3] = t[firstbut + k].ob_height;\n'
          '        aesw_alert_buttons(nb < 8 ? nb : 8, &buttons[0][0], ALERT_BUTTON_B, r_);\n'
          '    }\n'
          '    if (getenv("GEMTRACE")) {                   /* C9b5d: where its buttons are, for the gates */')
    #  - menu_popup is the shell's pop-up menu, the menu bar's own (spike\aesx\menu_native.inc, as on Windows)
    inc = open(os.path.join(REPO, 'spike', 'aesx', 'menu_native.inc'), encoding='utf-8').read().replace('\r\n', '\n')
    head = 'short aes_menu_popup(MENU *in, short x, short y, MENU *out)\n{\n    if (!in || !in->mn_tree || !out)\n        return 0;'
    patch(mn, head, inc + head + '\n    {\n        int nr = native_popup(in, x, y, out);\n        if (nr >= 0) {\n'
          '            if (!nr)\n                memset(out, 0, sizeof(*out));\n            return (short)nr;\n        }\n    }')
    shutil.copytree(HERE, os.path.join(SRC, 'linux'), ignore=shutil.ignore_patterns('*.py', '__pycache__'))
    os.makedirs(os.path.join(SRC, 'web'))
    for n in ('vditest.c', 'aestest.c', 'axfolder.c'):   # (L5: axfolder.c, a folder chosen)
        shutil.copy(os.path.join(REPO, 'web', n), os.path.join(SRC, 'web', n))
    os.makedirs(os.path.join(SRC, 'spike'))
    shutil.copy(os.path.join(REPO, 'spike', 'hello.c'), os.path.join(SRC, 'spike', 'hello.c'))
    # L3: AESXCL (aesxcl\: its C, the GemX side ax_*_gemx.c, ncomp\, form\, the C++Builder layer cpp\, the demos) and
    # the files the demos read (spike\testdata\rsc: the GEM resources)
    shutil.copytree(os.path.join(REPO, 'aesxcl'), os.path.join(SRC, 'aesxcl'),
                    ignore=shutil.ignore_patterns('*.exe', '*.o', '*.a'))
    shutil.copytree(os.path.join(REPO, 'spike', 'testdata'), os.path.join(SRC, 'spike', 'testdata'))
    # L5: GemX's Notepad (AXL_GEMX's apps\notepad, as it is) and what it is made of: Scintilla and Lexilla (GemX's
    # package cache, AXL_PKG: their sources and the lexers Notepad's kind has, as web\build.py takes them)
    shutil.copytree(os.path.join(GEMX, 'apps', 'notepad'), os.path.join(SRC, 'apps', 'notepad'))
    os.makedirs(os.path.join(SRC, 'gem', 'lib', 'vdi'))      # (charset.c's "../../gem/lib/vdi/codepages.h": GemX's tree's)
    shutil.copy(os.path.join(GEMX, 'gem', 'lib', 'vdi', 'codepages.h'), os.path.join(SRC, 'gem', 'lib', 'vdi'))
    sci, lex = os.path.join(PKG, 'scintilla'), os.path.join(PKG, 'lexilla')
    if not os.path.isdir(sci) or not os.path.isdir(lex):
        die('no %s or %s (AXL_PKG: GemX\'s src\\pkg, its scintilla and lexilla unpacked)' % (sci, lex))
    for d in ('include', 'src'):
        shutil.copytree(os.path.join(sci, d), os.path.join(SRC, 'sci', 'scintilla', d))
    for d in ('include', 'lexlib'):
        shutil.copytree(os.path.join(lex, d), os.path.join(SRC, 'sci', 'lexilla', d))
    os.makedirs(os.path.join(SRC, 'sci', 'lexilla', 'lexers'))
    for n in LEXERS + CODELEXERS:
        shutil.copy(os.path.join(lex, 'lexers', n + '.cxx'), os.path.join(SRC, 'sci', 'lexilla', 'lexers', n + '.cxx'))
    os.makedirs(os.path.join(SRC, 'fonts'))
    for n in FONTS:
        shutil.copy(os.path.join(FONTSRC, n), os.path.join(SRC, 'fonts', n))


def ssh(cmd, data=None, capture=False):
    r = subprocess.run(SSH + [cmd], input=data, capture_output=capture)
    return r


def send():
    """the tree as a tar, unpacked in the VM as ~/axl (the old one gone); text files with LF"""
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w') as tar:
        for root, _, files in os.walk(SRC):
            for f in files:
                p = os.path.join(root, f)
                data = open(p, 'rb').read()
                if f.endswith(('.c', '.h', '.sh', '.txt', '.inc', '.cpp', '.hpp', '.cxx', '.cc')):
                    data = data.replace(b'\r\n', b'\n')
                info = tarfile.TarInfo(os.path.relpath(p, SRC).replace(os.sep, '/'))
                info.size = len(data)
                info.mode = 0o755 if f.endswith('.sh') else 0o644
                tar.addfile(info, io.BytesIO(data))
    r = ssh('rm -rf ~/axl && mkdir ~/axl && tar xf - -C ~/axl', buf.getvalue())
    if r.returncode:
        die('could not send the tree to the VM (is it running? %s)' % VM)


def build():
    vendor()
    send()
    r = ssh('sh ~/axl/linux/build.sh')
    if r.returncode:
        die('failed in the VM')


def run(prog, env):
    """PROG on Xvfb in the VM (1024x768x24), its output shown, its picture brought back"""
    os.makedirs(os.path.join(TOP, 'out'), exist_ok=True)
    shot = '/tmp/axl-%s.png' % prog
    vars_ = ' '.join(["AXL_SHOT=%s" % shot] + env)
    r = ssh('cd ~/axl/out/bin && rm -f %s && %s xvfb-run -a -s "-screen 0 1024x768x24" ./%s; echo "exit $?"'
            % (shot, vars_, prog))
    got = ssh('cat %s' % shot, capture=True)
    if got.returncode == 0 and got.stdout:
        out = os.path.join(TOP, 'out', prog + '.png')
        open(out, 'wb').write(got.stdout)
        print('build: picture %s' % out)
    return r.returncode


if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == 'run':
        sys.exit(run(sys.argv[2], sys.argv[3:]))
    build()
