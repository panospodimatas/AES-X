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
FONTS = ('UNIFONT.OTF', 'NOTOSANS.TTF', 'NOTOSANB.TTF', 'FIRACODE.TTF', 'FIRACODB.TTF',
         'OFL-UNIFONT.TXT', 'OFL-NOTO.TXT', 'OFL-FIRA.TXT')
COMPAT = ('osbind.h', 'mintbind.h', 'sound.h')  # spike\compat's TOS headers: the calls linux\tos_posix.c makes;
                                                # sound.h GemX's sound API, silent (v_sound)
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
    shutil.copytree(HERE, os.path.join(SRC, 'linux'), ignore=shutil.ignore_patterns('*.py', '__pycache__'))
    os.makedirs(os.path.join(SRC, 'web'))
    shutil.copy(os.path.join(REPO, 'web', 'vditest.c'), os.path.join(SRC, 'web', 'vditest.c'))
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
                if f.endswith(('.c', '.h', '.sh', '.txt', '.inc')):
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
