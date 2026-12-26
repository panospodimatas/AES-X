# 32-bit Windows: a hardware exception (access violation, stack overflow) as an Ada one, with LLVM's unwinder.
# GNAT raises from inside Windows' handler and relies on libgcc's unwinder knowing the way through Windows' frames
# (MD_FALLBACK_FRAME_STATE); LLVM's has no such thing, and the program ended there. Now the handler returns, and has the
# thread go on in a function that raises, as if the instruction at fault had called it.   apply-seh-x86.py GNAT_SRC
import sys
p = sys.argv[1] + '/seh_init.c'
s = open(p, encoding='latin-1', newline='').read()
assert 'raise_at_fault' not in s


def ed(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)


ed('''#if !(defined (_WIN64) && defined (__SEH__))

/* The "fake" exception handler to be associated with the .text section.  */
''', '''#if defined (__clang__) && !defined (_WIN64)

/* With LLVM's unwinder, which does not know the way through the frames of
   Windows' exception dispatcher, nothing can be raised from the handler.  It
   has the thread go on in raise_at_fault, as called by the instruction at
   fault: the unwinder then finds that instruction's frame.  */

#undef _alloca
extern void _alloca (void);	/* compiler-rt's, 0x32 bytes long */

static __thread struct Exception_Data *fault_exception;
static __thread const char *fault_msg;

static void __attribute__ ((noreturn, noinline, force_align_arg_pointer))
raise_at_fault (void)
{
  Raise_From_Signal_Handler (fault_exception, fault_msg);
}

EXCEPTION_DISPOSITION
__gnat_SEH_error_handler (struct _EXCEPTION_RECORD* ExceptionRecord,
			  void *EstablisherFrame ATTRIBUTE_UNUSED,
			  struct _CONTEXT* ContextRecord,
			  void *DispatcherContext ATTRIBUTE_UNUSED)
{
  struct Exception_Data *exception;
  const char *msg;
  DWORD offset;

  /* Windows unwinds through us, for somebody else's handler; or it is no
     error of the machine's but one that a program raised (a C++ exception,
     a debugger's message), which its own handlers are to see.  */
  if ((ExceptionRecord->ExceptionFlags
       & (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND)) != 0)
    return ExceptionContinueSearch;

  exception = __gnat_map_SEH (ExceptionRecord, &msg);

  if (exception == NULL)
    {
      if ((ExceptionRecord->ExceptionCode & 0xF0000000) != 0xC0000000)
	return ExceptionContinueSearch;
      exception = &program_error;
      msg = "unhandled signal";
    }

  fault_exception = exception;
  fault_msg = msg;

  /* The return address: one more than the instruction's, as the unwinder
     looks for the call before it.  After a call to nowhere the caller's own
     return address is on the stack already.  So it is in _alloca, which tries
     a frame's pages and has no unwind information: it is its caller's frame
     that did not fit.  (It has pushed ECX, by its first instruction.)  */
  offset = ContextRecord->Eip - (DWORD) _alloca;
  if (offset < 0x32)
    {
      if (offset > 0)
	ContextRecord->Esp += 4;
    }
  else if (!IsBadCodePtr ((FARPROC) ContextRecord->Eip))
    {
      ContextRecord->Esp -= 4;
      *(DWORD *) ContextRecord->Esp = ContextRecord->Eip + 1;
    }
  ContextRecord->Eip = (DWORD) raise_at_fault;
  ContextRecord->EFlags &= ~0x400;	/* the direction flag, as at a call */
  return ExceptionContinueExecution;
}

#elif !(defined (_WIN64) && defined (__SEH__))

/* The "fake" exception handler to be associated with the .text section.  */
''')
ed('''(struct _EXCEPTION_RECORD*, void*, struct _CONTEXT*, void*) ATTRIBUTE_NORETURN;
''', '''(struct _EXCEPTION_RECORD*, void*, struct _CONTEXT*, void*)
#if !defined (__clang__) || defined (_WIN64)
  ATTRIBUTE_NORETURN
#endif
;
''')
ed('''  int *ptr;

  /* Put current handler in PTR.  */''', '''  int *ptr;
  ULONG size = 32 * 1024;

  /* Keep enough of the thread's stack for handling its overflow.  */
  SetThreadStackGuarantee (&size);

  /* Put current handler in PTR.  */''')
open(p, 'w', encoding='latin-1', newline='').write(s)
