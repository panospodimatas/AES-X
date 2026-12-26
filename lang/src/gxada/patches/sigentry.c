/* Part of gxAda's run-time library, under GNAT's own terms for it: the GNU General Public License as published by the Free
   Software Foundation, version 3 or (at your option) any later version, without any warranty.  As a special exception
   under Section 7 of GPL version 3, you are granted additional permissions described in the GCC Runtime Library
   Exception, version 3.1, as published by the Free Software Foundation.  */

/* The way from a signal's handler back to the code that failed, for the unwinder: an exception raised in the handler
   (Storage_Error, Constraint_Error) must reach the handlers of the interrupted code.  Between the two is the frame the
   system made for the signal.  glibc's return function describes it, and LLVM's unwinder knows Linux's by itself on
   AArch64 and 64-bit RISC-V (it takes the 32-bit one's for the same); with musl (GemX) on x86, ARM and 32-bit RISC-V,
   and on FreeBSD on ARM and RISC-V, nothing does.  There the system calls the function below, whose
   unwind information says that its caller is the interrupted code, with the registers of the signal's context: as
   GNAT's sigtramp does for Android and VxWorks.  NetBSD on ARM, the one NetBSD with an unwinder like LLVM's (in its C
   library), is the same with DWARF's tables.

   LLVM's unwinder (GemX, FreeBSD, NetBSD on ARM) also takes every address for a call's return address, and looks up the
   byte before it.  A signal's address is that of the instruction that failed: right after the prologue's "make room on the stack" it
   would use the description from before it, and read a stack overflow's guard page.  So the address is moved by one.

   __gnat_signal_entry gives the address to install for a handler: the handler itself where nothing is needed.  */
#include <stddef.h>

#if defined (__arm__) && (defined (__linux__) || defined (__FreeBSD__))
/* ARM's unwind tables describe a function after its prologue only, and a stack that overflows most often does so in a
   function's first instruction, the push of LR and others.  Nothing has changed by then: it is as if the call had
   failed, so the context gets the call's return address.  1 if so: the address then is not to be moved any more.  */
#include <signal.h>
#include <ucontext.h>
#if defined (__linux__)
#define ARM_PC(c) (c)->uc_mcontext.arm_pc
#define ARM_LR(c) (c)->uc_mcontext.arm_lr
#define ARM_CPSR(c) (c)->uc_mcontext.arm_cpsr
#else
#define ARM_PC(c) (c)->uc_mcontext.__gregs[_REG_PC]
#define ARM_LR(c) (c)->uc_mcontext.__gregs[_REG_LR]
#define ARM_CPSR(c) (c)->uc_mcontext.__gregs[_REG_CPSR]
#endif

static int
__gnat_at_first_push (void *context)
{
  ucontext_t *c = (ucontext_t *) context;
  const unsigned short *p = (const unsigned short *) (ARM_PC (c) & ~1u);
  unsigned int code;

  if (p == NULL || ((unsigned int) p & 0xfff) == 0xffe)
    return 0;
  if ((unsigned int) p == (ARM_LR (c) & ~1u))
    return 0;			/* a call to an address that is not code */
  code = p[0] | (unsigned int) p[1] << 16;
  if (ARM_CPSR (c) & 0x20)	/* Thumb: push {..., lr}, push.w {..., lr} */
    {
      if ((p[0] & 0xff00) != 0xb500 && !(p[0] == 0xe92d && (p[1] & 0x4000)))
	return 0;
    }
  else if ((code & 0xffff4000) != 0xe92d4000 && code != 0xe52de004)
    return 0;			/* push {..., lr}, push {lr} */
  ARM_PC (c) = ARM_LR (c) & ~1u;
  if (ARM_LR (c) & 1)
    ARM_CPSR (c) |= 0x20;
  else
    ARM_CPSR (c) &= ~0x20u;
  return 1;
}
#endif

#if defined (__linux__)
#include <features.h>
#ifndef __GLIBC__
#define MOVES_ADDRESS 1
#if defined (__x86_64__) || defined (__i386__) || defined (__arm__) || (defined (__riscv) && __riscv_xlen == 32)
#define NEEDS_ENTRY 1
#endif
#elif defined (__arm__)
#define MOVES_ADDRESS 1		/* (libgcc's unwinder: for the first push; init.c's own adjustment is not compiled) */
#endif
#elif defined (__FreeBSD__)
#define MOVES_ADDRESS 1
#if defined (__aarch64__) || defined (__arm__) || defined (__riscv)
#define NEEDS_ENTRY 1
#endif
#elif defined (__NetBSD__) && defined (__arm__)
#define MOVES_ADDRESS 1
#define NEEDS_ENTRY 1
#endif

#ifdef MOVES_ADDRESS
#include <signal.h>
#include <ucontext.h>

