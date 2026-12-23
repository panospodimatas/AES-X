# GNAT's Spawn on Windows: arguments that are not ASCII reached the program garbled (UTF-8 bytes taken as ANSI)
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1', newline='').read()
a = "  status = spawnvp (P_WAIT, args_0, (char ** const)args);\n"
assert s.count(a) == 1
s = s.replace(a, """#if defined (_UNICODE)
  {
    /* The arguments are in the current code page (UTF-8 by default), not in
       ANSI, which spawnvp takes them to be: pass them in UTF-16.  */
    int argc = 0;
    int k;
    TCHAR *wcommand;
    TCHAR **wargs;
    size_t len = strlen (args_0) + 1;

    while (args[argc])
      argc++;

    wcommand = (TCHAR *) xmalloc (len * sizeof (TCHAR));
    S2WSC (wcommand, args_0, len);
    wargs = (TCHAR **) xmalloc ((argc + 1) * sizeof (TCHAR *));

    for (k = 0; k < argc; k++)
      {
	len = strlen (args[k]) + 1;
	wargs[k] = (TCHAR *) xmalloc (len * sizeof (TCHAR));
	S2WSC (wargs[k], args[k], len);
      }
    wargs[argc] = NULL;

    status = _wspawnvp (P_WAIT, wcommand, (const TCHAR * const *) wargs);

    for (k = 0; k < argc; k++)
      free (wargs[k]);
    free (wargs);
    free (wcommand);
  }
#else
""" + a + "#endif\n")
open(p, 'w', encoding='latin-1', newline='').write(s)
