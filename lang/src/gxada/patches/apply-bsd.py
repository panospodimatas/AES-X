# FreeBSD on 32-bit ARM and RISC-V, NetBSD on every CPU (GCC's GNAT has no NetBSD): the run-time library's choice of units,
# NetBSD's System.OS_Interface from FreeBSD's, and stack overflow as Storage_Error on both.   apply-bsd.py GNAT_SRC
import os
import re
import shutil
import sys
G = sys.argv[1] + '/'


def read(f):
    return open(G + f, encoding='latin-1', newline='').read()


def write(f, s):
    open(G + f, 'w', encoding='latin-1', newline='').write(s)


def change(s, *changes):
    for a, b in changes:
        assert s.count(a) == 1, (s.count(a), a)
        s = s.replace(a, b)
    return s


# 1. The units
SECTION = '''# FreeBSD on the CPUs that are not above, and NetBSD
ifeq ($(SELECTED_PAIRS),PAIRS_NONE)
ifeq ($(strip $(filter-out freebsd% netbsd%,$(target_os))),)

  SELECTED_PAIRS=other-bsd

  LIBGNAT_TARGET_PAIRS = \\
  a-intnam.ads<libgnarl/a-intnam__bsd.ads \\
  s-inmaop.adb<libgnarl/s-inmaop__posix.adb \\
  s-intman.adb<libgnarl/s-intman__posix.adb \\
  s-mudido.adb<libgnarl/s-mudido__affinity.adb \\
  s-oslock.ads<libgnat/s-oslock__posix.ads \\
  s-osprim.adb<libgnat/s-osprim__posix.adb \\
  s-taprop.adb<libgnarl/s-taprop__posix.adb \\
  s-taspri.ads<libgnarl/s-taspri__posix.ads \\
  s-tpopsp.adb<libgnarl/s-tpopsp__posix.adb \\
  $(TRASYM_DWARF_UNIX_PAIRS) \\
  $(ATOMICS_TARGET_PAIRS) \\
  system.ads<libgnat/system-freebsd.ads

  ifeq ($(strip $(filter-out netbsd%,$(target_os))),)
    LIBGNAT_TARGET_PAIRS += \\
    s-osinte.adb<libgnarl/s-osinte__netbsd.adb \\
    s-osinte.ads<libgnarl/s-osinte__netbsd.ads
  else
    LIBGNAT_TARGET_PAIRS += \\
    s-osinte.adb<libgnarl/s-osinte__freebsd.adb \\
    s-osinte.ads<libgnarl/s-osinte__freebsd.ads
  endif

  ifeq ($(strip $(filter-out x86_64,$(target_cpu))),)
    LIBGNAT_TARGET_PAIRS += $(X86_64_TARGET_PAIRS) $(GNATRTL_128BIT_PAIRS)
    EXTRA_GNATRTL_NONTASKING_OBJS += $(GNATRTL_128BIT_OBJS) g-sse.o g-ssvety.o
  else ifeq ($(strip $(filter-out %86,$(target_cpu))),)
    LIBGNAT_TARGET_PAIRS += $(X86_TARGET_PAIRS) \\
    s-dorepr.adb<libgnat/s-dorepr__freebsd.adb
    EXTRA_GNATRTL_NONTASKING_OBJS += g-sse.o g-ssvety.o
  else ifeq ($(strip $(filter-out aarch64 riscv64,$(target_cpu))),)
    LIBGNAT_TARGET_PAIRS += $(GNATRTL_128BIT_PAIRS) \\
    a-nallfl.ads<libgnat/a-nallfl__wraplf.ads \\
    s-dorepr.adb<libgnat/s-dorepr__fma.adb
    EXTRA_GNATRTL_NONTASKING_OBJS += $(GNATRTL_128BIT_OBJS)
  endif
  ifeq ($(strip $(filter-out aarch64 arm% riscv%,$(target_cpu))),)
    LIBGNAT_TARGET_PAIRS += $(ATOMICS_BUILTINS_TARGET_PAIRS)
  endif

  EXTRA_GNATRTL_NONTASKING_OBJS += $(TRASYM_DWARF_UNIX_OBJS)

  GNATLIB_SHARED = gnatlib-shared-dual
  ifeq ($(strip $(filter-out arm% freebsd%,$(target_cpu) $(target_os))),)
    EH_MECHANISM=-arm
  else
    EH_MECHANISM=-gcc
  endif
  THREADSLIB= -lpthread
  GMEM_LIB = gmemlib
  LIBRARY_VERSION := $(LIB_VERSION)
  MISCLIB = -lutil
endif
endif

'''
write('Makefile.rtl', change(read('Makefile.rtl'), ('# Darwin (Mac OS X)\n', SECTION + '# Darwin (Mac OS X)\n')))

