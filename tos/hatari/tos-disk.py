# tos-disk.py - AES-X A12: the Atari's hard disk image for Hatari (AESBuilder's tools\tos-disk.py of 2026-12-12,
# handed to AES-X with the TOS target; tos\hatari\run.py makes and reads its D: with it)
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
"""A hard disk image for an Atari (EmuTOS, FreeMiNT) in Hatari: an MBR with FAT16 partitions, each built whole from a
host folder, with VFAT long names (FreeMiNT reads them on the drives mint.cnf's FS_VFAT names; TOS sees the 8.3 alias).
  py tools/tos-disk.py make IMG C=SIZE_MB:FOLDER [D=SIZE_MB:FOLDER ...]   the image, a partition per drive, in order
  py tools/tos-disk.py put IMG DRIVE FOLDER                              rebuild one partition from a folder (its size kept)
  py tools/tos-disk.py ls IMG DRIVE [PATH]                               list a folder of a partition
  py tools/tos-disk.py get IMG DRIVE PATH OUT                            copy a file out
Hatari's GEMDOS drive (a host folder) does not work under MiNT, which replaces GEMDOS: hence an image.
Drives are lettered from C in partition order, as EmuTOS and FreeMiNT give them.  (2026-12-12, the TOS target)"""
import os, struct, sys

SECTOR = 512
ROOT_ENTRIES = 512


