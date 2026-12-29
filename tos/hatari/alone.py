# alone.py - AES-X: one program run on an Atari with EmuTOS alone (no MiNT, no XaAES), in Hatari
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   run(DIR, MACHINE, ENV, PROG, ARGS, FILES, SECONDS, SPLIT) -> (code, stdout, stderr, note)
#
# A machine of its own each time (EmuTOS starts in a second or so, fast-forwarded): DIR\d is its drive D: (Hatari's
# GEMDOS drive: names of 8.3), PROG by tos\hatari\alone.c's ALONE.PRG.  code None: it did not end, or EmuTOS stopped
# ("Panic", note its lines).  MACHINES: st (68000, 4 MB, 640x400 in 2 colours; st1, st2: with 1
# and 2 MB), st480 (640x480: a window of the demos is higher than an ST's 400 lines), stmed (640x200 in 4), stlow
# (320x200 in 16), falcon (68030, no FPU, 14 MB, VGA in 16 colours), tt (68030, 68882).  EmuTOS and Hatari: run.py's (AXL_TOS).
# With Atari's own TOS, whose ROMs are the user's (never in the repository or a kit), in AXL_TOS_ROMS: tos104 (an ST),
# tos106 and tos162 (an STE), tos206 (a Mega STE), tos306 (a TT), tos404 (a Falcon); the same with "med" or "low" behind
# (tos104med): in colour; "480" behind: 640x480, as st480.  A TT and a Falcon with it are set to 640x480 in 16 colours
# (as they come: 320x200).  TOS 1.00 and 1.02 start no program by themselves: not here.
import os
import re
import shutil
import subprocess
import time

TOS = os.environ.get('AXL_TOS', r'D:\claudelocal\tos')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
HATARI = os.path.join(TOS, 'hatari-2.6.0_windows64', 'hatari.exe')
ALONE = os.path.join(CTOP, 'tos-m68k', 'out', 'ALONE.PRG')
MACHINES = {
    'st': ['--machine', 'st', '--memsize', '4', '--monitor', 'mono'],
    'st480': ['--machine', 'st', '--memsize', '4', '--monitor', 'mono', '--vdi', 'on', '--vdi-width', '640',
              '--vdi-height', '480', '--vdi-planes', '1'],
    'st1': ['--machine', 'st', '--memsize', '1', '--monitor', 'mono'],
    'st2': ['--machine', 'st', '--memsize', '2', '--monitor', 'mono'],
    'stmed': ['--machine', 'st', '--memsize', '4', '--monitor', 'rgb', '--tos-res', 'med'],
    'stlow': ['--machine', 'st', '--memsize', '4', '--monitor', 'rgb', '--tos-res', 'low'],
    'falcon': ['--machine', 'falcon', '--memsize', '14', '--monitor', 'vga', '--fpu', 'none', '--dsp', 'none'],
    'tt': ['--machine', 'tt', '--cpulevel', '3', '--fpu', '68882', '--fpu-softfloat', 'on', '--memsize', '10',
           '--ttram', '64', '--addr24', 'off', '--monitor', 'vga']}
ROMS = os.environ.get('AXL_TOS_ROMS', r'D:\Emulators\AtariST\TOS')
ROM = {'tos104': r'ST\104_us.img', 'tos106': r'ST\106_us.img', 'tos162': r'ST\162_us.img', 'tos206': r'ST\206_us.img',
       'tos306': r'TT\tos306us.img', 'tos404': r'Falcon\404.img'}
for _n, _m in (('tos104', 'st'), ('tos106', 'ste'), ('tos162', 'ste'), ('tos206', 'megaste')):
    _s = ['--machine', _m, '--memsize', '4', '--fast-boot', 'on']    # (no memory test)
    MACHINES[_n] = _s + ['--monitor', 'mono']
    MACHINES[_n + 'med'] = _s + ['--monitor', 'rgb', '--tos-res', 'med']
    MACHINES[_n + '480'] = ['--machine', 'st' if _m == 'st' else 'ste'] + MACHINES['st480'][2:] + ['--fast-boot', 'on']
    MACHINES[_n + 'low'] = _s + ['--monitor', 'rgb', '--tos-res', 'low']
MACHINES['tos306'] = MACHINES['tt'] + ['--tos-res', 'ttmed']
MACHINES['tos404'] = MACHINES['falcon']


def rom(machine):
    """MACHINE's TOS"""
    m = re.match(r'(tos\d{3})', machine)
    return os.path.join(ROMS, ROM[m.group(1)]) if m else os.path.join(TOS, 'tt', 'etos512us.img')


