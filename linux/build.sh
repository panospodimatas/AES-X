#!/bin/sh
# build.sh - AESXCL for Linux and the BSDs (A8): the build, in the VM, from what linux\build.py sent (~/axl):
#   src/      GemX's sources, vendored and patched (lib/vdi, aes, theme, sys; tos/basepage.h; compat/)
#   linux/    AES-X's linux\ (this file, the shell);  web/, spike/  the test programs (vditest.c, aestest.c, hello.c)
#   aesxcl/   AES-X's AESXCL and its demos
#   fonts/    the fonts libvdi loads (its folder "fonts/" beside the program, as Windows's cairo build has it)
# into out/: lib/libaxvdi.a (L1: GemX's libvdi on cairo, its gemsys.c, the TOS calls), lib/libaxaes.a (L2: GemX's
# libaes and theme, the X11 shell), lib/libaxxcl.a (L3: AESXCL) and bin/ (the programs, fonts/ beside them).  The system's compiler and libraries
# (Debian: gcc, libcairo2-dev, libfreetype-dev, libfribidi-dev, libx11-dev, libxext-dev; FreeBSD's pkg the same).
# SPDX-License-Identifier: GPL-2.0-or-later
set -e
cd "$(dirname "$0")/.."
CC=${CC:-cc}
CXX=${CXX:-$(command -v clang++-19 || echo clang++)}   # (Debian 12's clang is 14: 19's; FreeBSD's base clang++ is 19)
CFLAGS="-O2 -g -std=gnu11 -D_GNU_SOURCE -w"
CXXFLAGS="-O2 -g -std=c++17 -D_GNU_SOURCE -fdeclspec -w"
AXINC=""
PKGS="cairo freetype2 fribidi x11 xext"
INC="-Isrc/compat -Isrc/lib/vdi -Isrc/lib/aes -Isrc/lib/theme -Isrc/lib/sys -Isrc/tos $(pkg-config --cflags $PKGS)"
LIBS="$(pkg-config --libs $PKGS) -lm"
case "$(uname -s)" in       # (L6) the BSDs: what they lack of Linux (linux/bsd_compat.h: /proc/self/exe)
*BSD|DragonFly) INC="$INC -include linux/bsd_compat.h"; LIBS="$LIBS -L/usr/local/lib -lintl -lstdthreads -lpthread" ;;   # (gettext: libintl; C11 threads: libstdthreads)
esac
rm -rf out
mkdir -p out/lib out/bin

