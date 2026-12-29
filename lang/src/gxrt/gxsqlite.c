/*
 * AES-X
 * gxrt: SQLite (lang\src\third\sqlite, public domain), for gxBasic's Database (A13 V6, gxdb.c) and gxPascal's sqlite3
 * unit: compiled here with its own settings, so that whatever builds gxrt has it; a program links it only when it
 * uses it. Atari TOS has none.
 */

#if !defined(__atarist__) && !defined(__MINT__)

#if defined(__clang__)
#pragma clang diagnostic ignored "-Weverything"
#endif

#if defined(__EMSCRIPTEN__)
#define SQLITE_THREADSAFE 0
#else
#define SQLITE_THREADSAFE 1
#endif
#define SQLITE_OMIT_LOAD_EXTENSION
#define SQLITE_ENABLE_COLUMN_METADATA /* (which table a Recordset's column is of) */

#if defined(__ELF__)
#define SQLITE_API __attribute__((visibility("hidden"))) /* (the program's alone: no library's of the system) */
#endif
#include "../third/sqlite/sqlite3.c"

#else

typedef int i_nosqlite;

#endif
