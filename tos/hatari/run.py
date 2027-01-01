# run.py - AES-X A12: programs run on an Atari TT in Hatari -- EmuTOS 1.4, FreeMiNT 1.19 and XaAES -- by a script
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I tos\hatari\run.py SCRIPT OUTDIR [FILE ...]
#
# SCRIPT is D:\AUTORUN.TXT's lines (tos\hatari\autorun.c: env, run, start, sleep, shot, wait); the FILEs go on D: beside
# AUTORUN.PRG.  After it D:\OUT\ is in OUTDIR -- each program's output N.TXT, RESULT.TXT -- and the screens, NAME.png
# (Hatari's own screenshots, BMPs: autorun's and tos\inject_tos.c's XBIOS Scrdmp, --bios-intercept; a line of
# SHOTS.TXT names each, "NAME X Y W H" a part of it -- a window's).
# The machine (AESBuilder's, 2026-12-12): AXL_TOS (default D:\claudelocal\tos) has Hatari 2.6.0 for Windows, EmuTOS 1.4
# (tt\etos512us.img) and FreeMiNT with XaAES unpacked (c\).  This script's own copy is in AXL_CROSS's tos-m68k\tt:
# c\ as it is but xaaes.cnf's one line more (run u:\d\autorun.prg) and one less (focus = shell: XaAES's first focus
# the desktop's until a menu is opened, every program's menu bar refused meanwhile -- swap_menu's boot_focus), made
# once (again when its xaaes.cnf has not that line so), and disk.img (SCSI 0: C: 256 MB of
# c\, D: 128 MB, the program drive, made again for each run by tos-disk.py).  SCSI, not ACSI: EmuTOS's ACSI driver
# takes XHDI's sector count as a signed word (bios\acsi.c's acsi_rw, to 1.4 and its master of 2026-12), and a transfer
# of 32768 sectors or more -- 16 MB, one read of a program's text and data by FreeMiNT's loader -- is done as nothing,
# without an error (a program of more than 16 MB, a native GCC's cc1, crashed at its start); its TT SCSI's is unsigned.
# The TT is the user's: a 68030 and 68882, its FPU Hatari's Softfloat (its host FPU's way rounds a negative number
# toward the wrong infinity: floor(-2.5) -2), 10 MB ST-RAM, 512 MB TT-RAM, VGA; Hatari without a window (SDL's dummy
# driver; AXL_TOS_VIDEO another), fast-forwarding (AXL_TOS_FAST=off: the TT's own speed, a program's timers as they
# are), its config its own (tt\hatari.cfg, empty: the user's never read); NatFeats on (autorun's NF_SHUTDOWN ends it).
# AXL_TOS_MACHINE=st: a plain ST instead -- a 68000, 4 MB (AXL_TOS_MB more), 640x400 in 2 colours, the image on ACSI --
# with FreeMiNT's build for it (mint000.prg), whose folder AXL_MINT000 names: FreeMiNT's own archive "000-st_ste"
# unpacked, copied as the TT's is, but no TosWin2 and no TeraDesk started, for its memory.
# (views' and canvas's windows are higher than its 400 lines.)  AXL_MINT_SLIM=1: without its drivers for a network, NFS, ext2, Minix and sound,
# a 4 MB ST's memory theirs otherwise.
import importlib.util
import os
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
TOS = os.environ.get('AXL_TOS', r'D:\claudelocal\tos')
CTOP = os.environ.get('AXL_CROSS', r'D:\claudelocal\aesxcl-sdk')
TT = os.path.join(CTOP, 'tos-m68k', 'tt')
HATARI = os.path.join(TOS, 'hatari-2.6.0_windows64', 'hatari.exe')
AUTORUN = os.path.join(CTOP, 'tos-m68k', 'out', 'AUTORUN.PRG')
ST = os.environ.get('AXL_TOS_MACHINE') == 'st'
SLIM = os.environ.get('AXL_MINT_SLIM') == '1'
MINT = os.environ.get('AXL_MINT000', r'D:\Emulators\AtariST\Emutos\1.2.1\freemint-latest-000-st_ste') if ST else os.path.join(TOS, 'c')
RUNLINE = r'run u:\d\autorun.prg'
NOFOCUS = b'# focus = shell    (AES-X, tos\\hatari\\run.py: no first focus, the programs\' menu bars shown)'
TIMEOUT = int(os.environ.get('AXL_TOS_TIMEOUT', '900'))


def die(msg):
    print('run: ' + msg, flush=True)
    sys.exit(1)


def disk():
    spec = importlib.util.spec_from_file_location('tosdisk', os.path.join(HERE, 'tos-disk.py'))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


