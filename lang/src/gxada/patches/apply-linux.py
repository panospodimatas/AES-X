# Linux on ARM and RISC-V: signal handlers on a stack of their own, as on its other CPUs, so that a stack overflow is
# Storage_Error; atomic counters on RISC-V; and ARM with musl (GemX).   apply-linux.py GNAT_SRC
import os
import re
import shutil
import sys
p = sys.argv[1] + '/Makefile.rtl'
s = open(p, encoding='latin-1', newline='').read()
arm = 'ifeq ($(strip $(filter-out arm% linux-gnueabi%,$(target_cpu) $(target_os))),)'
riscv = 'ifeq ($(strip $(filter-out riscv% linux%,$(target_cpu) $(target_os))),)'
for h in (arm, riscv):
    assert s.count(h) == 1, h
    a = s.index(h)
    b = s.index('s-taspri__posix-noaltstack.ads', a)
    assert 'ifeq ($(strip' not in s[a + 9:b]
    s = s[:b] + 's-taspri__posix.ads' + s[b + len('s-taspri__posix-noaltstack.ads'):]
# RISC-V has the instructions for atomic counters too (shared strings; the containers' own counts, between tasks)
a = s.index('  $(TRASYM_DWARF_UNIX_PAIRS) \\\n', s.index(riscv))
assert 'system-linux-riscv.ads' in s[a:a + 200]
s = s[:a] + '  $(ATOMICS_TARGET_PAIRS) \\\n  $(ATOMICS_BUILTINS_TARGET_PAIRS) \\\n' + s[a:]
s = s.replace(arm, arm.replace('linux-gnueabi%', 'linux-gnueabi% linux-musleabi%'))
open(p, 'w', encoding='latin-1', newline='').write(s)

# musl has no getpt, glibc's older name for this
p = sys.argv[1] + '/terminals.c'
s = open(p, encoding='latin-1', newline='').read()
assert s.count('getpt ()') == 1
open(p, 'w', encoding='latin-1', newline='').write(s.replace('getpt ()', 'posix_openpt (O_RDWR | O_NOCTTY)'))

# musl-compat.c, in every run-time library (it is empty where the C library is not musl)
shutil.copy(os.path.dirname(os.path.abspath(__file__)) + '/musl-compat.c', sys.argv[1] + '/musl-compat.c')
p = sys.argv[1] + '/Makefile.rtl'
s = open(p, encoding='latin-1', newline='').read()
assert s.count('LIBGNAT_OBJS = trampexec.o ') == 1
open(p, 'w', encoding='latin-1', newline='').write(s.replace('LIBGNAT_OBJS = trampexec.o ', 'LIBGNAT_OBJS = trampexec.o musl-compat.o '))

# sigentry.c, in every run-time library: the handlers for Linux and the BSDs are installed through it
shutil.copy(os.path.dirname(os.path.abspath(__file__)) + '/sigentry.c', sys.argv[1] + '/sigentry.c')


def change(name, *pairs):
    s = open(sys.argv[1] + '/' + name, encoding='latin-1', newline='').read()
    for a, b, n in pairs:
        assert s.count(a) == n, (name, s.count(a), a)
        s = s.replace(a, b)
    open(sys.argv[1] + '/' + name, 'w', encoding='latin-1', newline='').write(s)


change('Makefile.rtl', ('musl-compat.o ', 'musl-compat.o sigentry.o ', 1))
s = open(sys.argv[1] + '/init.c', encoding='latin-1', newline='').read()
a = s.index('#elif defined (__linux__)')
b = s.index('  act.sa_sigaction = __gnat_error_handler;\n', a)
assert ' Section */' not in s[a + 9:b]        # still GNU/Linux's
s = s[:b] + '  act.sa_sigaction = (void (*) (int, siginfo_t *, void *))\n    __gnat_signal_entry ((void *) __gnat_error_handler);\n' \
    + s[b + len('  act.sa_sigaction = __gnat_error_handler;\n'):]
a = s.index('void\n__gnat_install_handler (void)', a)
s = s[:a] + 'extern void *__gnat_signal_entry (void *);       /* sigentry.c */\n\n' + s[a:]
a = s.index('#elif defined (__FreeBSD__) || defined (__DragonFly__)')
m = re.compile(r'act\.sa_sigaction\s*=\s*(\([^;]*\)\s*)?__gnat_error_handler;').search(s, a)
assert '#elif defined(__NetBSD__)' not in s[a:m.start()]
s = s[:m.start()] + 'act.sa_sigaction = (void (*) (int, siginfo_t *, void *))\n    __gnat_signal_entry ((void *) __gnat_error_handler);' + s[m.end():]
a = s.index('void\n__gnat_install_handler (void)', a) if 'void\n__gnat_install_handler (void)' in s[a:m.start()] else s.index('void\n__gnat_install_handler', a)
s = s[:a] + 'extern void *__gnat_signal_entry (void *);       /* sigentry.c */\n\n' + s[a:]
a = s.index('#elif defined(__NetBSD__)')            # (after apply-bsd.py)
b = s.index('  act.sa_sigaction = __gnat_error_handler;\n', a)
assert '#elif defined(__OpenBSD__)' not in s[a:b]
s = s[:b] + '  act.sa_sigaction = (void (*) (int, siginfo_t *, void *))\n    __gnat_signal_entry ((void *) __gnat_error_handler);\n' \
    + s[b + len('  act.sa_sigaction = __gnat_error_handler;\n'):]
a = s.index('void\n__gnat_install_handler (void)', a)
s = s[:a] + 'extern void *__gnat_signal_entry (void *);       /* sigentry.c */\n\n' + s[a:]
open(sys.argv[1] + '/init.c', 'w', encoding='latin-1', newline='').write(s)
change('libgnarl/s-intman__posix.adb',
       ("      act.sa_handler := Notify_Exception'Address;\n", "      act.sa_handler := Signal_Entry (Notify_Exception'Address);\n", 1),
       ('''                     "__gl_interrupts_default_to_system");
''', '''                     "__gl_interrupts_default_to_system");

      function Signal_Entry (Handler : System.Address) return System.Address;
      pragma Import (C, Signal_Entry, "__gnat_signal_entry");
      --  What to install for a handler that raises exceptions (sigentry.c)
''', 1))
