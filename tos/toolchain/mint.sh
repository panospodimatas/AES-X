#!/bin/sh
# mint.sh - AES-X's Atari TOS target: the m68k-atari-mintelf cross toolchain (binutils, GCC's C and C++, MiNTLib,
# fdlibm, gemlib), built from FreeMiNT's own sources in the Debian x64 VM: a Linux-hosted one first, then with it
# a Windows-hosted one (mingw-w64; a Canadian cross), what AESBuilder and the SDK use on Windows.
#   sh mint.sh [linux|windows|all]        (default all; into ~/mint/linux and ~/mint/windows)
# Needs: build-essential bison flex texinfo m4 gawk g++-mingw-w64-x86-64-posix, curl.  The sources at the commits
# below (codeload.github.com/freemint), GCC's prerequisites by its own contrib/download_prerequisites (gcc.gnu.org,
# checked by their sha512).  GCC's multilibs: the 68000 and the 68020-60 (TT, Falcon) only -- not ColdFire, -mshort or
# -mfastcall -- MiNTLib's likewise.
set -e
T=m68k-atari-mintelf
W=~/mint
SRC=$W/src
J=${J:-4}
fetch() {   # repo commit dir
    [ -d $SRC/$3 ] && return
    curl -fsSL https://codeload.github.com/freemint/$1/tar.gz/$2 -o $SRC/$3.tar.gz
    mkdir $SRC/$3 && tar xzf $SRC/$3.tar.gz -C $SRC/$3 --strip-components=1
}
mkdir -p $SRC
fetch m68k-atari-mint-binutils-gdb d60f917679fd2acdd0de0baed39801a79dabf5a7 binutils    # binutils-2_42-mintelf
fetch m68k-atari-mint-gcc 5e5494e8fe4fc131c3ccc4e71cb3b8a1aefc926e gcc                   # gcc-13-mintelf
fetch mintlib ce66c7438c04c08474b052ab92436d1f9de693b6 mintlib
fetch fdlibm 61c059fed98e2ed8d26ca39617321134b33e535a fdlibm
fetch gemlib 68f94dabdffbcd7dc1bda762dc97bdccf1ad9488 gemlib
if [ ! -d $SRC/gcc/gmp ]; then (cd $SRC/gcc && ./contrib/download_prerequisites); fi
# the multilibs: t-mint's CPUs without ColdFire, no -mshort or -mfastcall variants
sed -i -e 's/ || (CPU ~ "^mcf5475"))/)/' -e 's/^M68K_MLIB_OPTIONS += mshort mfastcall/M68K_MLIB_OPTIONS +=/' \
    -e 's/^M68K_MLIB_DIRNAMES += mshort mfastcall/M68K_MLIB_DIRNAMES +=/' $SRC/gcc/gcc/config/m68k/t-mint
COMMON="--target=$T --disable-nls --disable-werror"
GCCOPT="--disable-libssp --disable-libgomp --disable-libquadmath --disable-libstdcxx-pch --disable-threads
        --disable-shared --disable-lto --disable-libcc1 --with-cpu=m68000"

