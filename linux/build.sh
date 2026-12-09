#!/bin/sh
# build.sh - AESXCL for Linux and the BSDs (A8): the build, in the VM, from what linux\build.py sent (~/axl):
#   src/      GemX's sources, vendored and patched (lib/vdi, aes, theme, sys; tos/basepage.h; compat/)
#   linux/    AES-X's linux\ (this file, the shell);  web/, spike/  the test programs (vditest.c, aestest.c, hello.c)
#   fonts/    the fonts libvdi loads (its folder "fonts/" beside the program, as Windows's cairo build has it)
# into out/: lib/libaxvdi.a (L1: GemX's libvdi on cairo, its gemsys.c, the TOS calls), lib/libaxaes.a (L2: GemX's
# libaes and theme, the X11 shell) and bin/ (the programs, fonts/ beside them).  The system's compiler and libraries
# (Debian: gcc, libcairo2-dev, libfreetype-dev, libfribidi-dev, libx11-dev, libxext-dev; FreeBSD's pkg the same).
# SPDX-License-Identifier: GPL-2.0-or-later
set -e
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CFLAGS="-O2 -g -std=gnu11 -D_GNU_SOURCE -w"
PKGS="cairo freetype2 fribidi x11 xext"
INC="-Isrc/compat -Isrc/lib/vdi -Isrc/lib/aes -Isrc/lib/theme -Isrc/lib/sys -Isrc/tos $(pkg-config --cflags $PKGS)"
LIBS="$(pkg-config --libs $PKGS) -lm"
rm -rf out
mkdir -p out/lib out/bin

# compile each source in the background, at most $(nproc) at once; a failure stops the build
compile() {     # SRC OBJ
    $CC $CFLAGS $INC -c "$1" -o "$2" 2> "$2.log" || { echo "build: failed: $1"; cat "$2.log"; return 1; }
}
objects() {     # DIR SRC...: each compiled into out/obj/DIR
    d=out/obj/$1; shift
    mkdir -p $d
    jobs=0; fail=0; pids=""
    for f in "$@"; do
        compile "$f" "$d/$(basename "$f" .c).o" &
        pids="$pids $!"
        jobs=$((jobs + 1))
        if [ $jobs -ge $(nproc) ]; then
            for p in $pids; do wait $p || fail=1; done
            pids=""; jobs=0
        fi
    done
    for p in $pids; do wait $p || fail=1; done
    [ $fail = 0 ] || exit 1
}

# L1: libaxvdi.a -- GemX's libvdi on cairo (printing and metafiles not yet), its gemsys.c (the server's calls renamed
# out of the way), the TOS calls
objects vdi $(ls src/lib/vdi/*.c | grep -v -e /vdiprint.c -e /meta.c) src/lib/sys/gemsys.c linux/tos_posix.c
ar rcs out/lib/libaxvdi.a out/obj/vdi/*.o
echo "build: out/lib/libaxvdi.a ($(ls out/obj/vdi/*.o | wc -l) objects)"

# L2: libaxaes.a -- GemX's libaes (xlate.c aside: one process) and its theme, the X11 shell (aes_x11.c)
objects aes $(ls src/lib/aes/*.c | grep -v /xlate.c) src/lib/theme/*.c linux/aes_x11.c
ar rcs out/lib/libaxaes.a out/obj/aes/*.o
echo "build: out/lib/libaxaes.a ($(ls out/obj/aes/*.o | wc -l) objects)"

# the programs, fonts/ beside them: the web's VDI test (L1: its picture in one X window, x11_screen.c), the web's AES
# test and the spike's hello (L2: AES programs, a window of the system's each)
objects screen linux/x11_screen.c
$CC $CFLAGS $INC web/vditest.c out/obj/screen/x11_screen.o out/lib/libaxvdi.a $LIBS -o out/bin/vditest
for p in web/aestest.c spike/hello.c; do
    $CC $CFLAGS $INC "$p" out/lib/libaxaes.a out/lib/libaxvdi.a $LIBS -o out/bin/$(basename "$p" .c)
done
cp -r fonts out/bin/fonts
echo "build: out/bin/vditest aestest hello"
