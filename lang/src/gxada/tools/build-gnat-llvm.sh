# Builds GNAT-LLVM and its Windows runtime. Run with:
#   D:/claudelocal/gemx/host/bin/busybox.exe sh D:/claudelocal/gxada/build-gnat-llvm.sh [make targets]
. D:/claudelocal/gxada/env.sh
# LLVM's list of CPUs is compiled into the wrapper, and its dependencies do not name it
rm -f $R/src/gnat-llvm/llvm-interface/obj/llvm_wrapper.[od]
# GNU make by its full path: a plain "make" is BusyBox's own small one, which has no $(shell)
exec D:/claudelocal/gemx/host/bin/make.exe -C $R/src/gnat-llvm/llvm-interface PROCS=12 "$@"