# 2. An alternate stack for the signal of a stack overflow (its size as in init.c)
ALT = ('''   Alternate_Stack : aliased System.Address;
   --  This is a dummy definition, never used (Alternate_Stack_Size is null)

   Alternate_Stack_Size : constant := 0;
   --  No alternate signal stack is used on this platform
''', '''   Alternate_Stack_Size : constant := 64 * 1024;
   --  This must be in keeping with init.c:__gnat_alternate_stack

   Alternate_Stack : aliased Interfaces.C.char_array
     (1 .. Alternate_Stack_Size);
   pragma Import (C, Alternate_Stack, "__gnat_alternate_stack");
   --  The alternate signal stack for stack overflows
''')
free = change(read('libgnarl/s-osinte__freebsd.ads'), ALT)
write('libgnarl/s-osinte__freebsd.ads', free)

# 3. NetBSD: its headers (__RENAME) give the current functions these names
net = free.replace('FreeBSD', 'NetBSD').replace('SIGINFO    : constant := 29; --  information request (NetBSD/NetBSD)',
                                                'SIGINFO    : constant := 29; --  information request')
for c, n in (('sigaddset', '__sigaddset14'), ('sigdelset', '__sigdelset14'), ('sigfillset', '__sigfillset14'), ('sigismember', '__sigismember14'),
             ('sigemptyset', '__sigemptyset14'), ('sigaction', '__sigaction_siginfo'), ('nanosleep', '__nanosleep50'),
             ('clock_getres', '__clock_getres50'), ('clock_gettime', '__clock_gettime50'), ('sigaltstack', '__sigaltstack14')):
    net = change(net, (f'"{c}"', f'"{n}"'))
net = change(net,
             ('subtype struct_sigaction is new_struct_sigaction;', 'subtype struct_sigaction is old_struct_sigaction;'),
             ('   SCHED_FIFO  : constant := 1;\n   SCHED_OTHER : constant := 2;\n   SCHED_RR    : constant := 3;\n',
              '   SCHED_OTHER : constant := 0;\n   SCHED_FIFO  : constant := 1;\n   SCHED_RR    : constant := 2;\n'),
             ('PTHREAD_SCOPE_SYSTEM  : constant := 2;', 'PTHREAD_SCOPE_SYSTEM  : constant := 1;'),
             ('"pthread_yield"', '"sched_yield"'),
             ('with System.C_Time;\n', 'with System.C_Time;\nwith System.OS_Constants;\n'),
             ('''   ------------------------------------
   -- Non-portable Pthread Functions --
   ------------------------------------

   function pthread_set_name_np
     (thread : pthread_t;
      name   : System.Address) return int;
   pragma Import (C, pthread_set_name_np, "pthread_set_name_np");

''', ''))
objects = ''.join(f'''   type {t}_t is record
      Data : Interfaces.C.char_array
        (1 .. OS_Constants.{t.upper()}_SIZE);
   end record;
   pragma Convention (C, {t}_t);
   for {t}_t'Alignment use Interfaces.Unsigned_64'Alignment;

''' for t in ('pthread_attr', 'pthread_mutexattr', 'pthread_cond', 'pthread_condattr'))
net, n = re.subn(r'   type pthread_attr_t      is new System.Address;\n.*?   type pthread_condattr_t  is new System.Address;\n', lambda m: '\n' + objects, net, flags=re.S)
assert n == 1
write('libgnarl/s-osinte__netbsd.ads', net)
write('libgnarl/s-osinte__netbsd.adb', change(read('libgnarl/s-osinte__freebsd.adb').replace('FreeBSD', 'NetBSD'), ('"__get_errno"', '"__errno"')))

# 4. init.c: that stack, on both; NetBSD's handler with the signal's context, as FreeBSD's
STACK = '''
#define HAVE_GNAT_ALTERNATE_STACK 1
/* In keeping with System.OS_Interface.Alternate_Stack_Size.  */
char __gnat_alternate_stack[64 * 1024] __attribute__ ((aligned (16)));

static void
use_alternate_stack (struct sigaction *act)
{
  stack_t stack;

  stack.ss_sp = __gnat_alternate_stack;
  stack.ss_size = sizeof (__gnat_alternate_stack);
  stack.ss_flags = 0;
  (void) sigaltstack (&stack, NULL);
  act->sa_flags |= SA_ONSTACK;
}

void
__gnat_install_handler (void)
'''
s = read('init.c')
a = s.index('#elif defined (__FreeBSD__) || defined (__DragonFly__)')
b = s.index('#elif defined(__vxworks)', a)
part = change(s[a:b], ('\nvoid\n__gnat_install_handler (void)\n', STACK),
              ('  (void) sigaction (SIGSEGV, &act, NULL);\n', '  use_alternate_stack (&act);\n  (void) sigaction (SIGSEGV, &act, NULL);\n'))
