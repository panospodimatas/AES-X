# GNAT's environment variables on Windows: read and set as UTF-16, given to Ada in the current code page (UTF-8 by
# default) like file names and arguments. They were read and set as ANSI, so a Greek PATH was lost.
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1', newline='').read()
def r(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a)
    s = s.replace(a, b)
r("""#if defined (__MINGW32__)
#include <stdlib.h>
#endif
""", """#if defined (__MINGW32__)
#include <stdlib.h>
#include <wchar.h>
#include "mingw32.h"

/* The environment in the current code page, as file names and arguments are.
   The table that __gnat_environ gives and the value that __gnat_getenv gives
   are good until this thread's next call; Ada copies them at once.  */

static __thread char *env_value = NULL;
static __thread char **env_table = NULL;

static char *
env_to_ada (const wchar_t *w)
{
  int len = WideCharToMultiByte
    (__gnat_current_codepage, 0, w, -1, NULL, 0, NULL, NULL);
  char *s = (char *) xmalloc (len + 1);

  s[0] = 0;
  WideCharToMultiByte
    (__gnat_current_codepage, 0, w, -1, s, len, NULL, NULL);
  return s;
}

static wchar_t *
env_from_ada (const char *s)
{
  int len = MultiByteToWideChar (__gnat_current_codepage, 0, s, -1, NULL, 0);
  wchar_t *w = (wchar_t *) xmalloc ((len + 1) * sizeof (wchar_t));

  w[0] = 0;
  MultiByteToWideChar (__gnat_current_codepage, 0, s, -1, w, len);
  return w;
}

static void
env_put (const char *expression)
{
  wchar_t *w = env_from_ada (expression);

  _wputenv (w);
  free (w);
}
#endif
""")
r("""  *value = getenv (name);
  if (!*value)""", """#if defined (__MINGW32__)
  wchar_t *wname = env_from_ada (name);
  wchar_t *wvalue = _wgetenv (wname);

  free (wname);
  free (env_value);
  env_value = wvalue ? env_to_ada (wvalue) : NULL;
  *value = env_value;
#else
  *value = getenv (name);
#endif
  if (!*value)""")
r("""  sprintf (expression, "%s=%s", name, value);
  putenv (expression);
""", """  sprintf (expression, "%s=%s", name, value);
#if defined (__MINGW32__)
  env_put (expression);
#else
  putenv (expression);
#endif
""")
r("""  return _environ;
#elif defined (__sun__)""", """  int count = 0;
  int k;

  /* _wenviron is NULL until the first wide call.  */
  if (_wenviron == NULL)
    _wgetenv (L"PATH");

  if (env_table != NULL)
    {
      for (k = 0; env_table[k] != NULL; k++)
	free (env_table[k]);
      free (env_table);
    }

  if (_wenviron != NULL)
    while (_wenviron[count] != NULL)
      count++;

  env_table = (char **) xmalloc ((count + 1) * sizeof (char *));
  for (k = 0; k < count; k++)
    env_table[k] = env_to_ada (_wenviron[k]);
  env_table[count] = NULL;
  return env_table;
#elif defined (__sun__)""")
r("""  sprintf (expression, "%s=", name);
  putenv (expression);""", """  sprintf (expression, "%s=", name);
  env_put (expression);""")
r("""void __gnat_clearenv (void)
{
#if defined (__sun__) \\""", """void __gnat_clearenv (void)
{
#if defined (__MINGW32__)
  /* The table is a copy: go through it once.  A name can begin with '=' (the
     shell's "=C:=C:\\\\dir"); such entries cannot be unset.  */
  char **env = __gnat_environ ();
  int k;

  for (k = 0; env[k] != NULL; k++)
    {
      char *eq = strchr (env[k], '=');

      if (eq != NULL && eq != env[k])
	{
	  *eq = 0;
	  __gnat_unsetenv (env[k]);
	}
    }
#elif defined (__sun__) \\""")
open(p, 'w', encoding='latin-1', newline='').write(s)
