# The virtual machines that run the other targets' programs (each one's folder has the script that starts it)
import glob, os, subprocess
Q = 'D:/98.VMs/Qemu/'
# target: (folder, SSH port, user, how many programs at a time, seconds a program may take)
VMS = {'linux-x64': ('x64/Debian12', 2223, 'panos', 8, 60), 'linux-x32': ('x64/Debian12', 2223, 'panos', 8, 60),
       'linux-arm64': ('Aarch64/Debian12', 2224, 'panos', 4, 400), 'linux-arm32': ('Aarch64/Debian12', 2224, 'panos', 4, 400),
       'freebsd-x64': ('x64/FreeBSD', 2224, 'panos', 8, 60), 'freebsd-x32': ('x64/FreeBSD', 2224, 'panos', 8, 60),
       'freebsd-arm64': ('Aarch64/FreeBSD', 2225, 'panos', 4, 400), 'freebsd-arm32': ('Aarch64/FreeBSD', 2225, 'panos', 4, 400),
       'netbsd-x64': ('x64/NetBSD', 2226, 'panos', 8, 60), 'netbsd-x32': ('x64/NetBSD', 2226, 'panos', 8, 60),
       'netbsd-arm64': ('Aarch64/NetBSD', 2227, 'panos', 4, 400), 'netbsd-arm32': ('Aarch64/NetBSD', 2227, 'panos', 4, 400),
       'netbsd-riscv64': ('RiscV/NetBSD-riscv64', 2228, 'panos', 4, 400), 'netbsd-riscv32': ('RiscV/NetBSD-riscv32', 2229, 'panos', 4, 400),
       'gemx-x64': ('x64/GemX', 2340, 'gate', 4, 60),      # its image under QEMU's -snapshot, on a port of its own (gemx-vm.bat)
       'linux-riscv64': ('RiscV/Debian13', 2225, 'panos', 4, 400), 'linux-riscv32': ('RiscV/Linux-riscv32', 2231, 'root', 4, 400)}


def options(target):
    return ['-i', f'{Q}{VMS[target][0]}/' + ('gate_key' if VMS[target][0] == 'x64/GemX' else 'ssh/id_ed25519'), '-o', 'StrictHostKeyChecking=no', '-o', 'UserKnownHostsFile=/dev/null',
            '-o', 'LogLevel=ERROR', '-o', 'ConnectTimeout=90']


def ssh(target, command, **k):
    return subprocess.run(['ssh', '-p', str(VMS[target][1]), *options(target), f'{VMS[target][2]}@127.0.0.1', command], capture_output=True, **k)


def send(target, files, to):
    return subprocess.run(['scp', '-q', '-r', '-P', str(VMS[target][1]), *options(target), *files, f'{VMS[target][2]}@127.0.0.1:{to}'],
                          capture_output=True, check=True)

# For window programs: cairo and X's libraries where AES-X's linux\\test.py -cross TARGET has put them in the VM
LIBRARIES = {'freebsd-x32': 'LD_32_LIBRARY_PATH=$HOME/axl/lib32', 'freebsd-arm32': 'LD_32_LIBRARY_PATH=$HOME/axl/lib32',
             'freebsd-arm64': 'LD_LIBRARY_PATH=$HOME/axl/lib', 'netbsd-x32': 'LD_LIBRARY_PATH=$HOME/axl/lib32',
             'netbsd-arm32': 'LD_LIBRARY_PATH=$HOME/axl/lib32', 'netbsd-arm64': 'LD_LIBRARY_PATH=$HOME/axl/lib',
             'netbsd-riscv64': 'LD_LIBRARY_PATH=$HOME/axl/lib', 'netbsd-riscv32': 'LD_LIBRARY_PATH=$HOME/axl/lib'}
# GemX on the other CPUs: its C library and unwinder (the sysroot's files, as they are), on the Debian of that CPU: the
# run-time library is tested, not windows
MUSL = {'gemx-x32': ('linux-x32', 'i386'), 'gemx-arm64': ('linux-arm64', 'aarch64'), 'gemx-arm32': ('linux-arm32', 'arm'),
        'gemx-riscv64': ('linux-riscv64', 'riscv64'), 'gemx-riscv32': ('linux-riscv32', 'riscv32')}
VMS |= {t: VMS[on] for t, (on, _) in MUSL.items()}
DIR = lambda target: '/tmp/g' + target.partition('-')[2].replace('riscv', 'r').replace('arm', 'a')       # shorter than /System/lib
def runner(target):
    """What goes before a program's name; for GemX's others after putting its libraries there"""
    if target == 'netbsd-arm32':       # no 32-bit system in that VM: linux\\test.py's libraries, and one more
        send(target, ['D:/claudelocal/sysroots/netbsd-arm32/usr/lib/libutil.so.7'], 'axl/lib32/')
        return f'env {LIBRARIES[target]} '
    if target not in MUSL: return ''
    d = DIR(target); r = f'D:/claudelocal/gemx/sysroot/{MUSL[target][1]}'
    ssh(target, f'mkdir -p {d}', check=True)
    send(target, [*glob.glob(r + '/System/lib/ld-musl-*.so.1'), r + '/usr/lib/libunwind.so.1'], d + '/')
    ssh(target, f'chmod 755 {d}/*', check=True)
    return f'env LD_LIBRARY_PATH={d} '
def program(target, file):
    """A program's bytes; for GemX's others with the loader's folder changed: a program that starts itself again needs it too"""
    b = open(file, 'rb').read()
    if target not in MUSL: return b
    old = b'/System/lib/ld-musl-'; i = b.index(old); e = b.index(b'\0', i); new = DIR(target).encode() + b[i + len(b'/System/lib'):e]
    return b[:i] + new.ljust(e - i, b'\0') + b[e:]
