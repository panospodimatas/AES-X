#!/bin/sh
# debian-debs.sh - Debian 12's GUI libraries for a CPU the Debian VM is not (A8 L7: linux\cross.py -extra linux-arm64,
# linux-arm32), fetched into the VM
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   ssh debian-vm 'sh -s' < linux/debian-debs.sh            (all of ARCHS; or: sh -s arm64)
#
# The libraries libaesxcl.so links with and all they need (the closure ldd gives on x64, the C library's left to the
# sysroot), each the bookworm version packages.debian.org gives; fetched from deb.debian.org (security.debian.org for
# the security updates) into ~/axl-debs/ARCH and checked against the SHA256 its packages.debian.org page states.
# About 3.9 MB a CPU.  The headers are not wanted: their -dev packages are Multi-Arch: same, the same on every CPU,
# the VM's own (amd64) serve.  i386 wants none of this: the VM has its libraries (dpkg --add-architecture i386).
set -e
ARCHS=${*:-arm64 armhf}
PK="libbrotli1 libbsd0 libcairo2 libexpat1 libfontconfig1 libfreetype6 libfribidi0 libmd0 libpixman-1-0 libpng16-16
    libx11-6 libxau6 libxcb1 libxcb-render0 libxcb-shm0 libxdmcp6 libxext6 libxrender1 zlib1g"
for a in $ARCHS; do
  D=$HOME/axl-debs/$a; rm -rf "$D"; mkdir -p "$D"
  for p in $PK; do
    pg=$(curl -fs "https://packages.debian.org/bookworm/$a/$p/download")
    f=$(printf '%s' "$pg" | grep -o "${p}_[^\"<> ]*_$a\.deb" | head -1)
    dir=$(printf '%s' "$pg" | sed -n 's/.*from the <tt>\(pool\/[^<]*\)<\/tt>.*/\1/p' | head -1)
    sha=$(printf '%s' "$pg" | sed -n 's/.*SHA256 checksum<\/th>[^<]*<td><tt>\([0-9a-f]\{64\}\)<.*/\1/p' | head -1)
    case "$dir" in pool/updates/*) base=http://security.debian.org/debian-security ;; *) base=http://deb.debian.org/debian ;; esac
    [ -n "$f" ] && [ -n "$dir" ] && [ -n "$sha" ] || { echo "debian-debs: $a $p: not on its page" >&2; exit 1; }
    curl -fsS -o "$D/$f" "$base/$dir$f"
    echo "$sha  $f" >> "$D/SHA256SUMS"
  done
  (cd "$D" && sha256sum --quiet -c SHA256SUMS)
  echo "debian-debs: $a: $(ls "$D" | grep -c '\.deb$') packages, $(cat "$D"/*.deb | wc -c) bytes, SHA256 checked"
done
