# The Ada runtime's sources for Linux x64, on Windows. Run with BusyBox's sh.
. D:/claudelocal/gxada/env.sh
SR=D:/claudelocal/sysroots/linux-x64
T=x86_64-linux-gnu
W=$R/src/gnat-llvm/llvm-interface
exec D:/claudelocal/gemx/host/bin/make.exe -C $W target=$T llvm_target=$T LN_S="cp -p" \
  CROSSGCC="clang --target=$T --sysroot=$SR -fuse-ld=lld -fno-integrated-as" \
  $W/lib/gnat-llvm/$T/rts-native/adainclude
