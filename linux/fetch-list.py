# fetch-list.py - the RISC-V sysroots' packages (A12): a list's files fetched and checked, as AESBuilder's B9c's were
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\fetch-list.py LIST.tsv SET[,SET...] DEST
#
# LIST.tsv: AESBuilder's tools\sysroots.tsv columns (set, package, version, cpu, bytes, url); the rows of the SETs
# fetched into DEST (once: a file there of the right size and checksum is kept).  Each checked against its size and
# the checksum its repository's signed index gives: Debian's Packages.xz SHA256 (the release's, its updates' and the
# security archive's), FreeBSD's packagesite.yaml "sum" (the URL's repository folder; pkg's "2$": BLAKE2b-512 in pkg's
# own base32, checksum.c's).
import hashlib, io, json, lzma, os, re, shutil, sys, tarfile, urllib.request

try:
    from compression import zstd    # (3.14: packagesite.pkg may be zstd's)
except ImportError:
    zstd = None


def die(msg):
    print('fetch-list: ' + msg, flush=True)
    sys.exit(1)


def get(url):
    with urllib.request.urlopen(url) as r:
        return r.read()


INDEX = {}


def debian_sums(url, cpu):
    """{pool path: sha256} of the archive URL is in (deb.debian.org's trixie + trixie-updates, security's)"""
    if 'security.debian.org' in url:
        idx = ['https://security.debian.org/debian-security/dists/trixie-security/main/binary-%s/Packages.xz']
        top = 'https://security.debian.org/debian-security/'
    else:
        idx = ['https://deb.debian.org/debian/dists/trixie/main/binary-%s/Packages.xz',
               'https://deb.debian.org/debian/dists/trixie-updates/main/binary-%s/Packages.xz']
        top = 'https://deb.debian.org/debian/'
    sums = {}
    for i in idx:
        for c in (cpu, 'all') if cpu != 'all' else ('riscv64',):
            key = i % c
            if key not in INDEX:
                INDEX[key] = lzma.decompress(get(key)).decode('utf-8', 'replace')
            for st in INDEX[key].split('\n\n'):
                f = re.search(r'^Filename: (.+)$', st, re.M)
                s = re.search(r'^SHA256: ([0-9a-f]{64})$', st, re.M)
                if f and s:
                    sums[top + f.group(1)] = s.group(1)
    return sums


B32 = 'ybndrfg8ejkmcpqxot1uwisza345h769'


def pkg_b32(data):
    """pkg's base32 (libpkg checksum.c's pkg_checksum_encode_base32: 5 bits at a time, the low ones first)"""
    out, remain = [], -1
    for i, c in enumerate(data):
        m = i % 5
        if m == 0:
            out.append(B32[c & 31]); remain = c >> 5
        elif m == 1:
            x = remain | c << 3; out += [B32[x & 31], B32[x >> 5 & 31]]; remain = x >> 10
        elif m == 2:
            x = remain | c << 1; out.append(B32[x & 31]); remain = x >> 5
        elif m == 3:
            x = remain | c << 4; out += [B32[x & 31], B32[x >> 5 & 31]]; remain = x >> 10 & 3
        else:
            x = remain | c << 2; out += [B32[x & 31], B32[x >> 5 & 31]]; remain = -1
    if remain >= 0:
        out.append(B32[remain])
    return ''.join(out)


def freebsd_sums(url):
    """{url: "2$..."} of the pkg repository URL is in (its packagesite.yaml, one JSON object a line); the URL a
    package's plain name or its Hashed/ one (NAME-VERSION~HASH.pkg)"""
    repo = url[:url.index('/base_release_') + len('/base_release_') + 2].rstrip('/') + '/'
    if repo not in INDEX:
        data = get(repo + 'packagesite.pkg')
        if data[:4] == b'\x28\xb5\x2f\xfd':
            if not zstd:
                die('packagesite.pkg is zstd: Python 3.14 or later')
            data = zstd.decompress(data)
        with tarfile.open(fileobj=io.BytesIO(data)) as t:
            INDEX[repo] = t.extractfile('packagesite.yaml').read().decode('utf-8', 'replace')
    sums = {}
    for line in INDEX[repo].splitlines():
        if line.strip():
            o = json.loads(line)
            sums['%s-%s' % (o['name'], o['version'])] = o['sum']
    name = re.sub(r'~[^/]*\.pkg$', '.pkg', url.rsplit('/', 1)[1])[:-len('.pkg')]
    return {url: sums[name]} if name in sums else {}


def main(argv):
    if len(argv) != 3:
        die('usage: fetch-list.py LIST.tsv SET[,SET...] DEST')
    lst, sets, dest = argv[0], argv[1].split(','), argv[2]
    rows = [l.rstrip('\n').split('\t') for l in open(lst, encoding='utf-8') if l.strip()][1:]
    rows = [r for r in rows if r[0] in sets]
    if not rows:
        die('no rows of %s in %s' % (','.join(sets), lst))
    os.makedirs(dest, exist_ok=True)
    total = 0
    for s, pkg, ver, cpu, size, url in rows:
        sums = freebsd_sums(url) if 'pkg.freebsd.org' in url else debian_sums(url, cpu)
        sha = sums.get(url)
        if not sha:
            die('%s: not in its repository\'s index' % url)
        to = os.path.join(dest, url.rsplit('/', 1)[1])
        def good():
            if not os.path.exists(to) or os.path.getsize(to) != int(size):
                return False
            data = open(to, 'rb').read()
            if sha.startswith('2$'):
                return pkg_b32(hashlib.blake2b(data).digest()) == sha[2:]
            return hashlib.sha256(data).hexdigest() == sha
        if not good():
            with urllib.request.urlopen(url) as r, open(to + '.part', 'wb') as f:
                shutil.copyfileobj(r, f)
            os.replace(to + '.part', to)
            if not good():
                die('%s: not the size or checksum its index gives' % url)
        total += int(size)
    print('fetch-list: %d files of %s into %s (%.1f MB), size and checksum checked' % (len(rows), ','.join(sets), dest,
                                                                                   total / 1e6), flush=True)


if __name__ == '__main__':
    main(sys.argv[1:])
