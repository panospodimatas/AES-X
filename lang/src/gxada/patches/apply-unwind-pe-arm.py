# 32-bit ARM's exception interface (EHABI): it has its own types for three of unwind-pe.h's (unwind-arm-common.h), and a
# handler's exception is in the table as an offset to the address of its address (relocation R_ARM_TARGET2).   apply-unwind-pe-arm.py LLVM_INTERFACE
import sys
p = sys.argv[1] + '/include/unwind-pe.h'
s = open(p, encoding='latin-1', newline='').read()
a = '''typedef uint64_t _Unwind_Exception_Class;

typedef intptr_t _sleb128_t;
typedef uintptr_t _uleb128_t;
'''
assert s.count(a) == 1 and '__ARM_EABI_UNWINDER__' not in s
open(p, 'w', encoding='latin-1', newline='').write(s.replace(a, '#ifndef __ARM_EABI_UNWINDER__\n' + a + '#endif\n'))

p = sys.argv[1] + '/gnat_src/raise-gcc.c'
s = open(p, encoding='latin-1', newline='').read()
a = '''  filter *= size_of_encoded_value (region->ttype_encoding);
'''
assert s.count(a) == 1
open(p, 'w', encoding='latin-1', newline='').write(s.replace(a, a + '''#if defined (__ARM_EABI_UNWINDER__) && defined (__clang__)
  if (region->ttype_encoding == DW_EH_PE_absptr)
    return _Unwind_decode_typeinfo_ptr
	     (0, (_Unwind_Word) (region->ttype_table - filter));
#endif
'''))