def machine(td, tt=TT):
    """TT (tos-m68k\\tt): C:'s folder with the run line and the scrap's folder, the image, EmuTOS -- once"""
    img = os.path.join(tt, 'disk.img')
    c = os.path.join(tt, 'c')
    ver = next(n for n in os.listdir(os.path.join(MINT, 'mint')) if n.startswith('1-'))
    cnf = os.path.join(c, 'mint', ver, 'xaaes', 'xaaes.cnf')
    if os.path.exists(img) and os.path.exists(cnf) and td.drive_part(img, 'D')[1] >= 128 * 2048:
        with open(cnf, 'rb') as f:
            if NOFOCUS in f.read():
                return img
    shutil.rmtree(tt, ignore_errors=True)
    shutil.copytree(MINT, c)
    with open(cnf, 'rb') as f:
        text = f.read()
    nl = b'\r\n' if b'\r\n' in text else b'\n'
    lines = text.split(nl)
    for i, l in enumerate(lines):
        if l.split(b'#')[0].replace(b' ', b'').replace(b'\t', b'') == b'focus=shell':
            lines[i] = NOFOCUS
        elif ST and re.match(rb'(run|shell\s*=)\s*u:', l):
            lines[i] = b'# ' + l
    text = nl.join(lines)
    if ST and NOFOCUS not in text:
        text += nl + NOFOCUS + nl           # (its xaaes.cnf has no such line)
    if NOFOCUS not in text:
        die('xaaes.cnf: no "focus = shell" line')
    if RUNLINE.encode() not in text:
        text = text.rstrip() + nl + nl + b'# AES-X (tos\\hatari\\run.py): its programs, by D:\\AUTORUN.TXT' + nl + \
            RUNLINE.encode() + nl
    with open(cnf, 'wb') as f:
        f.write(text)
    if ST:
        cfg = os.path.join(c, 'mint', ver, 'mint.cnf')
        with open(cfg, 'ab') as f:
            f.write(b'\r\nFS_VFAT=C,D\r\n')
        for n in os.listdir(os.path.join(c, 'mint', ver)) if SLIM else ():
            if n.endswith(('.xix', '.xif', '.xfs', '.xfx', '.xdd')) and n != 'xconout2.xdd':
                os.remove(os.path.join(c, 'mint', ver, n))
        for n in ('st', 'ste', 'megast', 'megaste', 'usb') if SLIM else ():
            shutil.rmtree(os.path.join(c, 'mint', ver, n), ignore_errors=True)
    os.makedirs(os.path.join(c, 'clipbrd'), exist_ok=True)     # (xaaes.cnf's clipboard, scrp_read's)
    shutil.copyfile(os.path.join(TOS, 'tt', 'etos512us.img'), os.path.join(tt, 'etos512us.img'))
    open(os.path.join(tt, 'hatari.cfg'), 'w').close()
    d = os.path.join(tt, 'd')
    os.makedirs(d, exist_ok=True)
    td.make(img, ['C=256:' + c, 'D=128:' + d])
    return img


