#!/bin/sh
# aesxcl-web - AESXCL's compiler for the web on GemX (A12, web\kit.py's bin\aesxcl-web): a program's sources to a
# page, as web\aesxcl-cc.py makes one with Emscripten, here with the machine's clang and wasm-ld and binaryen's tools
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
#   aesxcl-web [-o DIR] [-n NAME] [--gx basic|pascal] [-I DIR]... [-D NAME[=V]]... SOURCE...
#
#   -o DIR       the page's folder (default ./NAME): index.html, index.js, index.wasm, index.data
#   -n NAME      the program's name (default the first source's)
#   --gx KIND    a gxBasic or gxPascal program: its run times; a SOURCE that is a folder is its .c files, its
#                headers beside them (gxbasic -T web's or gxpascal -T web's -o)
#   SOURCE       .c, or .cpp, .cxx, .cc (C++)
#
# The tools by these names, else from the PATH: CLANG, CLANGXX, WASMLD, OBJCOPY (llvm-objcopy), FINALIZE
# (wasm-emscripten-finalize), WASMOPT (wasm-opt).  The kit's share\index.js serves every program (web\kit.py), so
# the program has no EM_JS or EM_ASM of its own, and nothing but the fonts is preloaded (aesxcl-cc.py's -b and -f
# are Emscripten's file packager's).
set -e
KIT=$(cd "$(dirname "$0")/.." && pwd)
: "${CLANG:=clang}" "${CLANGXX:=clang++}" "${WASMLD:=wasm-ld}" "${OBJCOPY:=llvm-objcopy}"
: "${FINALIZE:=wasm-emscripten-finalize}" "${WASMOPT:=wasm-opt}"
die() { echo "aesxcl-web: $*" >&2; exit 1; }
# an argument for a response file: in "", its \ and " escaped (clang's and lld's GNU quoting)
q() { printf '"%s"\n' "$(printf '%s' "$1" | sed 's/[\\"]/\\&/g')"; }

out= name= gx=
tmp=$(mktemp -d "${TMPDIR:-/tmp}/aesxcl-web.XXXXXX") || die "no temporary folder"
trap 'rm -rf "$tmp"' EXIT
: > "$tmp/extra"
while [ $# -gt 0 ]; do
    case $1 in
        -o) [ $# -ge 2 ] || die "-o: a folder"; out=$2; shift 2 ;;
        -n) [ $# -ge 2 ] || die "-n: a name"; name=$2; shift 2 ;;
        --gx) [ $# -ge 2 ] || die "--gx: basic or pascal"; gx=$2; shift 2 ;;
        -I) [ $# -ge 2 ] || die "-I: a folder"; q "-I$2" >> "$tmp/extra"; shift 2 ;;
        -I*) q "$1" >> "$tmp/extra"; shift ;;
        -D) [ $# -ge 2 ] || die "-D: a name"; q "-D$2" >> "$tmp/extra"; shift 2 ;;
        -D*) q "$1" >> "$tmp/extra"; shift ;;
        -b|-f|--sci) die "$1: not on GemX (web\\aesxcl-cc.py's)" ;;
        --) shift; break ;;
        -*) die "$1: no such option" ;;
        *) break ;;
    esac
done
[ $# -gt 0 ] || die "no sources"
case $gx in
    '') gxlibs= ;;
    basic) gxlibs='gxbasic gx gxrt' ;;
    pascal) gxlibs='gxpgui gxbasic gx nprt gxrt bgi' ;;
    *) die "--gx $gx: basic or pascal" ;;
esac
[ -n "$gx" ] && q "-I$KIT/include/gx" >> "$tmp/extra"
if [ -z "$name" ]; then
    name=$(basename "${1%/}"); name=${name%.*}
fi
[ -n "$out" ] || out=./$name
# the folders among the sources: their headers
for s in "$@"; do
    [ -d "$s" ] && q "-I$s" >> "$tmp/extra"
done
sed "s#@KIT@#$KIT#g" "$KIT/share/cflags" | while IFS= read -r a; do q "$a"; done > "$tmp/c.rsp"
sed "s#@KIT@#$KIT#g" "$KIT/share/cxxflags" | while IFS= read -r a; do q "$a"; done > "$tmp/cxx.rsp"
cat "$tmp/extra" >> "$tmp/c.rsp"
cat "$tmp/extra" >> "$tmp/cxx.rsp"

n=0
: > "$tmp/objs"
one() {
    n=$((n + 1))
    case $1 in
        *.c) "$CLANG" "@$tmp/c.rsp" -c "$1" -o "$tmp/$n.o" || die "$1: not compiled" ;;
        *.cpp|*.cxx|*.cc) "$CLANGXX" "@$tmp/cxx.rsp" -c "$1" -o "$tmp/$n.o" || die "$1: not compiled" ;;
        *) die "$1: not C or C++" ;;
    esac
    q "$tmp/$n.o" >> "$tmp/objs"
}
for s in "$@"; do
    if [ -d "$s" ]; then
        found=
        for f in "$s"/*.c; do
            [ -f "$f" ] && { one "$f"; found=1; }
        done
        [ -n "$found" ] || die "$s: no .c files"
    elif [ -f "$s" ]; then
        one "$s"
    else
        die "$s: no such file"
    fi
done

mkdir -p "$out" || die "$out: not made"
wasm=$out/index.wasm
: > "$tmp/libs"
for l in $gxlibs axxcl axaes axvdi; do
    q "$KIT/lib/lib$l.a" >> "$tmp/libs"
done
sed "s#@KIT@#$KIT#g" "$KIT/share/link" | while IFS= read -r a; do
    case $a in
        @OBJS@) cat "$tmp/objs" ;;
        @LIBS@) cat "$tmp/libs" ;;
        @WASM@) q "$wasm" ;;
        *) q "$a" ;;
    esac
done > "$tmp/link.rsp"
"$WASMLD" "@$tmp/link.rsp" || die "not linked"
"$OBJCOPY" "$wasm" "$wasm" '--remove-section=llvm.func_attr.annotate.*' --remove-section=producers \
    --remove-section=name '--remove-section=.debug*' || die "llvm-objcopy failed"
"$FINALIZE" --bigint "$wasm" -o "$wasm" --detect-features > /dev/null || die "wasm-emscripten-finalize failed"
set --
while IFS= read -r a; do
    [ "$a" = @WASM@ ] && a=$wasm
    set -- "$@" "$a"
done < "$KIT/share/opt"
"$WASMOPT" "$@" || die "wasm-opt failed"
cp "$KIT/share/index.js" "$KIT/share/index.html" "$KIT/share/index.data" "$out/" || die "$out: the page's files"
echo "aesxcl-web: $out/index.html"