# compile each source in the background, at most $(nproc) at once; a failure stops the build
compile() {     # SRC OBJ (C with $CC; C++ with $CXX, clang's: AESXCL's C++ layer has __declspec(property))
    case "$1" in
    *.cpp|*.cxx) $CXX $CXXFLAGS $INC $AXINC -c "$1" -o "$2" 2> "$2.log" ;;
    *)     $CC $CFLAGS $INC $AXINC -c "$1" -o "$2" 2> "$2.log" ;;
    esac || { echo "build: failed: $1"; cat "$2.log"; return 1; }
}
objects() {     # DIR SRC...: each compiled into out/obj/DIR
    d=out/obj/$1; shift
    mkdir -p $d
    jobs=0; fail=0; pids=""
    for f in "$@"; do
        b=$(basename "$f"); compile "$f" "$d/$(basename "$(dirname "$f")")_${b%.*}.o" &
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
objects vdi $(ls src/lib/vdi/*.c | grep -v -e /vdiprint.c -e /meta.c) src/lib/sys/gemsys.c linux/tos_posix.c linux/bsd_posix.c
ar rcs out/lib/libaxvdi.a out/obj/vdi/*.o
echo "build: out/lib/libaxvdi.a ($(ls out/obj/vdi/*.o | wc -l) objects)"

# L2: libaxaes.a -- GemX's libaes (xlate.c aside: one process) and its theme, the X11 shell (aes_x11.c); L4: the
# desktop's look (look_x11.c); L5: the desktop portal (portal_x11.c: its settings, its file chooser)
objects aes $(ls src/lib/aes/*.c | grep -v /xlate.c) src/lib/theme/*.c linux/aes_x11.c linux/look_x11.c linux/portal_x11.c
ar rcs out/lib/libaxaes.a out/obj/aes/*.o
echo "build: out/lib/libaxaes.a ($(ls out/obj/aes/*.o | wc -l) objects)"

# the programs, fonts/ beside them: the web's VDI test (L1: its picture in one X window, x11_screen.c), the web's AES
# test and the spike's hello (L2: AES programs, a window of the system's each)
objects screen linux/x11_screen.c
$CC $CFLAGS $INC web/vditest.c out/obj/screen/linux_x11_screen.o out/lib/libaxvdi.a $LIBS -o out/bin/vditest
for p in web/aestest.c spike/hello.c; do
    $CC $CFLAGS $INC "$p" out/lib/libaxaes.a out/lib/libaxvdi.a $LIBS -o out/bin/$(basename "$p" .c)
done
echo "build: out/bin/vditest aestest hello"

# L3: libaxxcl.a -- AESXCL: its C (the Windows files *_win.c aside; TCodeEdit's ax_code* with Scintilla's headers), the
# GemX side (ax_*_gemx.c: GemX's AES's own dialogs, clipboard, look), NappBuilder's descriptors, AESBuilder's form
# files, the C++Builder layer -- as GemX's tools/aesxcl.py and the web build it
SCI="-Isci/scintilla/include -Isci/scintilla/src -Isci/lexilla/include -Isci/lexilla/lexlib"
AXINC="-DAESXCL_X11 -Iaesxcl -Iaesxcl/form -Iaesxcl/ncomp -Iaesxcl/posix $SCI"
objects xcl $(ls aesxcl/*.c | grep -v _win.c) aesxcl/*.cxx aesxcl/ncomp/*.c aesxcl/form/*.c aesxcl/cpp/*.cpp
ar rcs out/lib/libaxxcl.a out/obj/xcl/*.o
echo "build: out/lib/libaxxcl.a ($(ls out/obj/xcl/*.o | wc -l) objects)"
# TCodeEdit's Scintilla and Lexilla, as they are: libaxsci.a (Notepad's too), taken by a program that has one
objects sci sci/scintilla/src/*.cxx sci/lexilla/lexlib/*.cxx sci/lexilla/lexers/*.cxx
ar rcs out/lib/libaxsci.a out/obj/sci/*.o
echo "build: out/lib/libaxsci.a ($(ls out/obj/sci/*.o | wc -l) objects)"
# the demos, linked with clang++ (the C++ layer's run time), into out/demos/ as ax* (fonts, lang
# and rsc are also the folders the demos read), fonts/ beside them, the files they read too: lang's lang/, rsc's rsc/
rm -rf out/demos
mkdir -p out/demos
AXLIBS="out/lib/libaxxcl.a out/lib/libaxsci.a out/lib/libaxaes.a out/lib/libaxvdi.a $LIBS $(pkg-config --libs fontconfig)"
for n in code form1 lists layout views tools bars dates canvas paint fonts lang desc rsc; do
    objects demo_$n aesxcl/demo/$n.c
    $CXX out/obj/demo_$n/*.o $AXLIBS -o out/demos/ax$n
done
objects demo_axfolder web/axfolder.c          # (L5: the web's folder test, a TSelectDirectoryDialog)
$CXX out/obj/demo_axfolder/*.o $AXLIBS -o out/demos/axfolder
objects demo_cppdemo aesxcl/demo/cpp/Project1.cpp aesxcl/demo/cpp/Unit1.cpp
$CXX out/obj/demo_cppdemo/*.o $AXLIBS -o out/demos/axcppdemo
# L5: GemX's Notepad, as GemX's tools\axnotepad.py and the web build it: its C and
# C++ with AESXCL and libaxsci.a; its bundle out/apps/Notepad.gbx (the program, its words in lang/ beside it: it
# finds them by its own path, /proc/self/exe), fonts/ in it
objects notepad apps/notepad/*.c apps/notepad/*.cxx
rm -rf out/apps/Notepad.gbx
mkdir -p out/apps/Notepad.gbx/lang/po
$CXX out/obj/notepad/*.o $AXLIBS -o out/apps/Notepad.gbx/Notepad   # (PlatGemX.cxx: fontconfig)
cp apps/notepad/res/res_notepad/strings.msg out/apps/Notepad.gbx/lang/
cp apps/notepad/po/*.po out/apps/Notepad.gbx/lang/po/
cp -r fonts out/apps/Notepad.gbx/fonts
echo "build: out/apps/Notepad.gbx/Notepad"
cp -r fonts out/bin/fonts
cp -r fonts out/demos/fonts
cp -r aesxcl/demo/lang out/demos/lang
cp aesxcl/demo/cpp/Unit1.dfm out/demos/
cp -r spike/testdata/rsc out/demos/rsc
echo "build: out/demos: ax* -- form1 lists layout views tools bars dates canvas paint fonts lang desc rsc cppdemo"