def png(bmp, out, crop=None):
    """Hatari's BMP (8, 24 or 32 bits a pixel) as a PNG, CROP (x, y, w, h) of it or all"""
    with open(bmp, 'rb') as f:
        b = f.read()
    off = struct.unpack_from('<I', b, 10)[0]
    w, h = struct.unpack_from('<ii', b, 18)
    bpp = struct.unpack_from('<H', b, 28)[0]
    hsz = struct.unpack_from('<I', b, 14)[0]
    up = h > 0
    h = abs(h)
    row = (w * bpp // 8 + 3) & ~3
    pal = [b[14 + hsz + 4 * i:14 + hsz + 4 * i + 3][::-1] for i in range(256)] if bpp == 8 else None
    x0, y0, cw, ch = crop or (0, 0, w, h)
    x0, y0 = max(0, x0), max(0, y0)
    cw, ch = max(1, min(cw, w - x0)), max(1, min(ch, h - y0))
    raw = bytearray()
    for y in range(y0, y0 + ch):
        at = off + (h - 1 - y if up else y) * row
        raw.append(0)
        if bpp == 8:
            for v in b[at + x0:at + x0 + cw]:
                raw += pal[v]
        else:
            n = bpp // 8
            for x in range(x0, x0 + cw):
                p = at + x * n
                raw += bytes((b[p + 2], b[p + 1], b[p]))

    def chunk(t, data):
        c = struct.pack('>I', len(data)) + t + data
        return c + struct.pack('>I', zlib.crc32(t + data) & 0xFFFFFFFF)
    with open(out, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', cw, ch, 8, 2, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(bytes(raw), 6)) + chunk(b'IEND', b''))


def run(script, outdir, files, tt=TT, timeout=None):
    """SCRIPT run on the machine in TT (one Hatari each TT: several at once), D:\\OUT\\ then in OUTDIR"""
    if not os.path.exists(HATARI):
        die('no %s (AXL_TOS)' % HATARI)
    if not os.path.exists(AUTORUN):
        die('no %s (py -I tos\\build.py)' % AUTORUN)
    td = disk()
    if ST:
        tt += '-st' + ('-slim' if SLIM else '')
    img = machine(td, tt)
    d = os.path.join(tt, 'd')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(os.path.join(d, 'OUT'))
    shutil.copyfile(AUTORUN, os.path.join(d, 'AUTORUN.PRG'))
    shutil.copyfile(script, os.path.join(d, 'AUTORUN.TXT'))
    for p in files:
        if os.path.isdir(p):
            shutil.copytree(p, os.path.join(d, os.path.basename(p)))
        else:
            shutil.copyfile(p, os.path.join(d, os.path.basename(p)))
    td.put(img, 'D', d)
    env = dict(os.environ, SDL_VIDEODRIVER=os.environ.get('AXL_TOS_VIDEO', 'dummy'), SDL_AUDIODRIVER='dummy')
    shots = os.path.join(tt, 'shots')
    shutil.rmtree(shots, ignore_errors=True)
    os.makedirs(shots)
    cmd = [HATARI, '-c', os.path.join(tt, 'hatari.cfg'), '--machine', 'tt', '--tos', os.path.join(tt, 'etos512us.img'),
           '--cpulevel', '3', '--fpu', '68882', '--fpu-softfloat', 'on', '--memsize', '10', '--ttram', '512', '--addr24', 'off',
           '--scsi', '0=' + img, '--natfeats', 'on', '--conout', '2', '--monitor', 'vga', '--sound', 'off',
           '--fast-forward', os.environ.get('AXL_TOS_FAST', 'on'), '--confirm-quit', 'off', '--statusbar', 'off', '--bios-intercept', 'on',
           '--screenshot-dir', shots, '--screenshot-format', 'bmp',
           '--log-file', os.path.join(tt, 'hatari.log')]
    if ST:
        cmd[cmd.index('--machine'):cmd.index('--natfeats')] = ['--machine', 'st', '--tos', os.path.join(tt, 'etos512us.img'), '--memsize',
                                                               os.environ.get('AXL_TOS_MB', '4'), '--acsi', '0=' + img]
        cmd[cmd.index('vga')] = 'mono'
    if os.environ.get('AXL_TOS_PARSE'):         # (a debugger's script, Hatari's --parse: breakpoints, for a crash)
        cmd += ['--parse', os.environ['AXL_TOS_PARSE']]
    t0 = time.time()
    with open(os.path.join(tt, 'conout.txt'), 'wb') as log:
        p = subprocess.Popen(cmd, cwd=tt, env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            p.wait(timeout or TIMEOUT)
        except subprocess.TimeoutExpired:
            p.kill()
            p.wait()
            print('run: Hatari did not end in %d s (killed)' % (timeout or TIMEOUT), flush=True)
    print('run: Hatari ran %.0f s' % (time.time() - t0), flush=True)
    shutil.rmtree(outdir, ignore_errors=True)
    os.makedirs(outdir)
    got = 0
    r = td.Reader(img, 'D')
    _, cur = r.find('OUT')
    for name, isdir, cluster, size in r.listdir(cur):
        if isdir:
            continue
        dst = os.path.join(outdir, name)
        with open(dst, 'wb') as f:
            f.write(r.chain(cluster)[:size])
        got += 1
    names = []
    if os.path.exists(os.path.join(outdir, 'SHOTS.TXT')):
        with open(os.path.join(outdir, 'SHOTS.TXT')) as f:
            names = [n.split() for n in f if n.strip()]
    for line, grab in zip(names, sorted(g for g in os.listdir(shots) if g.lower().endswith('.bmp'))):
        name = line[0] if line[0].lower().endswith('.png') else line[0] + '.png'
        crop = [int(v) for v in line[1:5]] if len(line) >= 5 else None
        png(os.path.join(shots, grab), os.path.join(outdir, name), crop)
        got += 1
    shutil.copyfile(os.path.join(tt, 'conout.txt'), os.path.join(outdir, 'conout.txt'))
    print('run: %d files in %s' % (got, outdir), flush=True)


if __name__ == '__main__':
    if len(sys.argv) < 3:
        die('py -I tos\\hatari\\run.py SCRIPT OUTDIR [FILE ...]')
    run(sys.argv[1], sys.argv[2], sys.argv[3:])
