# The patches for the targets other than Windows x64 and Linux x64, in order.  Run with BusyBox's sh:
#   sh apply-stage3.sh LLVM_INTERFACE      (GNAT-LLVM's folder, its gnat_src with the earlier patches)
set -e
P=${0%/*}
W=$1
for f in seh-x86 win-arm64 objrea-arm64 bsd linux; do py $P/apply-$f.py $W/gnat_src; done
py $P/apply-unwind-pe-arm.py $W
