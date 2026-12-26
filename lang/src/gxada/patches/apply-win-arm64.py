# Windows on ARM64: GNAT's runtime knows Windows on x86 and x64 only.   apply-win-arm64.py GNAT_SRC
import sys
G = sys.argv[1] + '/'


def ed(f, *changes):
    s = open(G + f, encoding='latin-1', newline='').read()
    for a, b in changes:
        assert s.count(a) == 1, (f, s.count(a), a)
        s = s.replace(a, b)
    open(G + f, 'w', encoding='latin-1', newline='').write(s)


# The units: 128-bit integers, a 64-bit Long_Long_Float, no SSE
ed('Makefile.rtl', ('''  else
    ifeq ($(strip $(MULTISUBDIR)),/64)
      LIBGNAT_TARGET_PAIRS += $(X86_64_TARGET_PAIRS) $(GNATRTL_128BIT_PAIRS)
      EXTRA_GNATRTL_NONTASKING_OBJS += $(GNATRTL_128BIT_OBJS)
      SO_OPTS = -m64 -Wl,-soname,
    else
      LIBGNAT_TARGET_PAIRS += $(X86_TARGET_PAIRS)
      SO_OPTS = -m32 -Wl,-soname,
    endif
  endif

  EXTRA_GNATRTL_NONTASKING_OBJS += \\
    s-win32.o s-winext.o g-regist.o g-sse.o g-ssvety.o
''', '''  else ifeq ($(strip $(filter-out aarch64%,$(target_cpu))),)
    LIBGNAT_TARGET_PAIRS += \\
    a-nallfl.ads<libgnat/a-nallfl__wraplf.ads \\
    s-dorepr.adb<libgnat/s-dorepr__fma.adb \\
    $(ATOMICS_BUILTINS_TARGET_PAIRS) $(GNATRTL_128BIT_PAIRS)
    EXTRA_GNATRTL_NONTASKING_OBJS += $(GNATRTL_128BIT_OBJS)
    SO_OPTS = -Wl,-soname,
  else
    ifeq ($(strip $(MULTISUBDIR)),/64)
      LIBGNAT_TARGET_PAIRS += $(X86_64_TARGET_PAIRS) $(GNATRTL_128BIT_PAIRS)
      EXTRA_GNATRTL_NONTASKING_OBJS += $(GNATRTL_128BIT_OBJS)
      SO_OPTS = -m64 -Wl,-soname,
    else
      LIBGNAT_TARGET_PAIRS += $(X86_TARGET_PAIRS)
      SO_OPTS = -m32 -Wl,-soname,
    endif
  endif

  EXTRA_GNATRTL_NONTASKING_OBJS += \\
    s-win32.o s-winext.o g-regist.o
  ifneq ($(strip $(filter-out aarch64%,$(target_cpu))),)
    EXTRA_GNATRTL_NONTASKING_OBJS += g-sse.o g-ssvety.o
  endif
'''))

# A fault's address is the instruction itself, not one after a call: the handler's table is searched for the address less
# one.  On x64 the frame that Windows pushed is changed; here the address that LLVM's _GCC_specific_handler gives on.
ed('raise-gcc.c', ('''/* Unwind opcodes.  */
#define UWOP_PUSH_NONVOL 0''', '''#if defined (__x86_64__)
/* Unwind opcodes.  */
#define UWOP_PUSH_NONVOL 0'''),
   ('''EXCEPTION_DISPOSITION
__gnat_personality_seh0 (PEXCEPTION_RECORD ms_exc, void *this_frame,
			 PCONTEXT ms_orig_context,
			 PDISPATCHER_CONTEXT ms_disp)
{
''', '''#endif /* __x86_64__ */

EXCEPTION_DISPOSITION
__gnat_personality_seh0 (PEXCEPTION_RECORD ms_exc, void *this_frame,
			 PCONTEXT ms_orig_context,
			 PDISPATCHER_CONTEXT ms_disp)
{
#if defined (__aarch64__)
  /* A fault in this function itself, in both phases of the unwinding.  */
  if ((ULONG64) ms_exc->ExceptionAddress == ms_disp->ControlPc)
    ms_disp->ControlPc++;
#endif

'''),
   ('''      const char *msg;
      ULONG64 excpip = (ULONG64) ms_exc->ExceptionAddress;
''', '''      const char *msg;
#if defined (__x86_64__)
      ULONG64 excpip = (ULONG64) ms_exc->ExceptionAddress;
'''),
   ('''	      ((unsigned char *)(mf_imagebase + mf_func->UnwindData), mf_rsp);
	}
''', '''	      ((unsigned char *)(mf_imagebase + mf_func->UnwindData), mf_rsp);
	}
#endif /* __x86_64__ */
'''))

ed('tracebak.c', ('''#define IS_BAD_PTR(ptr) (IsBadCodePtr((FARPROC)ptr))

int
__gnat_backtrace''', '''#define IS_BAD_PTR(ptr) (IsBadCodePtr((FARPROC)ptr))

#if defined (__aarch64__)
#define CONTEXT_PC(c) ((c).Pc)
#define LEAVE_LEAF(c) ((c).Pc = (c).Lr)
#define CALL_SIZE 4
#else
#define CONTEXT_PC(c) ((c).Rip)
#define LEAVE_LEAF(c) ((c).Rip = *(ULONG64 *) (c).Rsp, (c).Rsp += 8)
#define CALL_SIZE 2
#endif

int
__gnat_backtrace'''),
   ('	(context.Rip, &ImageBase, &history);', '	(CONTEXT_PC (context), &ImageBase, &history);'),
   ('''	  context.Rip = *(ULONG64 *) context.Rsp;
	  context.Rsp += 8;
	}
      else''', '''	  ULONG64 before = CONTEXT_PC (context);

	  LEAVE_LEAF (context);
	  if (CONTEXT_PC (context) == before)
	    break;
	}
      else'''),
   ('	  if (IS_BAD_PTR(context.Rip))', '	  if (IS_BAD_PTR(CONTEXT_PC (context)))'),
   ('	  RtlVirtualUnwind (0, ImageBase, context.Rip, RuntimeFunction,', '	  RtlVirtualUnwind (0, ImageBase, CONTEXT_PC (context), RuntimeFunction,'),
   ('      if (context.Rip == 0)\n', '      if (CONTEXT_PC (context) == 0)\n'),
   ('''      if ((void *)context.Rip >= exclude_min
	  && (void *)context.Rip <= exclude_max)''', '''      if ((void *)CONTEXT_PC (context) >= exclude_min
	  && (void *)CONTEXT_PC (context) <= exclude_max)'''),
   ('      array[i++] = (void *)(context.Rip - 2);', '      array[i++] = (void *)(CONTEXT_PC (context) - CALL_SIZE);'))