#if defined (__linux__)
#if defined (__x86_64__)
#define PC(c) (c)->uc_mcontext.gregs[REG_RIP]
#elif defined (__i386__)
#define PC(c) (c)->uc_mcontext.gregs[REG_EIP]
#elif defined (__arm__)
#define PC(c) (c)->uc_mcontext.arm_pc
#elif defined (__aarch64__)
#define PC(c) (c)->uc_mcontext.pc
#elif defined (__riscv)
#define PC(c) (c)->uc_mcontext.__gregs[0]
#endif
#elif defined (__x86_64__)
#define PC(c) (c)->uc_mcontext.mc_rip
#elif defined (__i386__)
#define PC(c) (c)->uc_mcontext.mc_eip
#elif defined (__arm__)		/* (NetBSD's too) */
#define PC(c) (c)->uc_mcontext.__gregs[_REG_PC]
#elif defined (__aarch64__)
#define PC(c) (c)->uc_mcontext.mc_gpregs.gp_elr
#elif defined (__riscv)
#define PC(c) (c)->uc_mcontext.mc_gpregs.gp_sepc
#endif
#if !defined (__arm__)
#define STEP 1
#else
#define STEP 2			/* (an odd address would be Thumb's) */
#endif

typedef void (*handler_type) (int, void *, void *);
static handler_type handler;

/* (called by the system, or from the assembler below; the context is not returned to: every handler raises) */
__attribute__ ((used, visibility ("hidden"))) void
__gnat_signal_entry_handler (int signo, void *info, void *context)
{
#if defined (__arm__) && !defined (__NetBSD__)
  if (!__gnat_at_first_push (context))
#endif
    PC ((ucontext_t *) context) += STEP;
  handler (signo, info, context);
}

#ifdef NEEDS_ENTRY
extern void __gnat_signal_entry_code (void) __attribute__ ((visibility ("hidden")));

