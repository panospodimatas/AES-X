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
        f.write(''.join('env %s\n' % e for e in env) + ('split\n' if split else '') + 'run %s %s\n' % (prog, args))
    cfg = os.path.join(d, 'hatari.cfg')
    open(cfg, 'w').close()
    cmd = [HATARI, '-c', cfg, '--tos', os.path.join(TOS, 'tt', 'etos512us.img')] + MACHINES[machine] + \
        ['--harddrive', os.path.join(d, 'hd'), '--auto', r'C:\ALONE.PRG', '--natfeats', 'on', '--conout', '2',
         '--sound', 'off', '--fast-forward', 'on', '--cpu-exact', 'off', '--compatible', 'off', '--confirm-quit', 'off', '--statusbar', 'off',
         '--bios-intercept', 'on', '--screenshot-dir', os.path.join(d, 'shots'), '--screenshot-format', 'png',
         '--log-file', os.path.join(d, 'hatari.log')]
    con = os.path.join(d, 'conout.txt')
    note, t0 = '', time.time()
    with open(con, 'wb') as log:
        p = subprocess.Popen(cmd, cwd=d, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                             env=dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy'))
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
    return (int(code) if code else None), read(os.path.join(out, 'OUT.TXT')), read(os.path.join(out, 'ERR.TXT')), note
