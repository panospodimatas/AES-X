# third.py - the C libraries gxPascal's run time carries (lang\src\third): their sources and flags per target
#
# SPDX-License-Identifier: GPL-2.0-or-later
#
# zlib-ng (the zlib, zstream and zipper units) and SQLite (the sqlite3 unit) are compiled with their own flags and
# their objects put into libnprt.a, so a program links only what it uses and no link command names them.
# linux\cross.py, web\build.py and tos\build.py call groups(); lang\build.ps1 has the same list for Windows.

import glob
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ZLIB = os.path.join(HERE, 'zlib-ng')
SQLITE = os.path.join(HERE, 'sqlite')


def groups(target):
    """[(name, sources, flags)] for TARGET: 'windows', 'linux' (the Linux, BSD and GemX kits), 'web' or 'tos'"""
    z = sorted(glob.glob(os.path.join(ZLIB, '*.c'))) + sorted(glob.glob(os.path.join(ZLIB, 'arch', 'generic', '*.c')))
    z = [s for s in z if os.path.basename(s) != 'cpu_features.c']    # (no run-time CPU detection: plain C only)
    zf = ['-I' + ZLIB, '-DZLIB_COMPAT', '-DDISABLE_RUNTIME_CPU_DETECTION', '-DWITH_ALL_FALLBACKS', '-w']
    if target == 'linux':                   # (unistd.h: gzlib.c's lseek on the BSDs; HAVE_UNISTD_H: z_off_t is off_t, as
        zf += ['-include', 'unistd.h', '-DHAVE_UNISTD_H']   # zlib.pas's coff_t, and not a long)
    z.append(os.path.join(HERE, 'zoffcheck.c'))             # (stops the build where the two differ)
    out = [('zlib', z, zf)]
    if target != 'tos':                     # (SQLite isn't built for Atari TOS)
        out.append(('sqlite', [os.path.join(SQLITE, 'sqlite3.c')],
                    ['-DSQLITE_THREADSAFE=%d' % (0 if target == 'web' else 1), '-DSQLITE_OMIT_LOAD_EXTENSION', '-w']))
    return out
