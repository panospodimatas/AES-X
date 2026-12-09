#!/bin/sh
# build.sh - AESXCL for Linux and the BSDs (A8): the build, in the VM, from what linux\build.py sent (~/axl):
#   src/      GemX's sources, vendored and patched (lib/vdi, aes, theme, sys; tos/basepage.h; compat/)
#   linux/    AES-X's linux\ (this file, the shell);  web/  AES-X's web\ (vditest.c)
#   fonts/    the fonts libvdi loads (its folder "fonts/" beside the program, as Windows's cairo build has it)
# into out/: lib/libaxvdi.a (L1: GemX's libvdi on cairo, its gemsys.c, the TOS calls, the X window) and bin/ (the
# programs, fonts/ beside them).  The system's compiler and libraries (Debian: gcc, libcairo2-dev, libfreetype-dev,
# libfribidi-dev, libx11-dev, libxext-dev; FreeBSD's pkg the same).
# SPDX-License-Identifier: GPL-2.0-or-later
set -e
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CFLAGS="-O2 -g -std=gnu11 -D_GNU_SOURCE -w"
PKGS="cairo freetype2 fribidi x11 xext"
INC="-Isrc/compat -Isrc/lib/vdi -Isrc/lib/aes -Isrc/lib/theme -Isrc/lib/sys -Isrc/tos $(pkg-config --cflags $PKGS)"
LIBS="$(pkg-config --libs $PKGS) -lm"
rm -rf out
mkdir -p out/obj/vdi out/lib out/bin

# compile each source in the background, at most $(nproc) at once; a failure stops the build
compile() {     # SRC OBJ
    $CC $CFLAGS $INC -c "$1" -o "$2" 2> "$2.log" || { echo "build: failed: $1"; cat "$2.log"; return 1; }
}
jobs=0; fail=0; pids=""
for f in src/lib/vdi/*.c src/lib/sys/gemsys.c linux/tos_posix.c linux/x11_screen.c; do
    case "$(basename "$f")" in vdiprint.c|meta.c) continue ;; esac    # printing, metafiles: not yet
    compile "$f" "out/obj/vdi/$(basename "$f" .c).o" &
    pids="$pids $!"
    jobs=$((jobs + 1))
    if [ $jobs -ge $(nproc) ]; then
        for p in $pids; do wait $p || fail=1; done
        pids=""; jobs=0
    fi
done
for p in $pids; do wait $p || fail=1; done
[ $fail = 0 ] || exit 1
ar rcs out/lib/libaxvdi.a out/obj/vdi/*.o
echo "build: out/lib/libaxvdi.a ($(ls out/obj/vdi/*.o | wc -l) objects)"

# L1: the web's VDI test, its picture shown in an X window
$CC $CFLAGS $INC web/vditest.c out/lib/libaxvdi.a $LIBS -o out/bin/vditest
cp -r fonts out/bin/fonts
echo "build: out/bin/vditest"