s = s[:a] + part + s[b:]
a = s.index('#elif defined(__NetBSD__)')
b = s.index('#elif defined(__OpenBSD__)', a)
part = change(s[a:b], ('\nvoid\n__gnat_install_handler (void)\n', STACK),
              ('__gnat_error_handler (int sig)\n', '__gnat_error_handler (int sig,\n\t\t      siginfo_t *si ATTRIBUTE_UNUSED,\n\t\t      void *ucontext ATTRIBUTE_UNUSED)\n'),
              ('  act.sa_handler = __gnat_error_handler;\n  act.sa_flags = SA_NODEFER | SA_RESTART;\n',
               '  act.sa_sigaction = __gnat_error_handler;\n  act.sa_flags = SA_NODEFER | SA_RESTART | SA_SIGINFO;\n'),
              ("  if (__gnat_get_interrupt_state (SIGSEGV) != 's')\n    sigaction (SIGSEGV, &act, NULL);\n  if (__gnat_get_interrupt_state (SIGBUS) != 's')\n    sigaction (SIGBUS,  &act, NULL);\n",
               "  if (__gnat_get_interrupt_state (SIGBUS) != 's')\n    sigaction (SIGBUS,  &act, NULL);\n  if (__gnat_get_interrupt_state (SIGSEGV) != 's')\n    {\n      use_alternate_stack (&act);\n      sigaction (SIGSEGV, &act, NULL);\n    }\n"),
              ('      exception = &constraint_error;\n      msg = "SIGBUS";\n', '      exception = &storage_error;\n      msg = "SIGBUS: possible stack overflow";\n'))
s = s[:a] + part + s[b:]
write('init.c', s)

# 5. sysdep.c: Get_Immediate and the time zone on NetBSD, as on the other BSDs
s = read('sysdep.c')
n = s.count('defined (__OpenBSD__)')
s = s.replace('defined (__OpenBSD__)', 'defined (__OpenBSD__) || defined (__NetBSD__)')
assert n == 3, n
write('sysdep.c', s)

# 6. The sizes of NetBSD's thread objects, and its monotonic clock for delays
write('s-oscons-tmplt.c', change(read('s-oscons-tmplt.c'),
                                 ('#if defined(__linux__) || defined(__FreeBSD__) \\\n', '#if defined(__linux__) || defined(__FreeBSD__) || defined(__NetBSD__) \\\n'),
                                 ('  || defined (__FreeBSD__) || defined (__linux__) \\\n', '  || defined (__FreeBSD__) || defined (__NetBSD__) || defined (__linux__) \\\n')))

# 7. terminals.c: NetBSD declares openpty in <util.h>
write('terminals.c', change(read('terminals.c'), ('#if defined (__FreeBSD__)\n', '#if defined (__NetBSD__)\n#   include <util.h>\n#endif\n#if defined (__FreeBSD__)\n')))

# 8. NetBSD notes that a thread is on its alternate stack until the signal's handler returns, and an exception leaves it
# otherwise: the next overflow would then have no stack.  Noted anew where Windows' guard page is put back
# (apply-stack-guard.py): at the start of each exception handler.
write('raise-gcc.c', change(read('raise-gcc.c'), ('''#else
void
__gnat_restore_stack_guard (void)
{
}
#endif''', '''#elif defined (__NetBSD__)
#include <signal.h>

void
__gnat_restore_stack_guard (void)
{
  stack_t stack;

  if (sigaltstack (NULL, &stack) == 0 && (stack.ss_flags & SS_ONSTACK) != 0)
    {
      stack.ss_flags = 0;
      sigaltstack (&stack, NULL);
    }
}
#else
void
__gnat_restore_stack_guard (void)
{
}
#endif''')))

# 9. Trampolines: trampexec.c, in every run-time library (it is empty for Windows)
shutil.copy(os.path.dirname(os.path.abspath(__file__)) + '/trampexec.c', f'{G}/trampexec.c')
write('Makefile.rtl', change(read('Makefile.rtl'), ('LIBGNAT_OBJS = adadecode.o adaint.o argv.o', 'LIBGNAT_OBJS = trampexec.o adadecode.o adaint.o argv.o')))
