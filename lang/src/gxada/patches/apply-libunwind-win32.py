# 32-bit Windows: LLVM's unwinder asks Windows for the list of all modules for each frame it passes (138 microseconds for
# a small exception, x64: 2).  The program's own module, where the unwinder itself is, is now looked at first.
# And its search for the function of an address (used where the program has no index of them: Windows) left out a function's
# first byte.  No call returns there, but a stack overflow at a function's first "push" is there: the exception passed
# every handler.
#   apply-libunwind-win32.py LIBUNWIND_SRC     (a copy of LLVM's libunwind/src; build-rts.py makes and compiles it)
import sys
p = sys.argv[1] + '/AddressSpace.hpp'
s = open(p, encoding='utf-8', newline='').read()


def ed(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)


ed('''  if (!EnumProcessModules(process, mods, sizeof(mods), &needed)) {''',
   '''  // First the module that this code is in, then (once more) all of them.
  mods[0] = (HMODULE)&__ImageBase;
  needed = sizeof(HMODULE);
search:
  for (unsigned i = 0; i < (needed / sizeof(HMODULE)); i++) {
    if (sectionsOfModule(mods[i], targetAddr, info))
      return true;
  }
  if (all)
    return false;
  all = true;
  if (!EnumProcessModules(process, mods, sizeof(mods), &needed)) {''')
a = s.index('  for (unsigned i = 0; i < (needed / sizeof(HMODULE)); i++) {\n    PIMAGE_DOS_HEADER')
b = s.index('#elif defined(_LIBUNWIND_SUPPORT_SEH_UNWIND) && defined(_WIN32)', a)
s = s[:a] + '  goto search;\n' + s[b:]
ed('''inline bool LocalAddressSpace::findUnwindSections(''', '''#if defined(_LIBUNWIND_SUPPORT_DWARF_UNWIND) && defined(_WIN32)
extern "C" IMAGE_DOS_HEADER __ImageBase;

static bool sectionsOfModule(HMODULE mod, uintptr_t targetAddr,
                             UnwindInfoSections &info) {
  PIMAGE_DOS_HEADER pidh = (PIMAGE_DOS_HEADER)mod;
  PIMAGE_NT_HEADERS pinh = (PIMAGE_NT_HEADERS)((BYTE *)pidh + pidh->e_lfanew);
  PIMAGE_FILE_HEADER pifh = (PIMAGE_FILE_HEADER)&pinh->FileHeader;
  PIMAGE_SECTION_HEADER pish = IMAGE_FIRST_SECTION(pinh);
  bool found_obj = false;
  bool found_hdr = false;

  info.dso_base = (uintptr_t)mod;
  for (unsigned j = 0; j < pifh->NumberOfSections; j++, pish++) {
    uintptr_t begin = pish->VirtualAddress + (uintptr_t)mod;
    uintptr_t end = begin + pish->Misc.VirtualSize;
    if (!strncmp((const char *)pish->Name, ".text", IMAGE_SIZEOF_SHORT_NAME)) {
      if (targetAddr >= begin && targetAddr < end)
        found_obj = true;
    } else if (!strncmp((const char *)pish->Name, ".eh_frame",
                        IMAGE_SIZEOF_SHORT_NAME)) {
      info.dwarf_section = begin;
      info.dwarf_section_length = pish->Misc.VirtualSize;
      found_hdr = true;
    }
    if (found_obj && found_hdr)
      return true;
  }
  return false;
}
#endif

inline bool LocalAddressSpace::findUnwindSections(''')
ed('''  HANDLE process = GetCurrentProcess();
  DWORD needed;''', '''  HANDLE process = GetCurrentProcess();
  DWORD needed;
  bool all = false;''')
open(p, 'w', encoding='utf-8', newline='').write(s)
p = sys.argv[1] + '/DwarfParser.hpp'
s = open(p, encoding='utf-8', newline='').read()
ed('if ((pcStart < pc) && (pc <= pcStart + pcRange)) {', 'if ((pcStart <= pc) && (pc < pcStart + pcRange)) {')
open(p, 'w', encoding='utf-8', newline='').write(s)