linux() {
    P=$W/linux
    export PATH=$P/bin:$PATH
    rm -rf $W/b-lin && mkdir -p $W/b-lin/binutils $W/b-lin/gcc1 $W/b-lin/gcc
    cd $W/b-lin/binutils
    $SRC/binutils/configure $COMMON --prefix=$P --disable-gdb --disable-gdbserver --disable-sim --disable-gprofng \
        --disable-readline --disable-libdecnumber
    make -j$J && make install
    # GCC's C compiler alone, no C library yet: for MiNTLib
    cd $W/b-lin/gcc1
    $SRC/gcc/configure $COMMON --prefix=$P --enable-languages=c --without-headers $GCCOPT
    make -j$J all-gcc all-target-libgcc && make install-gcc install-target-libgcc
    # MiNTLib (its 68000 and 68020-60 libraries), fdlibm (libm), into $P/$T.  (string.h's inline strlen and strcmp
    # read their strings with no "memory" clobber, as its strcpy has: GCC may then put off a store to the string
    # until after them, and gxpascal's {$RTTI} compared words not yet written; so to MiNTLib's master of 2026-12)
    perl -0pi -e 's/: "cc"\);/: "cc" AND_MEMORY);/g' $SRC/mintlib/include/string.h
    cd $SRC/mintlib && make clean >/dev/null 2>&1 || true
    make SHELL=/bin/bash CROSS_TOOL=$T WITH_V4E_LIB=no WITH_DEBUG_LIB=no WITH_FASTCALL=no prefix=$P/$T -j$J
    make SHELL=/bin/bash CROSS_TOOL=$T WITH_V4E_LIB=no WITH_DEBUG_LIB=no WITH_FASTCALL=no prefix=$P/$T install
    # (round and lround by the 68881's fint round half to even, not away from zero as C's do: fdlibm's C ones --
    # the inline ones, round's to lround's, left out; once only)
    M=$SRC/fdlibm/include/asm/ieee754/m68k.h
    grep -q AES-X $M || perl -0pi \
        -e 's/\n(__MATH_INLINE double\n__ieee754_round \(double x\))/\n#if 0 \/* AES-X: fint: half to even *\/\n$1/;' \
        -e 's/#define __have_fpu_round\n//; s/#define __have_fpu_lround\n/#endif\n/' $M
    rm -rf $W/b-lin/fdlibm && mkdir $W/b-lin/fdlibm && cd $W/b-lin/fdlibm
    $SRC/fdlibm/configure --host=$T --prefix=$P/$T
    # (its 68000's and 68020-60's only: its -mshort, -mfastcall and ColdFire ones would go over them, as gemlib's)
    make -j$J CPU-FPU-TYPES="68000.soft-float 68020-60.68881"
    make CPU-FPU-TYPES="68000.soft-float 68020-60.68881" install
    # GCC whole: C and C++
    cd $W/b-lin/gcc
    $SRC/gcc/configure $COMMON --prefix=$P --enable-languages=c,c++ $GCCOPT
    make -j$J && make install
    # gemlib: the AES and VDI bindings, the 68000's and the 68020-60's only -- its -mshort, -mfastcall and ColdFire
    # ones have no multilib folder of their own in this GCC and their install would put them over these
    cd $SRC/gemlib && make clean >/dev/null 2>&1 || true
    make CROSS_TOOL=$T PREFIX=$P/$T ALL_LIBS="68000 68020-60" -j$J
    make CROSS_TOOL=$T PREFIX=$P/$T ALL_LIBS="68000 68020-60" install
    rm -f $P/$T/lib/libgem16.a
}

windows() {
    P=$W/windows
    H=x86_64-w64-mingw32
    export PATH=$W/linux/bin:$PATH     # (the target's libraries made by the Linux-hosted compiler)
    rm -rf $W/b-win $P && mkdir -p $W/b-win/binutils $W/b-win/gcc
    cd $W/b-win/binutils
    # (-Wl,-Bstatic: libtool drops -static for programs, and binutils then wanted libwinpthread-1.dll)
    CC=$H-gcc-posix CXX=$H-g++-posix LDFLAGS='-static -Wl,-Bstatic' \
        $SRC/binutils/configure $COMMON --host=$H --prefix=$P \
        --disable-gdb --disable-gdbserver --disable-sim --disable-gprofng --disable-readline --disable-libdecnumber
    make -j$J && make install
    cd $W/b-win/gcc
    CC=$H-gcc-posix CXX=$H-g++-posix LDFLAGS='-static -static-libgcc -static-libstdc++' \
        $SRC/gcc/configure $COMMON --host=$H --build=x86_64-linux-gnu --prefix=$P --enable-languages=c,c++ $GCCOPT \
        --with-headers=$W/linux/$T/include
    make -j$J all-gcc && make install-gcc
    # the target's libraries: the Linux-hosted toolchain's, the same sources and options
    cp -a $W/linux/$T/include $W/linux/$T/lib $P/$T/
    mkdir -p $P/lib/gcc && cp -a $W/linux/lib/gcc/$T $P/lib/gcc/
    mkdir -p $P/include && cp -a $W/linux/include/c++ $P/include/ 2>/dev/null || true
}

case ${1:-all} in
    linux) linux ;;
    windows) windows ;;
    all) linux; windows ;;
esac
echo MINT-DONE ${1:-all}
