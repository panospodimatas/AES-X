/* Part of gxAda's run-time library, under GNAT's own terms for it: the GNU General Public License as published by the Free
   Software Foundation, version 3 or (at your option) any later version, without any warranty.  As a special exception
   under Section 7 of GPL version 3, you are granted additional permissions described in the GCC Runtime Library
   Exception, version 3.1, as published by the Free Software Foundation.  */

/* Makes a trampoline on the stack executable: the few instructions with which a nested procedure given to C as a callback
   finds its surroundings.  The compiler calls this after writing one.  libgcc's function of this name does nothing on
   Linux (GCC's linker marks the whole stack executable instead, which lld does not): this one, found first, opens just
   the pages the trampoline is on, and only programs that need it have it.  Windows has libgcc's or compiler-rt's.  */
#ifndef _WIN32
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#define TRAMPOLINE_SIZE 72 /* GNAT-LLVM's Make_Trampoline */

extern void __gnat_raise_program_error (const char *file, int line)
  __attribute__ ((noreturn));

#ifdef __NetBSD__
/* NetBSD lets no memory become executable (PaX MPROTECT) unless the program's file says so: what paxctl +m writes.  */
__asm__ (".pushsection .note.netbsd.pax,\"a\",%note\n"
	 "\t.p2align 2\n\t.long 4, 4, 3\n\t.asciz \"PaX\"\n\t.long 2\n"
	 "\t.popsection\n");
#endif

void
__enable_execute_stack (void *address)
{
  uintptr_t page = (uintptr_t) sysconf (_SC_PAGESIZE);
  uintptr_t first = (uintptr_t) address & -page;
  uintptr_t end = ((uintptr_t) address + TRAMPOLINE_SIZE + page - 1) & -page;

  if (mprotect ((void *) first, end - first,
		PROT_READ | PROT_WRITE | PROT_EXEC) != 0)
    __gnat_raise_program_error ("trampexec.c", __LINE__);
}
#endif
