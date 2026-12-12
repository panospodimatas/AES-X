#!/bin/sh
# br.sh - AES-X A12: Linux riscv32 (glibc, X's libraries, cairo, Xvfb, OpenSSH) by Buildroot, in the Debian x64 VM:
# its image (the test VM's) and its staging sysroot (linux-riscv32's SDK)
# In ~/br-rv32 beside it: fragment.cfg, users.txt and fakeroot.sh (these), and overlay/ -- home/panos/.ssh and
# root/.ssh, each with authorized_keys: the VM's public key (D:\98.VMs\Qemu\RiscV\Linux-riscv32\ssh), not kept here
set -e
V=2026.11
cd ~/br-rv32
if [ ! -d buildroot-$V ]; then
    wget -q https://buildroot.org/downloads/buildroot-$V.tar.xz https://buildroot.org/downloads/buildroot-$V.tar.xz.sign
    want=$(grep -E "SHA256: .*buildroot-$V.tar.xz" buildroot-$V.tar.xz.sign | awk '{print $2}')
    [ -n "$want" ] || want=$(grep -A0 "buildroot-$V.tar.xz" buildroot-$V.tar.xz.sign | grep -oE '[0-9a-f]{64}' | head -1)
    got=$(sha256sum buildroot-$V.tar.xz | cut -d' ' -f1)
    [ "$want" = "$got" ] || { echo "sha256 mismatch: $want / $got"; exit 1; }
    echo "buildroot-$V.tar.xz sha256 ok $got"
    tar xf buildroot-$V.tar.xz
fi
cd buildroot-$V
make qemu_riscv32_virt_defconfig
cat ../fragment.cfg >> .config
make olddefconfig
make -j4 > ../build.log 2>&1
echo BUILD-DONE