# a Falcon's NEWDESK.INF (Hatari adds its autostart line): #E's last two bytes its screen's mode, VsetMode's -- 640x480
# in 16 colours on a VGA monitor (Hatari's own one says 0000, 320x200)
FALCON_INF = ('#a000000', '#b000000', '#c7770007000600070055200505552220770557075055507703111103', '#d' + ' ' * 45,
              '#E 1A E1 FF 02 00 1A ', '#W 00 00 02 08 26 0C 00 @', '#M 01 00 00 FF C HARD DISK@ @ ', '#T 00 03 02 FF   TRASH@ @ ',
              '#F FF 04   @ *.*@ ', '#D FF 01   @ *.*@ ', '#G 03 FF   *.PRG@ @ ')


def home(d):
    """D as Hatari's own folder, for a TT's and a Falcon's NVRAM (never the user's)"""
    os.makedirs(os.path.join(d, 'AppData', 'Local', 'Hatari'), exist_ok=True)
    drive, path = os.path.splitdrive(d)
    return dict(HOME=d, HOMEDRIVE=drive, HOMEPATH=path)


def read(p):
    if not os.path.exists(p):
        return ''
    with open(p, encoding='utf-8', errors='replace') as f:
        return f.read()


def run(d, machine, env, prog, args='', files=(), seconds=60, split=False):
    shutil.rmtree(d, ignore_errors=True)
    drive = os.path.join(d, 'hd', 'd')
    os.makedirs(drive)
    os.makedirs(os.path.join(d, 'hd', 'c'))
    os.makedirs(os.path.join(d, 'shots'))
    for f in files:
        to = os.path.join(drive, os.path.basename(f))
        if os.path.isdir(f):
            shutil.copytree(f, to)
        else:
            shutil.copyfile(f, to)
    shutil.copyfile(ALONE, os.path.join(d, 'hd', 'c', 'ALONE.PRG'))
    with open(os.path.join(drive, 'ALONE.TXT'), 'w', newline='\r\n') as f:
        # (always split, joined below: on a folder as a drive Hatari closes a file that is both 1 and 2 with the first of
        # them, and the C library, which closes 2 first at the end, then wrote what stdout still had on the screen; the
        # Atari's own GEMDOS counts a file's users: with a disk's image it is all in the file)
        f.write(''.join('env %s\n' % e for e in env) + 'split\nrun %s %s\n' % (prog, args))
    if machine.startswith('tos4'):
        with open(os.path.join(d, 'hd', 'c', 'NEWDESK.INF'), 'w', newline='\r\n') as f:
            f.write('\n'.join(FALCON_INF) + '\n')
    cfg = os.path.join(d, 'hatari.cfg')
    open(cfg, 'w').close()
    cmd = [HATARI, '-c', cfg, '--tos', rom(machine)] + MACHINES[machine] + \
        ['--harddrive', os.path.join(d, 'hd'), '--auto', r'C:\ALONE.PRG', '--natfeats', 'on', '--conout', '2',
         '--sound', 'off', '--fast-forward', 'on', '--cpu-exact', 'off', '--confirm-quit', 'off', '--statusbar', 'off',
         # (a 68000 as it is: a word at an odd address is a crash, which Hatari's fast CPU lets pass)
         '--compatible', 'on' if MACHINES[machine][1] in ('st', 'ste', 'megast', 'megaste') else 'off',
         '--bios-intercept', 'on', '--screenshot-dir', os.path.join(d, 'shots'), '--screenshot-format', 'png',
         '--log-file', os.path.join(d, 'hatari.log')]
    if os.environ.get('AXL_TOS_PARSE'):         # (a debugger's script, Hatari's --parse, as run.py's)
        cmd += ['--parse', os.environ['AXL_TOS_PARSE']]
    con = os.path.join(d, 'conout.txt')
    note, t0 = '', time.time()
    with open(con, 'wb') as log:
        p = subprocess.Popen(cmd, cwd=d, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                             env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', **home(os.path.join(d, 'home'))))
        while p.poll() is None:
            time.sleep(0.2)
            with open(con, 'rb') as f:
                panic = b'Panic: ' in f.read()
            if panic or time.time() - t0 > seconds:
                time.sleep(0.5)             # (its registers told)
                p.kill()
                p.wait()
                note = 'panic' if panic else 'not ended in %d s' % seconds
    if note == 'panic':
        note = ' '.join(dict.fromkeys(l.strip() for l in read(con).splitlines() if re.match(r'\s*(Panic|addr=|text=)', l)))
    out = os.path.join(drive, 'OUT')
    code = read(os.path.join(out, 'RESULT.TXT')).strip()
    said, err = read(os.path.join(out, 'OUT.TXT')), read(os.path.join(out, 'ERR.TXT'))
    return (int(code) if code else None), said if split else said + err, err if split else '', note