#if defined (__x86_64__)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 40, "ucontext_t");
/* The context, in RBX during the call, plus 40: R8 to R15, RDI, RSI, RBP, RBX, RDX, RAX, RCX, RSP, RIP */
__asm__ (".text\n\t.p2align 4\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,@function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_def_cfa 3, 40\n"
	 "\t.cfi_offset 8, 0\n\t.cfi_offset 9, 8\n\t.cfi_offset 10, 16\n\t.cfi_offset 11, 24\n"
	 "\t.cfi_offset 12, 32\n\t.cfi_offset 13, 40\n\t.cfi_offset 14, 48\n\t.cfi_offset 15, 56\n"
	 "\t.cfi_offset 5, 64\n\t.cfi_offset 4, 72\n\t.cfi_offset 6, 80\n\t.cfi_offset 3, 88\n"
	 "\t.cfi_offset 1, 96\n\t.cfi_offset 0, 104\n\t.cfi_offset 2, 112\n\t.cfi_offset 7, 120\n\t.cfi_offset 16, 128\n"
	 "\tpushq %rbx\n\tmovq %rdx, %rbx\n\tcall __gnat_signal_entry_handler\n\tpopq %rbx\n\tret\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#elif defined (__i386__)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 20, "ucontext_t");
/* The context, in EBX, plus 20: GS, FS, ES, DS, EDI, ESI, EBP, ESP, EBX, EDX, ECX, EAX, two more, EIP */
__asm__ (".text\n\t.p2align 4\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,@function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_def_cfa 3, 20\n"
	 "\t.cfi_offset 7, 16\n\t.cfi_offset 6, 20\n\t.cfi_offset 5, 24\n\t.cfi_offset 4, 28\n"
	 "\t.cfi_offset 3, 32\n\t.cfi_offset 2, 36\n\t.cfi_offset 1, 40\n\t.cfi_offset 0, 44\n\t.cfi_offset 8, 56\n"
	 "\tpushl %ebx\n\tsubl $24, %esp\n\tmovl 40(%esp), %ebx\n\tmovl %ebx, 8(%esp)\n"
	 "\tmovl 36(%esp), %eax\n\tmovl %eax, 4(%esp)\n\tmovl 32(%esp), %eax\n\tmovl %eax, (%esp)\n"
	 "\tcall __gnat_signal_entry_handler\n\taddl $24, %esp\n\tpopl %ebx\n\tret\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#elif defined (__aarch64__)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 16, "ucontext_t");
_Static_assert (offsetof (mcontext_t, mc_gpregs.gp_elr) == 256, "mcontext_t");
/* The context, in X19, plus 16: X0 to X30, SP, the address (DWARF's register 32) */
__asm__ (".text\n\t.p2align 4\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,@function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_return_column 32\n\t.cfi_def_cfa 19, 16\n"
	 "\t.irp r,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32\n"
	 "\t.cfi_offset \\r, 8 * \\r\n\t.endr\n"
	 "\tstp x19, x30, [sp, #-16]!\n\tmov x19, x2\n\tbl __gnat_signal_entry_handler\n"
	 "\tldp x19, x30, [sp], #16\n\tret\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#elif defined (__riscv) && defined (__linux__)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 160, "ucontext_t");
/* The context, in S1, plus 160: the address (as column 64), X1 to X31 */
__asm__ (".text\n\t.p2align 4\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,@function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_return_column 64\n\t.cfi_def_cfa 9, 160\n"
	 "\t.irp r,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31\n"
	 "\t.cfi_offset \\r, 4 * \\r\n\t.endr\n\t.cfi_offset 64, 0\n"
	 "\taddi sp, sp, -16\n\tsw ra, 12(sp)\n\tsw s1, 8(sp)\n\tmv s1, a2\n\tcall __gnat_signal_entry_handler\n"
	 "\tlw s1, 8(sp)\n\tlw ra, 12(sp)\n\taddi sp, sp, 16\n\tret\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#elif defined (__riscv)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 16, "ucontext_t");
_Static_assert (offsetof (mcontext_t, mc_gpregs.gp_sepc) == 248, "mcontext_t");
/* The context, in S1, plus 16: RA, SP, GP, TP, T0 to T6, S0 to S11, A0 to A7, the address (as column 64) */
__asm__ (".text\n\t.p2align 4\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,@function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_return_column 64\n\t.cfi_def_cfa 9, 16\n"
	 "\t.cfi_offset 1, 0\n\t.cfi_offset 2, 8\n\t.cfi_offset 3, 16\n\t.cfi_offset 4, 24\n"
	 "\t.cfi_offset 5, 32\n\t.cfi_offset 6, 40\n\t.cfi_offset 7, 48\n"
	 "\t.irp r,28,29,30,31\n\t.cfi_offset \\r, 56 + 8 * (\\r - 28)\n\t.endr\n"
	 "\t.cfi_offset 8, 88\n\t.cfi_offset 9, 96\n"
	 "\t.irp r,18,19,20,21,22,23,24,25,26,27\n\t.cfi_offset \\r, 104 + 8 * (\\r - 18)\n\t.endr\n"
	 "\t.irp r,10,11,12,13,14,15,16,17\n\t.cfi_offset \\r, 184 + 8 * (\\r - 10)\n\t.endr\n"
	 "\t.cfi_offset 64, 248\n"
	 "\taddi sp, sp, -16\n\tsd ra, 8(sp)\n\tsd s1, 0(sp)\n\tmv s1, a2\n\tcall __gnat_signal_entry_handler\n"
	 "\tld s1, 0(sp)\n\tld ra, 8(sp)\n\taddi sp, sp, 16\n\tret\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#elif defined (__NetBSD__)
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 40, "ucontext_t");
_Static_assert (_REG_PC == 15, "mcontext_t");
/* The context, in R4, plus 40: R0 to R15.  This unwinder gives the stack pointer the frame's address after the registers,
   so that address is the interrupted code's stack pointer (DW_CFA_def_cfa_expression: what is at R4 + 92), and the
   registers are found from R4 (DW_CFA_expression) */
__asm__ (".text\n\t.p2align 2\n\t.arm\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,%function\n__gnat_signal_entry_code:\n"
	 "\t.cfi_startproc\n\t.cfi_signal_frame\n\t.cfi_return_column 15\n"
	 "\t.cfi_escape 0x0f, 4, 0x74, 0x80 + 92, 0, 0x06\n"
	 "\t.irp r,0,1,2,3,4,5,6,7,8,9,10,11,12,14,15\n\t.cfi_escape 0x10, \\r, 3, 0x74, 0x80 + 40 + 4 * \\r, 0\n\t.endr\n"
	 "\tpush {r4, lr}\n\tmov r4, r2\n\tbl __gnat_signal_entry_handler\n\tpop {r4, lr}\n\tbx lr\n"
	 "\t.cfi_endproc\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#else
#ifdef __linux__
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 20, "ucontext_t");
#define PAD "32"
#else
_Static_assert (offsetof (ucontext_t, uc_mcontext) == 16, "ucontext_t");
#define PAD "16"
#endif
/* EHABI's directives are undone from the last to the first: R2 from the stack, the stack pointer from it, plus the
   signal mask before the registers (Linux: the other things there), then R0 to R15 */
__asm__ (".text\n\t.p2align 2\n\t.arm\n\t.hidden __gnat_signal_entry_code\n\t.globl __gnat_signal_entry_code\n"
	 "\t.type __gnat_signal_entry_code,%function\n__gnat_signal_entry_code:\n"
	 "\t.fnstart\n\tpush {r2, r3, r4, lr}\n"
	 "\t.save {r0-r15}\n\t.pad #" PAD "\n\t.movsp r2\n\t.save {r2}\n"
	 "\tbl __gnat_signal_entry_handler\n\tpop {r2, r3, r4, lr}\n\tbx lr\n"
	 "\t.fnend\n\t.size __gnat_signal_entry_code, .-__gnat_signal_entry_code\n");
#endif
#else
#define __gnat_signal_entry_code __gnat_signal_entry_handler
#endif

/* (the handlers installed one after the other, the C one and then the tasking library's, do the same) */
void *
__gnat_signal_entry (void *new_handler)
{
  handler = (handler_type) new_handler;
  return (void *) __gnat_signal_entry_code;
}
#else
void *
__gnat_signal_entry (void *handler)
{
  return handler;
}
#endif