def geometry(sectors):
    """FAT16's sectors per cluster for a partition: clusters 4085..65524."""
    for spc in (1, 2, 4, 8, 16, 32, 64):
        fat = (sectors // spc * 2 + SECTOR - 1) // SECTOR + 1
        data = sectors - 1 - 2 * fat - ROOT_ENTRIES * 32 // SECTOR
        n = data // spc
        if 4085 <= n <= 65524:
            return spc, fat, n
    raise SystemExit(f'a FAT16 partition of {sectors} sectors is out of range (2..2047 MB)')


def short_name(name, used):
    """The 8.3 alias of a host name, and whether the name needs long-name entries."""
    def clean(s):
        return ''.join(c if c.isalnum() or c in "$%'-_@~`!(){}^#&" else '_' for c in s.upper() if c not in ' .')
    base, ext = (name.rsplit('.', 1) if '.' in name[1:] else (name, ''))
    b, e = clean(base), clean(ext)[:3]
    fits = name.upper() == (b + ('.' + e if e else '')) and len(b) <= 8 and b and name == name.upper()
    plain = name.upper() == (b + ('.' + e if e else '')) and len(b) <= 8 and b
    if plain and (b, e) not in used:
        used.add((b, e))
        return b.ljust(8) + e.ljust(3), not fits and name != name.lower()
    for i in range(1, 1000000):
        tail = f'~{i}'
        s = (b[:8 - len(tail)] + tail, e)
        if s not in used:
            used.add(s)
            return s[0].ljust(8) + e.ljust(3), True
    raise SystemExit(f'too many names like {name}')


def lfn_entries(name, sn):
    s = 0
    for c in sn.encode('ascii'):
        s = (((s & 1) << 7) + (s >> 1) + c) & 0xFF
    u = name.encode('utf-16-le') + b'\0\0'
    u += b'\xff' * ((-len(u)) % 26)
    parts = [u[i:i + 26] for i in range(0, len(u), 26)]
    out = []
    for i, p in enumerate(parts):
        seq = (i + 1) | (0x40 if i == len(parts) - 1 else 0)
        out.append(bytes([seq]) + p[:10] + b'\x0f\x00' + bytes([s]) + p[10:22] + b'\0\0' + p[22:26])
    return list(reversed(out))


def dos_time(t):
    import time
    tm = time.localtime(t)
    y = max(tm.tm_year, 1980)
    return ((tm.tm_hour << 11) | (tm.tm_min << 5) | (tm.tm_sec // 2),
            ((y - 1980) << 9) | (tm.tm_mon << 5) | tm.tm_mday)


def entry(sn, attr, cluster, size, mtime):
    t, d = dos_time(mtime)
    return struct.pack('<11sBBBHHHHHHHL', sn.encode('ascii'), attr, 0, 0, t, d, d, 0, t, d, cluster, size)


def build(sectors, folder, label='DISK'):
    """The whole partition's bytes, from a host folder (None: empty)."""
    spc, fatsec, nclusters = geometry(sectors)
    csize = spc * SECTOR
    fat = [0xFFF8, 0xFFFF]
    data = bytearray()

    def alloc(blob):
        n = max(1, (len(blob) + csize - 1) // csize)
        first = len(fat)
        if first + n - 2 > nclusters:
            raise SystemExit(f'{folder} does not fit in {sectors * SECTOR // 1048576} MB')
        fat.extend(range(first + 1, first + n))
        fat.append(0xFFFF)
        data.extend(blob.ljust(n * csize, b'\0'))
        return first

    def directory(path, parent, is_root):
        names = sorted(os.listdir(path), key=str.lower) if path else []
        used, ents, subs = set(), [], []
        if not is_root:
            ents.append(None)                               # '.' and '..': filled in below
            ents.append(None)
        else:
            ents.append([struct.pack('<11sB', label.upper()[:11].ljust(11).encode('ascii'), 0x08).ljust(32, b'\0')])
        for n in names:
            p = os.path.join(path, n)
            sn, long_ = short_name(n, used)
            st = os.stat(p)
            if os.path.isdir(p):
                subs.append((len(ents), p, sn, long_, n, st.st_mtime))
                ents.append(None)
            else:
                with open(p, 'rb') as f:
                    blob = f.read()
                c = alloc(blob) if blob else 0
                ents.append((lfn_entries(n, sn) if long_ else []) + [entry(sn, 0x20, c, len(blob), st.st_mtime)])
        return ents, subs

    def write_dir(path, parent):
        ents, subs = directory(path, parent, False)
        nent = sum(1 if e is None else len(e) for e in ents)
        nbytes = max(nent * 32, 1)
        first = alloc(b'\0' * nbytes)                   # reserve, fill once the children have clusters
        ents[0] = [entry('.'.ljust(11), 0x10, first, 0, 0)]
        ents[1] = [entry('..'.ljust(11), 0x10, parent, 0, 0)]
        for i, p, sn, long_, n, mt in subs:
            c = write_dir(p, first)
            ents[i] = (lfn_entries(n, sn) if long_ else []) + [entry(sn, 0x10, c, 0, mt)]
        blob = b''.join(b''.join(e) for e in ents)
        off = (first - 2) * csize
        k = first
        pos = 0
        while True:
            data[(k - 2) * csize:(k - 2) * csize + min(csize, len(blob) - pos)] = blob[pos:pos + csize]
            pos += csize
            if pos >= len(blob):
                break
            k = fat[k]
        return first

    ents, subs = directory(folder, 0, True)
    for i, p, sn, long_, n, mt in subs:
        c = write_dir(p, 0)
        ents[i] = (lfn_entries(n, sn) if long_ else []) + [entry(sn, 0x10, c, 0, mt)]
    root = b''.join(b''.join(e) for e in ents)
    if len(root) > ROOT_ENTRIES * 32:
        raise SystemExit(f'{folder}: too many names in the root ({len(root) // 32} entries, {ROOT_ENTRIES} at most)')

    boot = bytearray(SECTOR)
    boot[0:3] = b'\xeb\x3c\x90'
    boot[3:11] = b'AESBTOS '
    struct.pack_into('<HBHBHHBHHHLL', boot, 11, SECTOR, spc, 1, 2, ROOT_ENTRIES,
                     sectors if sectors < 65536 else 0, 0xF8, fatsec, 32, 64, 0, sectors if sectors >= 65536 else 0)
    struct.pack_into('<BBBL11s8s', boot, 36, 0x80, 0, 0x29, 0x41455342, label.upper()[:11].ljust(11).encode(),
                     b'FAT16   ')
    boot[510:512] = b'\x55\xaa'
    fatb = struct.pack(f'<{len(fat)}H', *fat).ljust(fatsec * SECTOR, b'\0')
    out = bytes(boot) + fatb + fatb + root.ljust(ROOT_ENTRIES * 32, b'\0') + bytes(data)
    return out.ljust(sectors * SECTOR, b'\0')


def parts(img):
    with open(img, 'rb') as f:
        mbr = f.read(SECTOR)
    if mbr[510:512] != b'\x55\xaa':
        raise SystemExit(f'{img}: no partition table')
    out = []
    for i in range(4):
        t, lba, n = mbr[446 + 16 * i + 4], *struct.unpack_from('<LL', mbr, 446 + 16 * i + 8)
        if t:
            out.append((lba, n))
    return out


def drive_part(img, drive):
    i = ord(drive.upper()[0]) - ord('C')
    p = parts(img)
    if not 0 <= i < len(p):
        raise SystemExit(f'{img}: no drive {drive}')
    return p[i]


def make(img, specs):
    lba, table = 2048, []
    for s in specs:
        d, rest = s.split('=', 1)
        mb, _, folder = rest.partition(':')
        n = int(mb) * 2048
        table.append((d, lba, n, folder or None))
        lba += n
    mbr = bytearray(SECTOR)
    for i, (d, l, n, _) in enumerate(table):
        struct.pack_into('<B3sB3sLL', mbr, 446 + 16 * i, 0, b'\xfe\xff\xff', 0x06, b'\xfe\xff\xff', l, n)
    mbr[440:444] = b'AESB'
    mbr[510:512] = b'\x55\xaa'
    with open(img, 'wb') as f:
        f.write(mbr.ljust(2048 * SECTOR, b'\0'))
        for d, l, n, folder in table:
            f.write(build(n, folder, 'DRIVE_' + d))
    print(f'{img}: ' + ', '.join(f'{d}: {n // 2048} MB' for d, _, n, _ in table))


def put(img, drive, folder):
    lba, n = drive_part(img, drive)
    blob = build(n, folder, 'DRIVE_' + drive[0].upper())
    with open(img, 'r+b') as f:
        f.seek(lba * SECTOR)
        f.write(blob)


class Reader:
    def __init__(self, img, drive):
        self.f = open(img, 'rb')
        self.lba, _ = drive_part(img, drive)
        b = self.read(0, 1)
        self.bps, self.spc, res, nfat, self.nroot = struct.unpack_from('<HBHBH', b, 11)
        self.fatsec = struct.unpack_from('<H', b, 22)[0]
        self.fat0 = res
        self.root0 = res + nfat * self.fatsec
        self.data0 = self.root0 + self.nroot * 32 // self.bps
        self.fat = struct.unpack(f'<{self.fatsec * self.bps // 2}H', self.read(self.fat0, self.fatsec))

    def read(self, sec, n):
        self.f.seek((self.lba + sec) * SECTOR)
        return self.f.read(n * SECTOR)

    def chain(self, c):
        out = b''
        while 2 <= c < 0xFFF8:
            out += self.read(self.data0 + (c - 2) * self.spc, self.spc)
            c = self.fat[c]
        return out

    def listdir(self, blob):
        out, lfn = [], {}
        for i in range(0, len(blob), 32):
            e = blob[i:i + 32]
            if e[0] == 0:
                break
            if e[0] == 0xE5:
                lfn = {}
                continue
            if e[11] == 0x0F:
                u = e[1:11] + e[14:26] + e[28:32]
                lfn[e[0] & 0x1F] = u
                continue
            sn = e[0:8].decode('latin-1').rstrip() + ('.' + e[8:11].decode('latin-1').rstrip() if e[8:11].strip() else '')
            name = sn
            if lfn:
                u = b''.join(lfn[k] for k in sorted(lfn))
                name = u.decode('utf-16-le', 'replace').split('\0')[0]
            lfn = {}
            if e[11] & 0x08 or sn in ('.', '..'):
                continue
            c, size = struct.unpack_from('<H', e, 26)[0], struct.unpack_from('<L', e, 28)[0]
            out.append((name, bool(e[11] & 0x10), c, size))
        return out

    def find(self, path):
        cur = self.read(self.root0, self.nroot * 32 // self.bps)
        hit = (None, True, 0, 0)
        for part in [p for p in path.replace('\\', '/').split('/') if p]:
            hit = next((x for x in self.listdir(cur) if x[0].lower() == part.lower()), None)
            if not hit:
                raise SystemExit(f'no {path}')
            if hit[1]:
                cur = self.chain(hit[2])
        return hit, cur


def main(a):
    if len(a) >= 3 and a[0] == 'make':
        make(a[1], a[2:])
    elif len(a) == 4 and a[0] == 'put':
        put(a[1], a[2], a[3])
    elif len(a) in (3, 4) and a[0] == 'ls':
        r = Reader(a[1], a[2])
        hit, cur = r.find(a[3] if len(a) == 4 else '')
        for n, d, c, s in r.listdir(cur):
            print(f'{n}/' if d else f'{n}  {s}')
    elif len(a) == 5 and a[0] == 'get':
        r = Reader(a[1], a[2])
        (n, d, c, s), _ = r.find(a[3])
        with open(a[4], 'wb') as f:
            f.write(r.chain(c)[:s])
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
