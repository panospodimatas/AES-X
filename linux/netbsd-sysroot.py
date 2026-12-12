# netbsd-sysroot.py - NetBSD's sysroots for linux\cross.py (A8 L8), as AESBuilder's are made for Linux and FreeBSD
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   py -I linux\netbsd-sysroot.py [NAME ...]        (NAME: netbsd-x64, netbsd-x32, netbsd-arm64, netbsd-arm32,
#                                                    netbsd-riscv64, netbsd-riscv32; none: all)
#
# NetBSD 11.1's own sets -- base (the libraries), comp (the headers, crt files, libgcc, libstdc++), xbase and xcomp
# (X: libX11, libXext, freetype, fontconfig, pixman, their headers) -- from cdn.netbsd.org, each checked against the
# SHA512 file of its folder; and pkgsrc's binary packages for what NetBSD's X lacks, cairo and fribidi and what they
# need (pkg_summary's DEPENDS), each checked against pkg_summary's FILE_SIZE (pkgsrc publishes no checksums; HTTPS).
# Downloads kept in AXL_SYSROOTS\dl\netbsd\ARCH (fetched once); unpacked into AXL_SYSROOTS\NAME (default
# D:\claudelocal\sysroots): the sets' lib, usr\lib, usr\include, usr\X11R7\lib and include; the packages' lib and include
# under usr\pkg.  The archives are untrusted data: tarfile's "data" filter keeps every path inside the folder;
# symbolic links (Windows makes them only with a privilege) become copies of what they point to, inside the sysroot.
import bz2, hashlib, io, os, posixpath, re, shutil, sys, tarfile, urllib.request

SYSROOTS = os.environ.get('AXL_SYSROOTS', r'D:\claudelocal\sysroots')
CDN = 'https://cdn.netbsd.org/pub'
RELEASE = '11.1'
TARGETS = {     # NAME: its sets' folder, their extension, pkgsrc's CPU
    'netbsd-x64': ('amd64', '.tar.xz', 'x86_64'),
    'netbsd-x32': ('i386', '.tgz', 'i386'),
    'netbsd-arm64': ('evbarm-aarch64', '.tar.xz', 'aarch64'),
    'netbsd-arm32': ('evbarm-earmv7hf', '.tgz', 'earmv7hf'),
    'netbsd-riscv64': ('riscv-riscv64', '.tgz', 'riscv64'),     # (pkgsrc's 11.1 is its 11.0_2026Q2: a redirect)
    # riscv32: pkgsrc has no packages for it -- cairo and fribidi are cross-built into usr\pkg (linux\cairo-cross.py)
    'netbsd-riscv32': ('riscv-riscv32', '.tgz', None),
}
SETS = ('base', 'comp', 'xbase', 'xcomp')
PACKAGES = ('cairo', 'fribidi')
KEEP = ('lib/', 'usr/lib/', 'usr/include/', 'usr/X11R7/lib/', 'usr/X11R7/include/')     # (of the sets)
PKGKEEP = ('lib/', 'include/')                                                          # (of a package, its /usr/pkg)


def die(msg):
    print('netbsd-sysroot: ' + msg, flush=True)
    sys.exit(1)


def fetch(url, to, size=None, sha512=None):
    """URL into the file TO, once (a file there of the right size and checksum is kept); checked"""
    def good():
        if not os.path.exists(to) or (size is not None and os.path.getsize(to) != size):
            return False
        return sha512 is None or hashlib.sha512(open(to, 'rb').read()).hexdigest() == sha512
    if not good():
        os.makedirs(os.path.dirname(to), exist_ok=True)
        with urllib.request.urlopen(url) as r, open(to + '.part', 'wb') as f:
            shutil.copyfileobj(r, f)
        os.replace(to + '.part', to)
        if not good():
            die('%s: not the size or checksum its catalog gives' % url)
    return to


def summary(arch, dl):
    """pkgsrc's pkg_summary for ARCH: {base name: {key: [values]}}"""
    path = fetch('%s/pkgsrc/packages/NetBSD/%s/%s/All/pkg_summary.bz2' % (CDN, arch, RELEASE),
                 os.path.join(dl, 'pkg_summary.bz2'))
    recs, cur = {}, {}
    for line in bz2.open(path, 'rt', encoding='utf-8', errors='replace'):
        line = line.rstrip('\n')
        if not line:
            if 'PKGNAME' in cur:
                recs[cur['PKGNAME'][0].rsplit('-', 1)[0]] = cur
            cur = {}
            continue
        k, _, v = line.partition('=')
        cur.setdefault(k, []).append(v)
    return recs


def closure(recs, want):
    """the packages WANT and every one they depend on (a DEPENDS pattern's name)"""
    seen, todo = {}, list(want)
    while todo:
        n = todo.pop()
        if n in seen:
            continue
        if n not in recs:
            die('pkgsrc has no %s' % n)
        seen[n] = recs[n]
        for d in recs[n].get('DEPENDS', []):
            m = re.match(r'([A-Za-z0-9_.+]+(?:-[A-Za-z_][A-Za-z0-9_.+]*)*)', d.replace('{', '').split(',')[0])
            todo.append(m.group(1).rstrip('-'))
    return seen


class Unpacker:
    """members of tar archives into ROOT (under PREFIX), only those under KEEP; links made copies at the end"""
    def __init__(self, root):
        self.root, self.links, self.files = root, {}, 0

    def add(self, path, keep, prefix=''):
        with tarfile.open(path, 'r:*') as t:
            for m in t:
                name = posixpath.normpath(m.name.lstrip('./')) if m.name not in ('.', './') else ''
                if not name or name.startswith('+') or not name.startswith(keep) and name + '/' not in keep:
                    continue
                dest = posixpath.join(prefix, name)
                if m.issym() or m.islnk():
                    target = m.linkname
                    if m.islnk():               # (a hard link names a member of the archive)
                        target = '/' + posixpath.join(prefix, posixpath.normpath(target.lstrip('./')))
                    self.links[dest] = target
                    continue
                if m.isdir():
                    os.makedirs(os.path.join(self.root, *dest.split('/')), exist_ok=True)
                    continue
                if not m.isfile():
                    continue
                m = m.replace(name=dest, deep=False)
                t.extract(m, self.root, filter='data')
                self.files += 1

    def finish(self):
        """each link a copy of what it points to (an absolute target taken inside the sysroot; links to links)"""
        done, left = 0, dict(self.links)
        for _ in range(8):
            for dest, target in list(left.items()):
                t = target if target.startswith('/') else posixpath.join(posixpath.dirname('/' + dest), target)
                src = os.path.join(self.root, *posixpath.normpath(t).lstrip('/').split('/'))
                if not os.path.exists(src):
                    continue
                out = os.path.join(self.root, *dest.split('/'))
                os.makedirs(os.path.dirname(out), exist_ok=True)
                if os.path.isdir(src):
                    shutil.copytree(src, out, dirs_exist_ok=True)
                else:
                    shutil.copyfile(src, out)
                del left[dest]
                done += 1
        return done, len(left)


def make(name):
    sets, ext, arch = TARGETS[name]
    dl = os.path.join(SYSROOTS, 'dl', 'netbsd', arch or sets)
    base = '%s/NetBSD/NetBSD-%s/%s/binary/sets' % (CDN, RELEASE, sets)
    sums = open(fetch(base + '/SHA512', os.path.join(dl, 'SHA512')), encoding='ascii').read()
    root = os.path.join(SYSROOTS, name)
    shutil.rmtree(root, ignore_errors=True)
    u = Unpacker(root)
    got = 0
    for s in SETS:
        f = s + ext
        m = re.search(r'SHA512 \(%s\) = ([0-9a-f]{128})' % re.escape(f), sums)
        if not m:
            die('%s: no checksum for %s' % (base, f))
        path = fetch('%s/%s' % (base, f), os.path.join(dl, f), sha512=m.group(1))
        got += os.path.getsize(path)
        u.add(path, KEEP)
    pkgs = closure(summary(arch, dl), PACKAGES) if arch else {}
    for n, r in sorted(pkgs.items()):
        f = r['FILE_NAME'][0]
        path = fetch('%s/pkgsrc/packages/NetBSD/%s/%s/All/%s' % (CDN, arch, RELEASE, f), os.path.join(dl, f),
                     size=int(r['FILE_SIZE'][0]))
        got += os.path.getsize(path)
        u.add(path, PKGKEEP, 'usr/pkg')
    links, missing = u.finish()
    print('netbsd-sysroot: %s: %s (%d files, %d links copied, %d without a target; sets %s, packages %s; %.1f MB '
          'downloaded or kept)' % (name, root, u.files, links, missing, '+'.join(SETS), ' '.join(sorted(pkgs)),
                                   got / 1e6), flush=True)


def main(argv):
    names = argv or list(TARGETS)
    for n in names:
        if n not in TARGETS:
            die('no target %s (%s)' % (n, ', '.join(TARGETS)))
    for n in names:
        make(n)


if __name__ == '__main__':
    main(sys.argv[1:])
