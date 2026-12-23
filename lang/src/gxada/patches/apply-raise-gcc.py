import sys
p = sys.argv[1]
s = open(p, encoding='latin-1', newline='').read()
a = "/* From unwind-seh.c.  */\n"
assert s.count(a) == 1 and '__clang__' not in s
s = s.replace(a, """#if defined (__clang__)
/* Clang's unwind.h, unlike GCC's, does not declare it.  */
extern EXCEPTION_DISPOSITION _GCC_specific_handler (PEXCEPTION_RECORD, void *,
						    PCONTEXT,
						    PDISPATCHER_CONTEXT,
						    _Unwind_Personality_Fn);
#endif

""" + a)
open(p, 'w', encoding='latin-1', newline='').write(s)
