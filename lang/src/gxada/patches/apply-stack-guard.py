# Windows takes a stack's guard page away at an overflow: the first Storage_Error is caught, the second overflow of the
# same thread kills the program. The runtime now puts the page back when the exception reaches its handler.
# (GCC's GNAT needs -fstack-check for this; ACATS cb1010a and cb1010d check it.)   apply-stack-guard.py GNAT_SRC
import sys
def ed(p, a, b):
    s = open(p, encoding='latin-1', newline='').read()
    assert s.count(a) == 1, (p, s.count(a), a)
    open(p, 'w', encoding='latin-1', newline='').write(s.replace(a, b))
g = sys.argv[1]
ed(g + '/seh_init.c', '''    case EXCEPTION_STACK_OVERFLOW:
      *msg''', '''    case EXCEPTION_STACK_OVERFLOW:
      __gnat_stack_guard_lost = 1;
      *msg''')
ed(g + '/seh_init.c', '''struct Exception_Data *
__gnat_map_SEH (EXCEPTION_RECORD* ExceptionRecord, const char **msg)
{''', '''extern __thread int __gnat_stack_guard_lost;

struct Exception_Data *
__gnat_map_SEH (EXCEPTION_RECORD* ExceptionRecord, const char **msg)
{''')
# The first overflow, too, could end the program: Windows needs stack to deliver the exception, and keeps little for it
ed(g + '/seh_init.c', '''void __gnat_install_SEH_handler (void *eh ATTRIBUTE_UNUSED)
{
}

#else /* defined (_WIN64) */''', '''void __gnat_install_SEH_handler (void *eh ATTRIBUTE_UNUSED)
{
  /* Called at the start of the main program and of each task: keep enough of
     the thread's stack for handling its overflow.  It fails, harmlessly, when
     the whole stack is smaller than this.  */
  ULONG size = 32 * 1024;

  SetThreadStackGuarantee (&size);
}

#else /* defined (_WIN64) */''')
s = open(g + '/raise-gcc.c', encoding='latin-1', newline='').read()
assert '__gnat_restore_stack_guard' not in s
open(g + '/raise-gcc.c', 'w', encoding='latin-1', newline='').write(s.rstrip('\n') + '''

/* Called at the start of each exception handler, when the stack has been
   unwound.  On Windows a stack overflow takes the thread's guard page away:
   put it back, or the next overflow ends the program.  If there is not yet
   room for it, a later handler tries again.  */

#if defined (_WIN32)
#include <malloc.h>

__thread int __gnat_stack_guard_lost = 0;

void
__gnat_restore_stack_guard (void)
{
  if (__gnat_stack_guard_lost && _resetstkoflw ())
    __gnat_stack_guard_lost = 0;
}
#else
void
__gnat_restore_stack_guard (void)
{
}
#endif
''')
ed(g + '/libgnat/a-exexpr.adb', '''      Saved_Cleanup : constant System.Address := GCC_Exception.Cleanup;
   begin
''', '''      Saved_Cleanup : constant System.Address := GCC_Exception.Cleanup;

      procedure Restore_Stack_Guard;
      pragma Import (C, Restore_Stack_Guard, "__gnat_restore_stack_guard");

   begin
      Restore_Stack_Guard;

''')
