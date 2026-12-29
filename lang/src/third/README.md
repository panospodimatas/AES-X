# Third-party C sources

Copied unchanged from GemX's package tree (`D:\claudelocal\gemx\src\pkg`) on 2026-12-23, with the user's yes, for
gxPascal's `zlib`/`zstream`/`zipper` and `sqlite3` units (`doc\pascal-libs-plan.md`) and gxBasic's Database
(`doc\a13-plan.md`, V6). Built into the run times for every target, so programs need no system library, and a program
links only what it uses. zlib-ng's objects go into `libnprt.a`: `third.py` lists its sources and flags for
`linux\cross.py`, `web\build.py` and `tos\build.py`; `lang\build.ps1` has the same list for Windows.

| Folder | What | Version | Licence |
| --- | --- | --- | --- |
| `zlib-ng` | zlib-ng, zlib's API (`ZLIB_COMPAT`) | 2.3.3 | zlib licence (`zlib-ng\LICENSE.md`) |
| `sqlite` | SQLite's amalgamation | 3.55.0 | public domain (`sqlite\README.txt`) |

## zlib-ng

Only the portable part: the top-level sources and `arch\generic` (no SIMD code). Four headers are made from
zlib-ng's CMake templates, with no symbol prefix: `zlib.h`, `zconf.h` and `gzread_mangle.h` (`@ZLIB_SYMBOL_PREFIX@`
taken out), and `zlib_name_mangling.h` (zlib-ng's `zlib_name_mangling.h.empty`).

Build every `.c` and `arch\generic\*.c` except `cpu_features.c`, with:

    -DZLIB_COMPAT -DDISABLE_RUNTIME_CPU_DETECTION -DWITH_ALL_FALLBACKS -I<zlib-ng>

## SQLite

`sqlite3.c` alone, which `lang\src\gxrt\gxsqlite.c` includes: it goes into `libgxrt.a`, that both gxBasic's and
gxPascal's programs link. Its settings are in that file: `SQLITE_THREADSAFE` 1 (0 on the web, which has no threads),
`SQLITE_OMIT_LOAD_EXTENSION`, `SQLITE_ENABLE_COLUMN_METADATA`. Not built for Atari TOS.
