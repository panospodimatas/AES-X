unit sqlite3;

{ gxPascal's RTL: Free Pascal's sqlite3 unit -- SQLite's C API (sqlite3_open, sqlite3_prepare_v2, sqlite3_step,
  sqlite3_column_* ...) with Free Pascal's names for its types, callbacks and constants, so that programs written
  for Free Pascal compile unchanged. Declared from SQLite's own sqlite3.h (3.55.0, public domain); Free Pascal's
  unit was read for its names only.

  SQLite is part of gxPascal's run time (nprt, linked when this unit is used): there is no sqlite3.dll or
  libsqlite3.so to find, and the C functions are declared here without a library. It is built thread-safe
  (SQLITE_THREADSAFE=1) on Windows, Linux, BSD and GemX, single-threaded on the web page, and without
  extension loading (SQLITE_OMIT_LOAD_EXTENSION). There is no SQLite for the Atari (TOS): a program that uses
  this unit doesn't link there.

  Where Free Pascal's unit names something this SQLite doesn't have, the routine is ours, in Pascal:
  sqlite3_version (Free Pascal's own); sqlite3_column_database_name, _table_name, _origin_name (and their 16
  forms: SQLITE_ENABLE_COLUMN_METADATA is off) give nil; sqlite3_load_extension and sqlite3_enable_load_extension
  give SQLITE_ERROR; sqlite3_key, _key_v2, _rekey, _rekey_v2 (SQLite's paid encryption) give SQLITE_ERROR;
  sqlite3_mutex_held and _notheld (debug builds only) give 1; sqlite3_unlock_notify (no shared-cache locks
  here) calls back at once, as SQLite does for a connection that isn't blocked; sqlite3_mutex_ente (Free
  Pascal's spelling) is sqlite3_mutex_enter.

  C's "..." functions -- sqlite3_config, sqlite3_db_config, sqlite3_log, sqlite3_test_control -- are overloads
  here (gxPascal has no varargs): sqlite3_config(op), (op, int), (op, pointer), (op, pointer, pointer),
  (op, int, int), (op, pointer, int, int); sqlite3_db_config(db, op), (db, op, pointer), (db, op, int, pint),
  (db, op, pointer, int, int); sqlite3_log(code, text) logs the text as it is (no % formatting);
  sqlite3_test_control(op, [integers and pointers]). Integer and pointer arguments only.

  SQLITE_STATIC is nil and SQLITE_TRANSIENT Pointer(-1), as in Free Pascal: both go where a
  sqlite3_destructor_type is asked for (sqlite3_bind_text(st, 1, PChar(S), -1, SQLITE_TRANSIENT)). }

{$MODE OBJFPC}
{$H+}
{$PACKRECORDS C}

interface

uses
  ctypes;

const
{$IFDEF WINDOWS}
  Sqlite3Lib = 'sqlite3.dll';
{$ELSE}
  Sqlite3Lib = 'libsqlite3.so';
{$ENDIF}

type
  { (System has PPAnsiChar, not these two) }
  pppansichar = ^ppansichar;
  ppwidechar = ^pwidechar;

  ppsqlite3 = ^psqlite3;
  psqlite3 = ^_sqlite3;
  _sqlite3 = record end;

  sqlite3_destructor_type = procedure(user: pointer); cdecl;

const
  SQLITE_STATIC = nil;
  SQLITE_TRANSIENT = pointer(-1);

type
  psqlite_int64 = ^sqlite_int64;
  sqlite_int64 = Int64;
  psqlite_uint64 = ^sqlite_uint64;
  sqlite_uint64 = QWord;
  psqlite3_int64 = ^sqlite3_int64;
  sqlite3_int64 = sqlite_int64;
  psqlite3_uint64 = ^sqlite3_uint64;
  sqlite3_uint64 = sqlite_uint64;

  sqlite3_callback = function(user: pointer; cols: cint; values, name: ppansichar): cint; cdecl;

  ppsqlite3_stmt = ^psqlite3_stmt;
  psqlite3_stmt = ^sqlite3_stmt;
  sqlite3_stmt = record end;

  ppsqlite3_value = ^psqlite3_value;
  psqlite3_value = ^sqlite3_value;
  sqlite3_value = record end;

  psqlite3_context = ^sqlite3_context;
  sqlite3_context = record end;

  psqlite3_mutex = ^sqlite3_mutex;
  sqlite3_mutex = record end;

  ppsqlite3_blob = ^psqlite3_blob;
  psqlite3_blob = ^sqlite3_blob;
  sqlite3_blob = record end;

  psqlite3backup = Pointer;

  { files and file systems (VFS) }
  psqlite3_io_methods = ^sqlite3_io_methods;
  psqlite3_file = ^sqlite3_file;
  sqlite3_file = record
    pMethods: psqlite3_io_methods;
  end;

  sqlite3_io_methods = record
    iVersion: cint;
    Close: function(f: psqlite3_file): cint; cdecl;
    Read: function(f: psqlite3_file; addr: pointer; iAmt: cint; iOfst: sqlite3_int64): cint; cdecl;
    Write: function(f: psqlite3_file; addr: pointer; iAmt: cint; iOfst: sqlite3_int64): cint; cdecl;
    Truncate: function(f: psqlite3_file; size: sqlite3_int64): cint; cdecl;
    Sync: function(f: psqlite3_file; flags: cint): cint; cdecl;
    FileSize: function(f: psqlite3_file; pSize: psqlite3_int64): cint; cdecl;
    Lock: function(f: psqlite3_file; flags: cint): cint; cdecl;
    Unlock: function(f: psqlite3_file; flags: cint): cint; cdecl;
    CheckReservedLock: function(f: psqlite3_file; pResOut: pcint): cint; cdecl;
    FileControl: function(f: psqlite3_file; op: cint; pArg: pointer): cint; cdecl;
    SectorSize: function(f: psqlite3_file): cint; cdecl;
    DeviceCharacteristics: function(f: psqlite3_file): cint; cdecl;
    xShmMap: function(f: psqlite3_file; iPg: cint; pgsz: cint; bExtend: cint; pp: PPointer): cint; cdecl;
    xShmLock: function(f: psqlite3_file; offset: cint; n: cint; flags: cint): cint; cdecl;
    xShmBarrier: procedure(f: psqlite3_file); cdecl;
    xShmUnmap: function(f: psqlite3_file; deleteFlag: cint): cint; cdecl;
    xFetch: function(f: psqlite3_file; iOfst: sqlite3_int64; iAmt: cint; pp: PPointer): cint; cdecl;
    xUnfetch: function(f: psqlite3_file; iOfst: sqlite3_int64; p: Pointer): cint; cdecl;
  end;

  psqlite3_vfs = ^sqlite3_vfs;
  sqlite3_vfs = record
    iVersion: cint;
    szOsFile: cint;
    mxPathname: cint;
    pNext: psqlite3_vfs;
    zName: pansichar;
    pAppData: ppointer;
    Open: function(vfs: psqlite3_vfs; zName: pansichar; f: psqlite3_file; flags: cint; pOutFlags: pcint): cint; cdecl;
    Delete: function(vfs: psqlite3_vfs; zName: pansichar; syncDir: cint): cint; cdecl;
    Access: function(vfs: psqlite3_vfs; zName: pansichar; flags: cint; pResOut: pcint): cint; cdecl;
    FullPathname: function(vfs: psqlite3_vfs; zName: pansichar; nOut: cint; zOut: pansichar): cint; cdecl;
    DlOpen: function(vfs: psqlite3_vfs; zFilename: pansichar): pointer; cdecl;
    DlError: procedure(vfs: psqlite3_vfs; nByte: cint; zErrMsg: pansichar); cdecl;
    DlSym: function(vfs: psqlite3_vfs; addr: pointer; zSymbol: pansichar): pointer; cdecl;
    DlClose: procedure(vfs: psqlite3_vfs; addr: pointer); cdecl;
    Randomness: function(vfs: psqlite3_vfs; nByte: cint; zOut: pansichar): cint; cdecl;
    Sleep: function(vfs: psqlite3_vfs; microseconds: cint): cint; cdecl;
    CurrentTime: function(vfs: psqlite3_vfs; time: pcdouble): cint; cdecl;
    GetLastError: function(vfs: psqlite3_vfs; code: cint; msg: pansichar): cint; cdecl;
    CurrentTimeInt64: function(vfs: psqlite3_vfs; time: psqlite3_int64): cint; cdecl;
    xSetSystemCall: function(vfs: psqlite3_vfs; zName: pansichar; sqlite3_syscall_ptr: pointer): cint; cdecl;
    xGetSystemCall: function(vfs: psqlite3_vfs; zName: pansichar): pointer; cdecl;
    xNextSystemCall: function(vfs: psqlite3_vfs; zName: pansichar): pansichar; cdecl;
  end;

  sqlite3_mem_methods = record
    xMalloc: function(size: cint): pointer; cdecl;
    xFree: procedure(p: pointer); cdecl;
    xRealloc: function(p: pointer; size: cint): pointer; cdecl;
    xSize: function(p: pointer): cint; cdecl;
    xRoundup: function(size: cint): cint; cdecl;
    xInit: function(p: pointer): cint; cdecl;
    xShutdown: procedure(p: pointer); cdecl;
    pAppData: pointer;
  end;
  Tsqlite3_mem_methods = sqlite3_mem_methods;

  psqlite3_mutex_methods = ^sqlite3_mutex_methods;
  sqlite3_mutex_methods = record
    xMutexInit: function: cint; cdecl;
    xMutexEnd: function: cint; cdecl;
    xMutexAlloc: function(n: cint): psqlite3_mutex; cdecl;
    xMutexFree: procedure(m: psqlite3_mutex); cdecl;
    xMutexEnter: procedure(m: psqlite3_mutex); cdecl;
    xMutexTry: function(m: psqlite3_mutex): cint; cdecl;
    xMutexLeave: procedure(m: psqlite3_mutex); cdecl;
    xMutexHeld: function(m: psqlite3_mutex): cint; cdecl;
    xMutexNotheld: function(m: psqlite3_mutex): cint; cdecl;
  end;

  { callbacks }
  busyhandler_callback = function(user: pointer; cnt: cint): cint; cdecl;
  xAuth = function(pUserData: pointer; code: cint; s1, s2, s3, s4: pansichar): cint; cdecl;
  xTrace = procedure(user: pointer; s: pansichar); cdecl;
  xProfile = procedure(user: pointer; s: pansichar; i: sqlite3_uint64); cdecl;
  progress_callback = function(user: pointer): cint; cdecl;
  xFunc = procedure(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
  xStep = procedure(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
  xFinal = procedure(ctx: psqlite3_context); cdecl;
  xValue = procedure(ctx: psqlite3_context); cdecl;
  xInverse = procedure(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
  xDestroy = sqlite3_destructor_type;
  set_auxdata_cb = function(p: pointer): pointer; cdecl;
  xCompare = function(user: pointer; A: cint; B: pointer; C: cint; D: pointer): cint; cdecl;
  collation_needed_cb = function(user: pointer; db: psqlite3; eTextRep: cint; s: pansichar): pointer; cdecl;
  commit_callback = function(user: pointer): cint; cdecl;
  update_callback = procedure(user: pointer; event: cint; database, table: pansichar; rowid: sqlite3_int64); cdecl;
  xNotifycb = procedure(Argp: pointer; narg: cint); cdecl;
  wal_hook_cb = function(p: pointer; db: psqlite3; c: pansichar; d: cint): cint; cdecl;
  trace_v2_callback = function(mask: cuint; ctx: pointer; p: pointer; x: pointer): cint; cdecl;

  { virtual tables }
  psqlite3_index_constracint = ^sqlite3_index_constracint;
  sqlite3_index_constracint = record
    iColumn: cint;
    op: char;
    usable: char;
    iTermOffset: cint;
  end;
  sqlite3_index_constraint = sqlite3_index_constracint;
  psqlite3_index_constraint = psqlite3_index_constracint;

  psqlite3_index_orderby = ^sqlite3_index_orderby;
  sqlite3_index_orderby = record
    iColumn: cint;
    desc: char;
  end;

  psqlite3_index_constracint_usage = ^sqlite3_index_constracint_usage;
  sqlite3_index_constracint_usage = record
    argvIndex: cint;
    omit: char;
  end;
  sqlite3_index_constraint_usage = sqlite3_index_constracint_usage;
  psqlite3_index_constraint_usage = psqlite3_index_constracint_usage;

  psqlite3_index_info = ^sqlite3_index_info;
  sqlite3_index_info = record
    nConstracint: cint;
    aConstracint: psqlite3_index_constracint;
    nOrderBy: cint;
    aOrderBy: psqlite3_index_orderby;
    aConstracintUsage: psqlite3_index_constracint_usage;
    idxNum: cint;
    idxStr: pansichar;
    needToFreeIdxStr: cint;
    orderByConsumed: cint;
    estimatedCost: cdouble;
    estimatedRows: sqlite3_int64;
    idxFlags: cint;
    colUsed: sqlite3_uint64;
  end;

  psqlite3_vtab = ^sqlite3_vtab;
  ppsqlite3_vtab = ^psqlite3_vtab;
  psqlite3_vtab_cursor = ^sqlite3_vtab_cursor;
  ppsqlite3_vtab_cursor = ^psqlite3_vtab_cursor;
  psqlite3_module = ^sqlite3_module;

  sqlite3_module = record
    iVersion: cint;
    xCreate: function(db: psqlite3; pAux: pointer; argc: cint; argv: ppansichar; ppVTab: ppsqlite3_vtab; pzErr: ppansichar): cint; cdecl;
    xConnect: function(db: psqlite3; pAux: pointer; argc: cint; argv: ppansichar; ppVTab: ppsqlite3_vtab; pzErr: ppansichar): cint; cdecl;
    xBestIndex: function(pVTab: psqlite3_vtab; info: psqlite3_index_info): cint; cdecl;
    xDisconnect: function(pVTab: psqlite3_vtab): cint; cdecl;
    xDestroy: function(pVTab: psqlite3_vtab): cint; cdecl;
    xOpen: function(pVTab: psqlite3_vtab; ppCursor: ppsqlite3_vtab_cursor): cint; cdecl;
    xClose: function(cur: psqlite3_vtab_cursor): cint; cdecl;
    xFilter: function(cur: psqlite3_vtab_cursor; idxNum: cint; idxStr: pansichar; argc: cint; argv: ppsqlite3_value): cint; cdecl;
    xNext: function(cur: psqlite3_vtab_cursor): cint; cdecl;
    xEof: function(cur: psqlite3_vtab_cursor): cint; cdecl;
    xColumn: function(cur: psqlite3_vtab_cursor; ctx: psqlite3_context; i: cint): cint; cdecl;
    xRowid: function(cur: psqlite3_vtab_cursor; pRowid: psqlite3_int64): cint; cdecl;
    xUpdate: function(pVTab: psqlite3_vtab; argc: cint; argv: ppsqlite3_value; pRowid: psqlite3_int64): cint; cdecl;
    xBegin: function(pVTab: psqlite3_vtab): cint; cdecl;
    xSync: function(pVTab: psqlite3_vtab): cint; cdecl;
    xCommit: function(pVTab: psqlite3_vtab): cint; cdecl;
    xRollback: function(pVTab: psqlite3_vtab): cint; cdecl;
    xFindFunction: function(pVTab: psqlite3_vtab; nArg: cint; zName: pansichar; pxFunc: pointer; ppArg: ppointer): cint; cdecl;
    xRename: function(pVTab: psqlite3_vtab; zNew: pansichar): cint; cdecl;
    xSavepoint: function(pVTab: psqlite3_vtab; n: cint): cint; cdecl;
    xRelease: function(pVTab: psqlite3_vtab; n: cint): cint; cdecl;
    xRollbackTo: function(pVTab: psqlite3_vtab; n: cint): cint; cdecl;
    xShadowName: function(name: pansichar): cint; cdecl;
    xIntegrity: function(pVTab: psqlite3_vtab; zSchema, zTabName: pansichar; mFlags: cint; pzErr: ppansichar): cint; cdecl;
  end;

  sqlite3_vtab = record
    pModule: psqlite3_module;
    nRef: cint;
    zErrMsg: pansichar;
  end;

  sqlite3_vtab_cursor = record
    pVtab: psqlite3_vtab;
  end;

const
  { result codes }
  SQLITE_OK = 0;
  SQLITE_ERROR = 1;
  SQLITE_INTERNAL = 2;
  SQLITE_PERM = 3;
  SQLITE_ABORT = 4;
  SQLITE_BUSY = 5;
  SQLITE_LOCKED = 6;
  SQLITE_NOMEM = 7;
  SQLITE_READONLY = 8;
  SQLITE_INTERRUPT = 9;
  SQLITE_IOERR = 10;
  SQLITE_CORRUPT = 11;
  SQLITE_NOTFOUND = 12;
  SQLITE_FULL = 13;
  SQLITE_CANTOPEN = 14;
  SQLITE_PROTOCOL = 15;
  SQLITE_EMPTY = 16;
  SQLITE_SCHEMA = 17;
  SQLITE_TOOBIG = 18;
  SQLITE_CONSTRAINT = 19;
  SQLITE_MISMATCH = 20;
  SQLITE_MISUSE = 21;
  SQLITE_NOLFS = 22;
  SQLITE_AUTH = 23;
  SQLITE_FORMAT = 24;
  SQLITE_RANGE = 25;
  SQLITE_NOTADB = 26;
  SQLITE_NOTICE = 27;
  SQLITE_WARNING = 28;
  SQLITE_ROW = 100;
  SQLITE_DONE = 101;

  { extended result codes: a result code plus n shl 8 }
  SQLITE_ERROR_MISSING_COLLSEQ = SQLITE_ERROR or (1 shl 8);
  SQLITE_ERROR_RETRY = SQLITE_ERROR or (2 shl 8);
  SQLITE_ERROR_SNAPSHOT = SQLITE_ERROR or (3 shl 8);
  SQLITE_ERROR_RESERVESIZE = SQLITE_ERROR or (4 shl 8);
  SQLITE_ERROR_KEY = SQLITE_ERROR or (5 shl 8);
  SQLITE_ERROR_UNABLE = SQLITE_ERROR or (6 shl 8);
  SQLITE_IOERR_READ = SQLITE_IOERR or (1 shl 8);
  SQLITE_IOERR_SHORT_READ = SQLITE_IOERR or (2 shl 8);
  SQLITE_IOERR_WRITE = SQLITE_IOERR or (3 shl 8);
  SQLITE_IOERR_FSYNC = SQLITE_IOERR or (4 shl 8);
  SQLITE_IOERR_DIR_FSYNC = SQLITE_IOERR or (5 shl 8);
  SQLITE_IOERR_TRUNCATE = SQLITE_IOERR or (6 shl 8);
  SQLITE_IOERR_FSTAT = SQLITE_IOERR or (7 shl 8);
  SQLITE_IOERR_UNLOCK = SQLITE_IOERR or (8 shl 8);
  SQLITE_IOERR_RDLOCK = SQLITE_IOERR or (9 shl 8);
  SQLITE_IOERR_DELETE = SQLITE_IOERR or (10 shl 8);
  SQLITE_IOERR_BLOCKED = SQLITE_IOERR or (11 shl 8);
  SQLITE_IOERR_NOMEM = SQLITE_IOERR or (12 shl 8);
  SQLITE_IOERR_ACCESS = SQLITE_IOERR or (13 shl 8);
  SQLITE_IOERR_CHECKRESERVEDLOCK = SQLITE_IOERR or (14 shl 8);
  SQLITE_IOERR_LOCK = SQLITE_IOERR or (15 shl 8);
  SQLITE_IOERR_CLOSE = SQLITE_IOERR or (16 shl 8);
  SQLITE_IOERR_DIR_CLOSE = SQLITE_IOERR or (17 shl 8);
  SQLITE_IOERR_SHMOPEN = SQLITE_IOERR or (18 shl 8);
  SQLITE_IOERR_SHMSIZE = SQLITE_IOERR or (19 shl 8);
  SQLITE_IOERR_SHMLOCK = SQLITE_IOERR or (20 shl 8);
  SQLITE_IOERR_SHMMAP = SQLITE_IOERR or (21 shl 8);
  SQLITE_IOERR_SEEK = SQLITE_IOERR or (22 shl 8);
  SQLITE_IOERR_DELETE_NOENT = SQLITE_IOERR or (23 shl 8);
  SQLITE_IOERR_MMAP = SQLITE_IOERR or (24 shl 8);
  SQLITE_IOERR_GETTEMPPATH = SQLITE_IOERR or (25 shl 8);
  SQLITE_IOERR_CONVPATH = SQLITE_IOERR or (26 shl 8);
  SQLITE_IOERR_VNODE = SQLITE_IOERR or (27 shl 8);
  SQLITE_IOERR_AUTH = SQLITE_IOERR or (28 shl 8);
  SQLITE_IOERR_BEGIN_ATOMIC = SQLITE_IOERR or (29 shl 8);
  SQLITE_IOERR_COMMIT_ATOMIC = SQLITE_IOERR or (30 shl 8);
  SQLITE_IOERR_ROLLBACK_ATOMIC = SQLITE_IOERR or (31 shl 8);
  SQLITE_IOERR_DATA = SQLITE_IOERR or (32 shl 8);
  SQLITE_IOERR_CORRUPTFS = SQLITE_IOERR or (33 shl 8);
  SQLITE_IOERR_IN_PAGE = SQLITE_IOERR or (34 shl 8);
  SQLITE_IOERR_BADKEY = SQLITE_IOERR or (35 shl 8);
  SQLITE_IOERR_CODEC = SQLITE_IOERR or (36 shl 8);
  SQLITE_LOCKED_SHAREDCACHE = SQLITE_LOCKED or (1 shl 8);
  SQLITE_LOCKED_VTAB = SQLITE_LOCKED or (2 shl 8);
  SQLITE_BUSY_RECOVERY = SQLITE_BUSY or (1 shl 8);
  SQLITE_BUSY_SNAPSHOT = SQLITE_BUSY or (2 shl 8);
  SQLITE_BUSY_TIMEOUT = SQLITE_BUSY or (3 shl 8);
  SQLITE_CANTOPEN_NOTEMPDIR = SQLITE_CANTOPEN or (1 shl 8);
  SQLITE_CANTOPEN_ISDIR = SQLITE_CANTOPEN or (2 shl 8);
  SQLITE_CANTOPEN_FULLPATH = SQLITE_CANTOPEN or (3 shl 8);
  SQLITE_CANTOPEN_CONVPATH = SQLITE_CANTOPEN or (4 shl 8);
  SQLITE_CANTOPEN_DIRTYWAL = SQLITE_CANTOPEN or (5 shl 8);
  SQLITE_CANTOPEN_SYMLINK = SQLITE_CANTOPEN or (6 shl 8);
  SQLITE_CORRUPT_VTAB = SQLITE_CORRUPT or (1 shl 8);
  SQLITE_CORRUPT_SEQUENCE = SQLITE_CORRUPT or (2 shl 8);
  SQLITE_CORRUPT_INDEX = SQLITE_CORRUPT or (3 shl 8);
  SQLITE_READONLY_RECOVERY = SQLITE_READONLY or (1 shl 8);
  SQLITE_READONLY_CANTLOCK = SQLITE_READONLY or (2 shl 8);
  SQLITE_READONLY_ROLLBACK = SQLITE_READONLY or (3 shl 8);
  SQLITE_READONLY_DBMOVED = SQLITE_READONLY or (4 shl 8);
  SQLITE_READONLY_CANTINIT = SQLITE_READONLY or (5 shl 8);
  SQLITE_READONLY_DIRECTORY = SQLITE_READONLY or (6 shl 8);
  SQLITE_ABORT_ROLLBACK = SQLITE_ABORT or (2 shl 8);
  SQLITE_CONSTRAINT_CHECK = SQLITE_CONSTRAINT or (1 shl 8);
  SQLITE_CONSTRAINT_COMMITHOOK = SQLITE_CONSTRAINT or (2 shl 8);
  SQLITE_CONSTRAINT_FOREIGNKEY = SQLITE_CONSTRAINT or (3 shl 8);
  SQLITE_CONSTRAINT_FUNCTION = SQLITE_CONSTRAINT or (4 shl 8);
  SQLITE_CONSTRAINT_NOTNULL = SQLITE_CONSTRAINT or (5 shl 8);
  SQLITE_CONSTRAINT_PRIMARYKEY = SQLITE_CONSTRAINT or (6 shl 8);
  SQLITE_CONSTRAINT_TRIGGER = SQLITE_CONSTRAINT or (7 shl 8);
  SQLITE_CONSTRAINT_UNIQUE = SQLITE_CONSTRAINT or (8 shl 8);
  SQLITE_CONSTRAINT_VTAB = SQLITE_CONSTRAINT or (9 shl 8);
  SQLITE_CONSTRAINT_ROWID = SQLITE_CONSTRAINT or (10 shl 8);
  SQLITE_CONSTRAINT_PINNED = SQLITE_CONSTRAINT or (11 shl 8);
  SQLITE_CONSTRAINT_DATATYPE = SQLITE_CONSTRAINT or (12 shl 8);
  SQLITE_NOTICE_RECOVER_WAL = SQLITE_NOTICE or (1 shl 8);
  SQLITE_NOTICE_RECOVER_ROLLBACK = SQLITE_NOTICE or (2 shl 8);
  SQLITE_NOTICE_RBU = SQLITE_NOTICE or (3 shl 8);
  SQLITE_WARNING_AUTOINDEX = SQLITE_WARNING or (1 shl 8);
  SQLITE_AUTH_USER = SQLITE_AUTH or (1 shl 8);
  SQLITE_OK_LOAD_PERMANENTLY = SQLITE_OK or (1 shl 8);
  SQLITE_OK_SYMLINK = SQLITE_OK or (2 shl 8);

  { sqlite3_open_v2's flags }
  SQLITE_OPEN_READONLY = $00000001;
  SQLITE_OPEN_READWRITE = $00000002;
  SQLITE_OPEN_CREATE = $00000004;
  SQLITE_OPEN_DELETEONCLOSE = $00000008;
  SQLITE_OPEN_EXCLUSIVE = $00000010;
  SQLITE_OPEN_AUTOPROXY = $00000020;
  SQLITE_OPEN_URI = $00000040;
  SQLITE_OPEN_MEMORY = $00000080;
  SQLITE_OPEN_MAIN_DB = $00000100;
  SQLITE_OPEN_TEMP_DB = $00000200;
  SQLITE_OPEN_TRANSIENT_DB = $00000400;
  SQLITE_OPEN_MAIN_JOURNAL = $00000800;
  SQLITE_OPEN_TEMP_JOURNAL = $00001000;
  SQLITE_OPEN_SUBJOURNAL = $00002000;
  SQLITE_OPEN_SUPER_JOURNAL = $00004000;
  SQLITE_OPEN_MASTER_JOURNAL = $00004000;
  SQLITE_OPEN_NOMUTEX = $00008000;
  SQLITE_OPEN_FULLMUTEX = $00010000;
  SQLITE_OPEN_SHAREDCACHE = $00020000;
  SQLITE_OPEN_PRIVATECACHE = $00040000;
  SQLITE_OPEN_WAL = $00080000;
  SQLITE_OPEN_NOFOLLOW = $01000000;
  SQLITE_OPEN_EXRESCODE = $02000000;

  SQLITE_IOCAP_ATOMIC = $00000001;
  SQLITE_IOCAP_ATOMIC512 = $00000002;
  SQLITE_IOCAP_ATOMIC1K = $00000004;
  SQLITE_IOCAP_ATOMIC2K = $00000008;
  SQLITE_IOCAP_ATOMIC4K = $00000010;
  SQLITE_IOCAP_ATOMIC8K = $00000020;
  SQLITE_IOCAP_ATOMIC16K = $00000040;
  SQLITE_IOCAP_ATOMIC32K = $00000080;
  SQLITE_IOCAP_ATOMIC64K = $00000100;
  SQLITE_IOCAP_SAFE_APPEND = $00000200;
  SQLITE_IOCAP_SEQUENTIAL = $00000400;
  SQLITE_IOCAP_UNDELETABLE_WHEN_OPEN = $00000800;
  SQLITE_IOCAP_POWERSAFE_OVERWRITE = $00001000;
  SQLITE_IOCAP_IMMUTABLE = $00002000;
  SQLITE_IOCAP_BATCH_ATOMIC = $00004000;
  SQLITE_IOCAP_SUBPAGE_READ = $00008000;

  SQLITE_LOCK_NONE = 0;
  SQLITE_LOCK_SHARED = 1;
  SQLITE_LOCK_RESERVED = 2;
  SQLITE_LOCK_PENDING = 3;
  SQLITE_LOCK_EXCLUSIVE = 4;

  SQLITE_SYNC_NORMAL = $00002;
  SQLITE_SYNC_FULL = $00003;
  SQLITE_SYNC_DATAONLY = $00010;

  SQLITE_FCNTL_LOCKSTATE = 1;
  SQLITE_FCNTL_GET_LOCKPROXYFILE = 2;
  SQLITE_FCNTL_SET_LOCKPROXYFILE = 3;
  SQLITE_FCNTL_LAST_ERRNO = 4;
  SQLITE_FCNTL_SIZE_HINT = 5;
  SQLITE_FCNTL_CHUNK_SIZE = 6;
  SQLITE_FCNTL_FILE_POINTER = 7;
  SQLITE_FCNTL_SYNC_OMITTED = 8;
  SQLITE_FCNTL_WIN32_AV_RETRY = 9;
  SQLITE_FCNTL_PERSIST_WAL = 10;
  SQLITE_FCNTL_OVERWRITE = 11;
  SQLITE_FCNTL_VFSNAME = 12;
  SQLITE_FCNTL_POWERSAFE_OVERWRITE = 13;
  SQLITE_FCNTL_PRAGMA = 14;
  SQLITE_FCNTL_BUSYHANDLER = 15;
  SQLITE_FCNTL_TEMPFILENAME = 16;
  SQLITE_FCNTL_MMAP_SIZE = 18;
  SQLITE_FCNTL_TRACE = 19;
  SQLITE_FCNTL_HAS_MOVED = 20;
  SQLITE_FCNTL_SYNC = 21;
  SQLITE_FCNTL_COMMIT_PHASETWO = 22;
  SQLITE_FCNTL_WIN32_SET_HANDLE = 23;
  SQLITE_FCNTL_WAL_BLOCK = 24;
  SQLITE_FCNTL_ZIPVFS = 25;
  SQLITE_FCNTL_RBU = 26;
  SQLITE_FCNTL_VFS_POINTER = 27;
  SQLITE_FCNTL_JOURNAL_POINTER = 28;
  SQLITE_FCNTL_WIN32_GET_HANDLE = 29;
  SQLITE_FCNTL_PDB = 30;
  SQLITE_FCNTL_BEGIN_ATOMIC_WRITE = 31;
  SQLITE_FCNTL_COMMIT_ATOMIC_WRITE = 32;
  SQLITE_FCNTL_ROLLBACK_ATOMIC_WRITE = 33;
  SQLITE_FCNTL_LOCK_TIMEOUT = 34;
  SQLITE_FCNTL_DATA_VERSION = 35;
  SQLITE_FCNTL_SIZE_LIMIT = 36;
  SQLITE_FCNTL_CKPT_DONE = 37;
  SQLITE_FCNTL_RESERVE_BYTES = 38;
  SQLITE_FCNTL_CKPT_START = 39;
  SQLITE_FCNTL_EXTERNAL_READER = 40;
  SQLITE_FCNTL_CKSM_FILE = 41;
  SQLITE_FCNTL_RESET_CACHE = 42;
  SQLITE_FCNTL_NULL_IO = 43;
  SQLITE_FCNTL_BLOCK_ON_CONNECT = 44;
  SQLITE_FCNTL_FILESTAT = 45;
  SQLITE_GET_LOCKPROXYFILE = SQLITE_FCNTL_GET_LOCKPROXYFILE;
  SQLITE_SET_LOCKPROXYFILE = SQLITE_FCNTL_SET_LOCKPROXYFILE;
  SQLITE_LAST_ERRNO = SQLITE_FCNTL_LAST_ERRNO;

  SQLITE_ACCESS_EXISTS = 0;
  SQLITE_ACCESS_READWRITE = 1;
  SQLITE_ACCESS_READ = 2;
  SQLITE_SHM_UNLOCK = 1;
  SQLITE_SHM_LOCK = 2;
  SQLITE_SHM_SHARED = 4;
  SQLITE_SHM_EXCLUSIVE = 8;
  SQLITE_SHM_NLOCK = 8;

  { sqlite3_config's and sqlite3_db_config's options }
  SQLITE_CONFIG_SINGLETHREAD = 1;
  SQLITE_CONFIG_MULTITHREAD = 2;
  SQLITE_CONFIG_SERIALIZED = 3;
  SQLITE_CONFIG_MALLOC = 4;
  SQLITE_CONFIG_GETMALLOC = 5;
  SQLITE_CONFIG_SCRATCH = 6;
  SQLITE_CONFIG_PAGECACHE = 7;
  SQLITE_CONFIG_HEAP = 8;
  SQLITE_CONFIG_MEMSTATUS = 9;
  SQLITE_CONFIG_MUTEX = 10;
  SQLITE_CONFIG_GETMUTEX = 11;
  SQLITE_CONFIG_LOOKASIDE = 13;
  SQLITE_CONFIG_PCACHE = 14;
  SQLITE_CONFIG_GETPCACHE = 15;
  SQLITE_CONFIG_LOG = 16;
  SQLITE_CONFIG_URI = 17;
  SQLITE_CONFIG_PCACHE2 = 18;
  SQLITE_CONFIG_GETPCACHE2 = 19;
  SQLITE_CONFIG_COVERING_INDEX_SCAN = 20;
  SQLITE_CONFIG_SQLLOG = 21;
  SQLITE_CONFIG_MMAP_SIZE = 22;
  SQLITE_CONFIG_WIN32_HEAPSIZE = 23;
  SQLITE_CONFIG_PCACHE_HDRSZ = 24;
  SQLITE_CONFIG_PMASZ = 25;
  SQLITE_CONFIG_STMTJRNL_SPILL = 26;
  SQLITE_CONFIG_SMALL_MALLOC = 27;
  SQLITE_CONFIG_SORTERREF_SIZE = 28;
  SQLITE_CONFIG_MEMDB_MAXSIZE = 29;
  SQLITE_CONFIG_ROWID_IN_VIEW = 30;

  SQLITE_DBCONFIG_MAINDBNAME = 1000;
  SQLITE_DBCONFIG_LOOKASIDE = 1001;
  SQLITE_DBCONFIG_ENABLE_FKEY = 1002;
  SQLITE_DBCONFIG_ENABLE_TRIGGER = 1003;
  SQLITE_DBCONFIG_ENABLE_FTS3_TOKENIZER = 1004;
  SQLITE_DBCONFIG_ENABLE_LOAD_EXTENSION = 1005;
  SQLITE_DBCONFIG_NO_CKPT_ON_CLOSE = 1006;
  SQLITE_DBCONFIG_ENABLE_QPSG = 1007;
  SQLITE_DBCONFIG_TRIGGER_EQP = 1008;
  SQLITE_DBCONFIG_RESET_DATABASE = 1009;
  SQLITE_DBCONFIG_DEFENSIVE = 1010;
  SQLITE_DBCONFIG_WRITABLE_SCHEMA = 1011;
  SQLITE_DBCONFIG_LEGACY_ALTER_TABLE = 1012;
  SQLITE_DBCONFIG_DQS_DML = 1013;
  SQLITE_DBCONFIG_DQS_DDL = 1014;
  SQLITE_DBCONFIG_ENABLE_VIEW = 1015;
  SQLITE_DBCONFIG_LEGACY_FILE_FORMAT = 1016;
  SQLITE_DBCONFIG_TRUSTED_SCHEMA = 1017;
  SQLITE_DBCONFIG_STMT_SCANSTATUS = 1018;
  SQLITE_DBCONFIG_REVERSE_SCANORDER = 1019;
  SQLITE_DBCONFIG_ENABLE_ATTACH_CREATE = 1020;
  SQLITE_DBCONFIG_ENABLE_ATTACH_WRITE = 1021;
  SQLITE_DBCONFIG_ENABLE_COMMENTS = 1022;
  SQLITE_DBCONFIG_FP_DIGITS = 1023;
  SQLITE_DBCONFIG_VDBE_TRACE = 1024;
  SQLITE_DBCONFIG_MAX = 1024;

  { the authorizer }
  SQLITE_DENY = 1;
  SQLITE_IGNORE = 2;

  SQLITE_CREATE_INDEX = 1;
  SQLITE_CREATE_TABLE = 2;
  SQLITE_CREATE_TEMP_INDEX = 3;
  SQLITE_CREATE_TEMP_TABLE = 4;
  SQLITE_CREATE_TEMP_TRIGGER = 5;
  SQLITE_CREATE_TEMP_VIEW = 6;
  SQLITE_CREATE_TRIGGER = 7;
  SQLITE_CREATE_VIEW = 8;
  SQLITE_DELETE = 9;
  SQLITE_DROP_INDEX = 10;
  SQLITE_DROP_TABLE = 11;
  SQLITE_DROP_TEMP_INDEX = 12;
  SQLITE_DROP_TEMP_TABLE = 13;
  SQLITE_DROP_TEMP_TRIGGER = 14;
  SQLITE_DROP_TEMP_VIEW = 15;
  SQLITE_DROP_TRIGGER = 16;
  SQLITE_DROP_VIEW = 17;
  SQLITE_INSERT = 18;
  SQLITE_PRAGMA = 19;
  SQLITE_READ = 20;
  SQLITE_SELECT = 21;
  SQLITE_TRANSACTION = 22;
  SQLITE_UPDATE = 23;
  SQLITE_ATTACH = 24;
  SQLITE_DETACH = 25;
  SQLITE_ALTER_TABLE = 26;
  SQLITE_REINDEX = 27;
  SQLITE_ANALYZE = 28;
  SQLITE_CREATE_VTABLE = 29;
  SQLITE_DROP_VTABLE = 30;
  SQLITE_FUNCTION = 31;
  SQLITE_SAVEPOINT = 32;
  SQLITE_COPY = 0;
  SQLITE_RECURSIVE = 33;

  { sqlite3_trace_v2's events }
  SQLITE_TRACE_STMT = $01;
  SQLITE_TRACE_PROFILE = $02;
  SQLITE_TRACE_ROW = $04;
  SQLITE_TRACE_CLOSE = $08;

  SQLITE_LIMIT_LENGTH = 0;
  SQLITE_LIMIT_SQL_LENGTH = 1;
  SQLITE_LIMIT_COLUMN = 2;
  SQLITE_LIMIT_EXPR_DEPTH = 3;
  SQLITE_LIMIT_COMPOUND_SELECT = 4;
  SQLITE_LIMIT_VDBE_OP = 5;
  SQLITE_LIMIT_FUNCTION_ARG = 6;
  SQLITE_LIMIT_ATTACHED = 7;
  SQLITE_LIMIT_LIKE_PATTERN_LENGTH = 8;
  SQLITE_LIMIT_VARIABLE_NUMBER = 9;
  SQLITE_LIMIT_TRIGGER_DEPTH = 10;
  SQLITE_LIMIT_WORKER_THREADS = 11;
  SQLITE_LIMIT_PARSER_DEPTH = 12;
  SQLITE_LIMIT_SCHEMA = 13;
  SQLITE_LIMIT_TRIGGER_STEPS = 14;
  SQLITE_LIMIT_CTES = 15;

  { sqlite3_prepare_v3's flags }
  SQLITE_PREPARE_PERSISTENT = $01;
  SQLITE_PREPARE_NORMALIZE = $02;
  SQLITE_PREPARE_NO_VTAB = $04;
  SQLITE_PREPARE_DONT_LOG = $10;
  SQLITE_PREPARE_FROM_DDL = $20;

  { a column's (a value's) type }
  SQLITE_INTEGER = 1;
  SQLITE_FLOAT = 2;
  SQLITE_TEXT = 3;
  SQLITE3_TEXT = 3;
  SQLITE_BLOB = 4;
  SQLITE_NULL = 5;

  { text encodings; a function's flags }
  SQLITE_UTF8 = 1;
  SQLITE_UTF16LE = 2;
  SQLITE_UTF16BE = 3;
  SQLITE_UTF16 = 4;
  SQLITE_ANY = 5;
  SQLITE_UTF16_ALIGNED = 8;
  SQLITE_DETERMINISTIC = $000000800;
  SQLITE_DIRECTONLY = $000080000;
  SQLITE_SUBTYPE = $000100000;
  SQLITE_INNOCUOUS = $000200000;
  SQLITE_RESULT_SUBTYPE = $001000000;
  SQLITE_SELFORDER1 = $002000000;

  SQLITE_INDEX_SCAN_UNIQUE = 1;
  SQLITE_INDEX_SCAN_HEX = 2;
  SQLITE_INDEX_CONSTRAINT_EQ = 2;
  SQLITE_INDEX_CONSTRAINT_GT = 4;
  SQLITE_INDEX_CONSTRAINT_LE = 8;
  SQLITE_INDEX_CONSTRAINT_LT = 16;
  SQLITE_INDEX_CONSTRAINT_GE = 32;
  SQLITE_INDEX_CONSTRAINT_MATCH = 64;
  SQLITE_INDEX_CONSTRAINT_LIKE = 65;
  SQLITE_INDEX_CONSTRAINT_GLOB = 66;
  SQLITE_INDEX_CONSTRAINT_REGEXP = 67;
  SQLITE_INDEX_CONSTRAINT_NE = 68;
  SQLITE_INDEX_CONSTRAINT_ISNOT = 69;
  SQLITE_INDEX_CONSTRAINT_ISNOTNULL = 70;
  SQLITE_INDEX_CONSTRAINT_ISNULL = 71;
  SQLITE_INDEX_CONSTRAINT_IS = 72;
  SQLITE_INDEX_CONSTRAINT_LIMIT = 73;
  SQLITE_INDEX_CONSTRAINT_OFFSET = 74;
  SQLITE_INDEX_CONSTRAINT_FUNCTION = 150;

  SQLITE_MUTEX_FAST = 0;
  SQLITE_MUTEX_RECURSIVE = 1;
  SQLITE_MUTEX_STATIC_MAIN = 2;
  SQLITE_MUTEX_STATIC_MASTER = 2;
  SQLITE_MUTEX_STATIC_MEM = 3;
  SQLITE_MUTEX_STATIC_MEM2 = 4;
  SQLITE_MUTEX_STATIC_OPEN = 4;
  SQLITE_MUTEX_STATIC_PRNG = 5;
  SQLITE_MUTEX_STATIC_LRU = 6;
  SQLITE_MUTEX_STATIC_LRU2 = 7;
  SQLITE_MUTEX_STATIC_PMEM = 7;
  SQLITE_MUTEX_STATIC_APP1 = 8;
  SQLITE_MUTEX_STATIC_APP2 = 9;
  SQLITE_MUTEX_STATIC_APP3 = 10;
  SQLITE_MUTEX_STATIC_VFS1 = 11;
  SQLITE_MUTEX_STATIC_VFS2 = 12;
  SQLITE_MUTEX_STATIC_VFS3 = 13;

  { (1 to 4: no longer SQLite's; Free Pascal has them) }
  SQLITE_TESTCTRL_FAULT_CONFIG = 1;
  SQLITE_TESTCTRL_FAULT_FAILURES = 2;
  SQLITE_TESTCTRL_FAULT_BENIGN_FAILURES = 3;
  SQLITE_TESTCTRL_FAULT_PENDING = 4;
  SQLITE_TESTCTRL_FIRST = 5;
  SQLITE_TESTCTRL_PRNG_SAVE = 5;
  SQLITE_TESTCTRL_PRNG_RESTORE = 6;
  SQLITE_TESTCTRL_PRNG_RESET = 7;
  SQLITE_TESTCTRL_FK_NO_ACTION = 7;
  SQLITE_TESTCTRL_BITVEC_TEST = 8;
  SQLITE_TESTCTRL_FAULT_INSTALL = 9;
  SQLITE_TESTCTRL_BENIGN_MALLOC_HOOKS = 10;
  SQLITE_TESTCTRL_PENDING_BYTE = 11;
  SQLITE_TESTCTRL_ASSERT = 12;
  SQLITE_TESTCTRL_ALWAYS = 13;
  SQLITE_TESTCTRL_RESERVE = 14;
  SQLITE_TESTCTRL_JSON_SELFCHECK = 14;
  SQLITE_TESTCTRL_OPTIMIZATIONS = 15;
  SQLITE_TESTCTRL_ISKEYWORD = 16;
  SQLITE_TESTCTRL_GETOPT = 16;
  SQLITE_TESTCTRL_SCRATCHMALLOC = 17;
  SQLITE_TESTCTRL_INTERNAL_FUNCTIONS = 17;
  SQLITE_TESTCTRL_LOCALTIME_FAULT = 18;
  SQLITE_TESTCTRL_EXPLAIN_STMT = 19;
  SQLITE_TESTCTRL_ONCE_RESET_THRESHOLD = 19;
  SQLITE_TESTCTRL_NEVER_CORRUPT = 20;
  SQLITE_TESTCTRL_VDBE_COVERAGE = 21;
  SQLITE_TESTCTRL_BYTEORDER = 22;
  SQLITE_TESTCTRL_ISINIT = 23;
  SQLITE_TESTCTRL_SORTER_MMAP = 24;
  SQLITE_TESTCTRL_IMPOSTER = 25;
  SQLITE_TESTCTRL_PARSER_COVERAGE = 26;
  SQLITE_TESTCTRL_RESULT_INTREAL = 27;
  SQLITE_TESTCTRL_PRNG_SEED = 28;
  SQLITE_TESTCTRL_EXTRA_SCHEMA_CHECKS = 29;
  SQLITE_TESTCTRL_SEEK_COUNT = 30;
  SQLITE_TESTCTRL_TRACEFLAGS = 31;
  SQLITE_TESTCTRL_TUNE = 32;
  SQLITE_TESTCTRL_LOGEST = 33;
  SQLITE_TESTCTRL_USELONGDOUBLE = 34;
  SQLITE_TESTCTRL_ATOF = 34;
  SQLITE_TESTCTRL_EXPIRE_STMTS = 35;
  SQLITE_TESTCTRL_FP_DIGITS = 36;
  SQLITE_TESTCTRL_LAST = 36;

  SQLITE_STATUS_MEMORY_USED = 0;
  SQLITE_STATUS_PAGECACHE_USED = 1;
  SQLITE_STATUS_PAGECACHE_OVERFLOW = 2;
  SQLITE_STATUS_SCRATCH_USED = 3;
  SQLITE_STATUS_SCRATCH_OVERFLOW = 4;
  SQLITE_STATUS_MALLOC_SIZE = 5;
  SQLITE_STATUS_PARSER_STACK = 6;
  SQLITE_STATUS_PAGECACHE_SIZE = 7;
  SQLITE_STATUS_SCRATCH_SIZE = 8;
  SQLITE_STATUS_MALLOC_COUNT = 9;

  SQLITE_DBSTATUS_LOOKASIDE_USED = 0;
  SQLITE_DBSTATUS_CACHE_USED = 1;
  SQLITE_DBSTATUS_SCHEMA_USED = 2;
  SQLITE_DBSTATUS_STMT_USED = 3;
  SQLITE_DBSTATUS_LOOKASIDE_HIT = 4;
  SQLITE_DBSTATUS_LOOKASIDE_MISS_SIZE = 5;
  SQLITE_DBSTATUS_LOOKASIDE_MISS_FULL = 6;
  SQLITE_DBSTATUS_CACHE_HIT = 7;
  SQLITE_DBSTATUS_CACHE_MISS = 8;
  SQLITE_DBSTATUS_CACHE_WRITE = 9;
  SQLITE_DBSTATUS_DEFERRED_FKS = 10;
  SQLITE_DBSTATUS_CACHE_USED_SHARED = 11;
  SQLITE_DBSTATUS_CACHE_SPILL = 12;
  SQLITE_DBSTATUS_TEMPBUF_SPILL = 13;
  SQLITE_DBSTATUS_MAX = 13;

  SQLITE_STMTSTATUS_FULLSCAN_STEP = 1;
  SQLITE_STMTSTATUS_SORT = 2;
  SQLITE_STMTSTATUS_AUTOINDEX = 3;
  SQLITE_STMTSTATUS_VM_STEP = 4;
  SQLITE_STMTSTATUS_REPREPARE = 5;
  SQLITE_STMTSTATUS_RUN = 6;
  SQLITE_STMTSTATUS_FILTER_MISS = 7;
  SQLITE_STMTSTATUS_FILTER_HIT = 8;
  SQLITE_STMTSTATUS_MEMUSED = 99;

  SQLITE_CHECKPOINT_NOOP = -1;
  SQLITE_CHECKPOINT_PASSIVE = 0;
  SQLITE_CHECKPOINT_FULL = 1;
  SQLITE_CHECKPOINT_RESTART = 2;
  SQLITE_CHECKPOINT_TRUNCATE = 3;

  SQLITE_VTAB_CONSTRAINT_SUPPORT = 1;
  SQLITE_VTAB_INNOCUOUS = 2;
  SQLITE_VTAB_DIRECTONLY = 3;
  SQLITE_VTAB_USES_ALL_SCHEMAS = 4;
  SQLITE_ROLLBACK = 1;
  SQLITE_FAIL = 3;
  SQLITE_REPLACE = 5;

  { sqlite3_txn_state's answers }
  SQLITE_TXN_NONE = 0;
  SQLITE_TXN_READ = 1;
  SQLITE_TXN_WRITE = 2;

  SQLITE_SERIALIZE_NOCOPY = $001;
  SQLITE_DESERIALIZE_FREEONCLOSE = 1;
  SQLITE_DESERIALIZE_RESIZEABLE = 2;
  SQLITE_DESERIALIZE_READONLY = 4;

{ the library }
function sqlite3_libversion(): pansichar; cdecl; external;
function sqlite3_libversion_number(): cint; cdecl; external;
function sqlite3_sourceid(): pansichar; cdecl; external;
function sqlite3_version(): pansichar;
function sqlite3_threadsafe(): cint; cdecl; external;
function sqlite3_compileoption_used(zOptName: pansichar): cint; cdecl; external;
function sqlite3_compileoption_get(N: cint): pansichar; cdecl; external;
function sqlite3_initialize: cint; cdecl; external;
function sqlite3_shutdown: cint; cdecl; external;
function sqlite3_os_init: cint; cdecl; external;
function sqlite3_os_end: cint; cdecl; external;

function sqlite3_config(op: cint): cint; overload;
function sqlite3_config(op: cint; a: cint): cint; overload;
function sqlite3_config(op: cint; p: pointer): cint; overload;
function sqlite3_config(op: cint; p1, p2: pointer): cint; overload;
function sqlite3_config(op: cint; a, b: cint): cint; overload;
function sqlite3_config(op: cint; p: pointer; a, b: cint): cint; overload;
function sqlite3_db_config(db: psqlite3; op: cint): cint; overload;
function sqlite3_db_config(db: psqlite3; op: cint; p: pointer): cint; overload;
function sqlite3_db_config(db: psqlite3; op: cint; a: cint; pres: pcint): cint; overload;
function sqlite3_db_config(db: psqlite3; op: cint; p: pointer; a, b: cint): cint; overload;

{ connections }
function sqlite3_open(filename: pansichar; ppDb: ppsqlite3): cint; cdecl; external;
function sqlite3_open16(filename: pwidechar; ppDb: ppsqlite3): cint; cdecl; external;
function sqlite3_open_v2(filename: pansichar; ppDb: ppsqlite3; flags: cint; zVfs: pansichar): cint; cdecl; external;
function sqlite3_close(ref: psqlite3): cint; cdecl; external;
function sqlite3_close_v2(ref: psqlite3): cint; cdecl; external;
function sqlite3_exec(db: psqlite3; sql: pansichar; cb: sqlite3_callback; user: pointer; errmsg: ppansichar): cint; cdecl; external;
function sqlite3_extended_result_codes(db: psqlite3; onoff: cint): cint; cdecl; external;
function sqlite3_last_insert_rowid(db: psqlite3): sqlite3_int64; cdecl; external;
procedure sqlite3_set_last_insert_rowid(db: psqlite3; rowid: sqlite3_int64); cdecl; external;
function sqlite3_changes(db: psqlite3): cint; cdecl; external;
function sqlite3_changes64(db: psqlite3): sqlite3_int64; cdecl; external;
function sqlite3_total_changes(db: psqlite3): cint; cdecl; external;
function sqlite3_total_changes64(db: psqlite3): sqlite3_int64; cdecl; external;
procedure sqlite3_interrupt(db: psqlite3); cdecl; external;
function sqlite3_is_interrupted(db: psqlite3): cint; cdecl; external;
function sqlite3_complete(sql: pansichar): cint; cdecl; external;
function sqlite3_complete16(sql: pointer): cint; cdecl; external;
function sqlite3_busy_handler(db: psqlite3; cb: busyhandler_callback; user: pointer): cint; cdecl; external;
function sqlite3_busy_timeout(db: psqlite3; ms: cint): cint; cdecl; external;
function sqlite3_get_table(db: psqlite3; sql: pansichar; pResult: pppansichar; nrow: pcint; ncolumn: pcint; errmsg: ppansichar): cint; cdecl; external;
procedure sqlite3_free_table(azResult: ppansichar); cdecl; external;
function sqlite3_uri_parameter(zFilename: pansichar; zParam: pansichar): pansichar; cdecl; external;
function sqlite3_uri_boolean(zFile: pansichar; zParam: pansichar; bDefault: cint): cint; cdecl; external;
function sqlite3_uri_int64(zFile: pansichar; zParam: pansichar; iDefault: sqlite3_int64): sqlite3_int64; cdecl; external;
function sqlite3_uri_key(zFile: pansichar; N: cint): pansichar; cdecl; external;

{ errors }
function sqlite3_errcode(db: psqlite3): cint; cdecl; external;
function sqlite3_extended_errcode(db: psqlite3): cint; cdecl; external;
function sqlite3_errmsg(db: psqlite3): pansichar; cdecl; external;
function sqlite3_errmsg16(db: psqlite3): pwidechar; cdecl; external;
function sqlite3_errstr(errCode: cint): pansichar; cdecl; external;
function sqlite3_error_offset(db: psqlite3): cint; cdecl; external;
function sqlite3_system_errno(db: psqlite3): cint; cdecl; external;
procedure sqlite3_log(iErrCode: cint; fmt: pansichar);

{ memory }
function sqlite3_malloc(size: cint): pointer; cdecl; external;
function sqlite3_malloc64(size: sqlite3_uint64): pointer; cdecl; external;
function sqlite3_realloc(ptr: pointer; size: cint): pointer; cdecl; external;
function sqlite3_realloc64(ptr: pointer; size: sqlite3_uint64): pointer; cdecl; external;
procedure sqlite3_free(ptr: pointer); cdecl; external;
function sqlite3_msize(ptr: pointer): sqlite3_uint64; cdecl; external;
function sqlite3_memory_used(): sqlite3_int64; cdecl; external;
function sqlite3_memory_highwater(resetFlag: cint): sqlite3_int64; cdecl; external;
procedure sqlite3_randomness(N: cint; P: pointer); cdecl; external;
function sqlite3_release_memory(N: cint): cint; cdecl; external;
function sqlite3_db_release_memory(db: psqlite3): cint; cdecl; external;
procedure sqlite3_soft_heap_limit(N: cint); cdecl; external;
function sqlite3_soft_heap_limit64(N: int64): int64; cdecl; external;
function sqlite3_hard_heap_limit64(N: int64): int64; cdecl; external;

{ hooks }
function sqlite3_set_authorizer(db: psqlite3; cb: xAuth; pUserData: pointer): cint; cdecl; external;
function sqlite3_trace(db: psqlite3; cb: xTrace; user: pointer): pointer; cdecl; external;
function sqlite3_profile(db: psqlite3; cb: xProfile; user: pointer): pointer; cdecl; external;
function sqlite3_trace_v2(db: psqlite3; uMask: cuint; cb: trace_v2_callback; ctx: pointer): cint; cdecl; external;
procedure sqlite3_progress_handler(db: psqlite3; i: cint; cb: progress_callback; user: pointer); cdecl; external;
function sqlite3_commit_hook(db: psqlite3; cb: commit_callback; user: pointer): pointer; cdecl; external;
function sqlite3_rollback_hook(db: psqlite3; cb: sqlite3_destructor_type; user: pointer): pointer; cdecl; external;
function sqlite3_update_hook(db: psqlite3; cb: update_callback; user: pointer): pointer; cdecl; external;
function sqlite3_wal_hook(db: psqlite3; cb: wal_hook_cb; p: pointer): pointer; cdecl; external;
function sqlite3_wal_autocheckpoint(db: psqlite3; n: cint): cint; cdecl; external;
function sqlite3_wal_checkpoint(db: psqlite3; zDB: pansichar): cint; cdecl; external;
function sqlite3_wal_checkpoint_v2(db: psqlite3; zDB: pansichar; emode: cint; nLog: pcint; nCkpt: pcint): cint; cdecl; external;
function sqlite3_unlock_notify(pBlocked: psqlite3; xNotify: xNotifycb; arg: pointer): cint;

function sqlite3_limit(db: psqlite3; id: cint; newVal: cint): cint; cdecl; external;

{ statements }
function sqlite3_prepare(db: psqlite3; zSql: pansichar; nByte: cint; ppStmt: ppsqlite3_stmt; pzTail: ppansichar): cint; cdecl; external;
function sqlite3_prepare_v2(db: psqlite3; zSql: pansichar; nByte: cint; ppStmt: ppsqlite3_stmt; pzTail: ppansichar): cint; cdecl; external;
function sqlite3_prepare_v3(db: psqlite3; zSql: pansichar; nByte: cint; prepFlags: cuint; ppStmt: ppsqlite3_stmt; pzTail: ppansichar): cint; cdecl; external;
function sqlite3_prepare16(db: psqlite3; zSql: pwidechar; nByte: cint; ppStmt: ppsqlite3_stmt; pzTail: ppwidechar): cint; cdecl; external;
function sqlite3_prepare16_v2(db: psqlite3; zSql: pwidechar; nByte: cint; ppStmt: ppsqlite3_stmt; pzTail: ppwidechar): cint; cdecl; external;
function sqlite3_sql(pStmt: psqlite3_stmt): pansichar; cdecl; external;
function sqlite3_expanded_sql(pStmt: psqlite3_stmt): pansichar; cdecl; external;
function sqlite3_stmt_readonly(pStmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_stmt_isexplain(pStmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_stmt_explain(pStmt: psqlite3_stmt; eMode: cint): cint; cdecl; external;
function sqlite3_stmt_busy(pStmt: psqlite3_stmt): cint; cdecl; external;

function sqlite3_bind_blob(stmt: psqlite3_stmt; N: cint; V: pointer; L: cint; D: sqlite3_destructor_type): cint; cdecl; external;
function sqlite3_bind_blob64(stmt: psqlite3_stmt; N: cint; V: pointer; L: sqlite3_uint64; D: sqlite3_destructor_type): cint; cdecl; external;
function sqlite3_bind_double(stmt: psqlite3_stmt; N: cint; V: cdouble): cint; cdecl; external;
function sqlite3_bind_int(stmt: psqlite3_stmt; N: cint; V: cint): cint; cdecl; external;
function sqlite3_bind_int64(stmt: psqlite3_stmt; N: cint; V: sqlite3_int64): cint; cdecl; external;
function sqlite3_bind_null(stmt: psqlite3_stmt; N: cint): cint; cdecl; external;
function sqlite3_bind_text(stmt: psqlite3_stmt; N: cint; V: pansichar; L: cint; D: sqlite3_destructor_type): cint; cdecl; external;
function sqlite3_bind_text16(stmt: psqlite3_stmt; N: cint; V: pwidechar; L: cint; D: sqlite3_destructor_type): cint; cdecl; external;
function sqlite3_bind_text64(stmt: psqlite3_stmt; N: cint; V: pansichar; L: sqlite3_uint64; D: sqlite3_destructor_type; encoding: cuchar): cint; cdecl; external;
function sqlite3_bind_value(stmt: psqlite3_stmt; N: cint; V: psqlite3_value): cint; cdecl; external;
function sqlite3_bind_pointer(stmt: psqlite3_stmt; N: cint; V: pointer; zType: pansichar; D: sqlite3_destructor_type): cint; cdecl; external;
function sqlite3_bind_zeroblob(stmt: psqlite3_stmt; N: cint; V: cint): cint; cdecl; external;
function sqlite3_bind_zeroblob64(stmt: psqlite3_stmt; N: cint; V: sqlite3_uint64): cint; cdecl; external;
function sqlite3_bind_parameter_count(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_bind_parameter_name(stmt: psqlite3_stmt; N: cint): pansichar; cdecl; external;
function sqlite3_bind_parameter_index(stmt: psqlite3_stmt; zName: pansichar): cint; cdecl; external;
function sqlite3_clear_bindings(stmt: psqlite3_stmt): cint; cdecl; external;

function sqlite3_column_count(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_column_name(stmt: psqlite3_stmt; N: cint): pansichar; cdecl; external;
function sqlite3_column_name16(stmt: psqlite3_stmt; N: cint): pwidechar; cdecl; external;
function sqlite3_column_database_name(stmt: psqlite3_stmt; N: cint): pansichar;
function sqlite3_column_database_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
function sqlite3_column_table_name(stmt: psqlite3_stmt; N: cint): pansichar;
function sqlite3_column_table_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
function sqlite3_column_origin_name(stmt: psqlite3_stmt; N: cint): pansichar;
function sqlite3_column_origin_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
function sqlite3_column_decltype(stmt: psqlite3_stmt; N: cint): pansichar; cdecl; external;
function sqlite3_column_decltype16(stmt: psqlite3_stmt; N: cint): pwidechar; cdecl; external;
function sqlite3_step(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_data_count(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_column_blob(stmt: psqlite3_stmt; iCol: cint): pointer; cdecl; external;
function sqlite3_column_bytes(stmt: psqlite3_stmt; iCol: cint): cint; cdecl; external;
function sqlite3_column_bytes16(stmt: psqlite3_stmt; iCol: cint): cint; cdecl; external;
function sqlite3_column_double(stmt: psqlite3_stmt; iCol: cint): cdouble; cdecl; external;
function sqlite3_column_int(stmt: psqlite3_stmt; iCol: cint): cint; cdecl; external;
function sqlite3_column_int64(stmt: psqlite3_stmt; iCol: cint): sqlite3_int64; cdecl; external;
function sqlite3_column_text(stmt: psqlite3_stmt; iCol: cint): pansichar; cdecl; external;
function sqlite3_column_text16(stmt: psqlite3_stmt; iCol: cint): pwidechar; cdecl; external;
function sqlite3_column_type(stmt: psqlite3_stmt; iCol: cint): cint; cdecl; external;
function sqlite3_column_value(stmt: psqlite3_stmt; iCol: cint): psqlite3_value; cdecl; external;
function sqlite3_finalize(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_reset(stmt: psqlite3_stmt): cint; cdecl; external;
function sqlite3_next_stmt(db: psqlite3; stmt: psqlite3_stmt): psqlite3_stmt; cdecl; external;
function sqlite3_db_handle(stmt: psqlite3_stmt): psqlite3; cdecl; external;
function sqlite3_stmt_status(stmt: psqlite3_stmt; op: cint; pcurrent: pcint; pHighwater: pcint; resetFlag: cint): cint; cdecl; external;

{ SQL functions of the program's own }
function sqlite3_create_function(db: psqlite3; zFunctionName: pansichar; nArg: cint; eTextRep: cint; pApp: pointer;
  funccb: xFunc; stepcb: xStep; finalcb: xFinal): cint; cdecl; external;
function sqlite3_create_function16(db: psqlite3; zFunctionName: pwidechar; nArg: cint; eTextRep: cint; pApp: pointer;
  funccb: xFunc; stepcb: xStep; finalcb: xFinal): cint; cdecl; external;
function sqlite3_create_function_v2(db: psqlite3; zFunctionName: pansichar; nArg: cint; eTextRep: cint; pApp: pointer;
  funccb: xFunc; stepcb: xStep; finalcb: xFinal; destroycb: xDestroy): cint; cdecl; external;
function sqlite3_create_window_function(db: psqlite3; zFunctionName: pansichar; nArg: cint; eTextRep: cint; pApp: pointer;
  stepcb: xStep; finalcb: xFinal; valuecb: xValue; inversecb: xInverse; destroycb: xDestroy): cint; cdecl; external;

function sqlite3_value_blob(val: psqlite3_value): pointer; cdecl; external;
function sqlite3_value_bytes(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_bytes16(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_double(val: psqlite3_value): cdouble; cdecl; external;
function sqlite3_value_int(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_int64(val: psqlite3_value): sqlite3_int64; cdecl; external;
function sqlite3_value_pointer(val: psqlite3_value; zType: pansichar): pointer; cdecl; external;
function sqlite3_value_text(val: psqlite3_value): pansichar; cdecl; external;
function sqlite3_value_text16(val: psqlite3_value): pwidechar; cdecl; external;
function sqlite3_value_text16le(val: psqlite3_value): pwidechar; cdecl; external;
function sqlite3_value_text16be(val: psqlite3_value): pwidechar; cdecl; external;
function sqlite3_value_type(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_numeric_type(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_nochange(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_frombind(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_encoding(val: psqlite3_value): cint; cdecl; external;
function sqlite3_value_subtype(val: psqlite3_value): cuint; cdecl; external;
function sqlite3_value_dup(val: psqlite3_value): psqlite3_value; cdecl; external;
procedure sqlite3_value_free(val: psqlite3_value); cdecl; external;

function sqlite3_aggregate_context(ctx: psqlite3_context; nBytes: cint): pointer; cdecl; external;
function sqlite3_user_data(ctx: psqlite3_context): pointer; cdecl; external;
function sqlite3_context_db_handle(ctx: psqlite3_context): psqlite3; cdecl; external;
function sqlite3_get_auxdata(ctx: psqlite3_context; N: cint): pointer; cdecl; external;
procedure sqlite3_set_auxdata(ctx: psqlite3_context; N: cint; P: pointer; cb: set_auxdata_cb); cdecl; external;
procedure sqlite3_result_blob(ctx: psqlite3_context; V: pointer; N: cint; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_blob64(ctx: psqlite3_context; V: pointer; N: sqlite3_uint64; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_double(ctx: psqlite3_context; V: cdouble); cdecl; external;
procedure sqlite3_result_error(ctx: psqlite3_context; V: pansichar; N: cint); cdecl; external;
procedure sqlite3_result_error16(ctx: psqlite3_context; V: pwidechar; N: cint); cdecl; external;
procedure sqlite3_result_error_toobig(ctx: psqlite3_context); cdecl; external;
procedure sqlite3_result_error_nomem(ctx: psqlite3_context); cdecl; external;
procedure sqlite3_result_error_code(ctx: psqlite3_context; V: cint); cdecl; external;
procedure sqlite3_result_int(ctx: psqlite3_context; V: cint); cdecl; external;
procedure sqlite3_result_int64(ctx: psqlite3_context; V: sqlite3_int64); cdecl; external;
procedure sqlite3_result_null(ctx: psqlite3_context); cdecl; external;
procedure sqlite3_result_text(ctx: psqlite3_context; V: pansichar; N: cint; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_text64(ctx: psqlite3_context; V: pansichar; N: sqlite3_uint64; D: sqlite3_destructor_type; encoding: cuchar); cdecl; external;
procedure sqlite3_result_text16(ctx: psqlite3_context; V: pwidechar; N: cint; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_text16le(ctx: psqlite3_context; V: pwidechar; N: cint; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_text16be(ctx: psqlite3_context; V: pwidechar; N: cint; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_value(ctx: psqlite3_context; V: psqlite3_value); cdecl; external;
procedure sqlite3_result_pointer(ctx: psqlite3_context; V: pointer; zType: pansichar; D: sqlite3_destructor_type); cdecl; external;
procedure sqlite3_result_zeroblob(ctx: psqlite3_context; N: cint); cdecl; external;
function sqlite3_result_zeroblob64(ctx: psqlite3_context; N: sqlite3_uint64): cint; cdecl; external;
procedure sqlite3_result_subtype(ctx: psqlite3_context; T: cuint); cdecl; external;

{ collations }
function sqlite3_create_collation(db: psqlite3; zName: pansichar; eTextRep: cint; user: pointer; xcomparecb: xCompare): cint; cdecl; external;
function sqlite3_create_collation_v2(db: psqlite3; zName: pansichar; eTextRep: cint; user: pointer; xcomparecb: xCompare; xdestroycb: xDestroy): cint; cdecl; external;
function sqlite3_create_collation16(db: psqlite3; zName: pwidechar; eTextRep: cint; user: pointer; xcomparecb: xCompare): cint; cdecl; external;
function sqlite3_collation_needed(db: psqlite3; user: pointer; cb: collation_needed_cb): cint; cdecl; external;
function sqlite3_collation_needed16(db: psqlite3; user: pointer; cb: collation_needed_cb): cint; cdecl; external;

{ (SQLite's encryption extension, which isn't in this SQLite: SQLITE_ERROR) }
function sqlite3_key(db: psqlite3; pKey: pointer; nKey: cint): cint;
function sqlite3_key_v2(db: psqlite3; zDbName: pansichar; pKey: pointer; nKey: cint): cint;
function sqlite3_rekey(db: psqlite3; pKey: pointer; nKey: cint): cint;
function sqlite3_rekey_v2(db: psqlite3; zDbName: pansichar; pKey: pointer; nKey: cint): cint;

function sqlite3_sleep(M: cint): cint; cdecl; external;

var
  sqlite3_temp_directory: pansichar; cvar; external;
  sqlite3_data_directory: pansichar; cvar; external;

function sqlite3_get_autocommit(db: psqlite3): cint; cdecl; external;
function sqlite3_txn_state(db: psqlite3; zSchema: pansichar): cint; cdecl; external;
function sqlite3_db_name(db: psqlite3; N: cint): pansichar; cdecl; external;
function sqlite3_db_filename(db: psqlite3; zDbName: pansichar): pansichar; cdecl; external;
function sqlite3_db_readonly(db: psqlite3; zDbName: pansichar): cint; cdecl; external;
function sqlite3_db_cacheflush(db: psqlite3): cint; cdecl; external;
function sqlite3_enable_shared_cache(B: cint): cint; cdecl; external;
function sqlite3_table_column_metadata(db: psqlite3; zDbName: pansichar; zTableName: pansichar; zColumnName: pansichar;
  pzDataType: ppansichar; pzCollSeq: ppansichar; pNotNull: pcint; pPrimaryKey: pcint; pAutoinc: pcint): cint; cdecl; external;

{ extensions: none can be loaded (SQLITE_ERROR) }
function sqlite3_load_extension(db: psqlite3; zFile: pansichar; zProc: pansichar; pzErrMsg: ppansichar): cint;
function sqlite3_enable_load_extension(db: psqlite3; onoff: cint): cint;
function sqlite3_auto_extension(xEntrypoint: pointer): cint; cdecl; external;
function sqlite3_cancel_auto_extension(xEntrypoint: pointer): cint; cdecl; external;
procedure sqlite3_reset_auto_extension(); cdecl; external;

{ virtual tables }
function sqlite3_create_module(db: psqlite3; zName: pansichar; module: psqlite3_module; user: pointer): cint; cdecl; external;
function sqlite3_create_module_v2(db: psqlite3; zName: pansichar; module: psqlite3_module; user: pointer; xdestroycb: xDestroy): cint; cdecl; external;
function sqlite3_declare_vtab(db: psqlite3; zCreateTable: pansichar): cint; cdecl; external;
function sqlite3_overload_function(db: psqlite3; zFuncName: pansichar; nArg: cint): cint; cdecl; external;

{ blobs }
function sqlite3_blob_open(db: psqlite3; zDb: pansichar; zTable: pansichar; zColumn: pansichar; iRow: sqlite3_int64; flags: cint;
  ppBlob: ppsqlite3_blob): cint; cdecl; external;
function sqlite3_blob_reopen(blob: psqlite3_blob; p: sqlite3_int64): cint; cdecl; external;
function sqlite3_blob_close(blob: psqlite3_blob): cint; cdecl; external;
function sqlite3_blob_bytes(blob: psqlite3_blob): cint; cdecl; external;
function sqlite3_blob_read(blob: psqlite3_blob; Z: pointer; N: cint; iOffset: cint): cint; cdecl; external;
function sqlite3_blob_write(blob: psqlite3_blob; Z: pointer; N: cint; iOffset: cint): cint; cdecl; external;

{ file systems, mutexes, status }
function sqlite3_vfs_find(zVfsName: pansichar): psqlite3_vfs; cdecl; external;
function sqlite3_vfs_register(vfs: psqlite3_vfs; makeDflt: cint): cint; cdecl; external;
function sqlite3_vfs_unregister(vfs: psqlite3_vfs): cint; cdecl; external;
function sqlite3_mutex_alloc(n: cint): psqlite3_mutex; cdecl; external;
procedure sqlite3_mutex_free(mtx: psqlite3_mutex); cdecl; external;
procedure sqlite3_mutex_enter(mtx: psqlite3_mutex); cdecl; external;
procedure sqlite3_mutex_ente(mtx: psqlite3_mutex);
function sqlite3_mutex_try(mtx: psqlite3_mutex): cint; cdecl; external;
procedure sqlite3_mutex_leave(mtx: psqlite3_mutex); cdecl; external;
function sqlite3_mutex_held(mtx: psqlite3_mutex): cint;
function sqlite3_mutex_notheld(mtx: psqlite3_mutex): cint;
function sqlite3_db_mutex(db: psqlite3): psqlite3_mutex; cdecl; external;
function sqlite3_file_control(db: psqlite3; zDbName: pansichar; op: cint; p: pointer): cint; cdecl; external;
function sqlite3_test_control(op: cint; args: array of const): cint;
function sqlite3_status(op: cint; pCurrent: pcint; pHighwater: pcint; resetFlag: cint): cint; cdecl; external;
function sqlite3_status64(op: cint; pCurrent: psqlite3_int64; pHighwater: psqlite3_int64; resetFlag: cint): cint; cdecl; external;
function sqlite3_db_status(db: psqlite3; op: cint; pCurrent: pcint; pHighwater: pcint; resetFlag: cint): cint; cdecl; external;
function sqlite3_db_status64(db: psqlite3; op: cint; pCurrent: psqlite3_int64; pHighwater: psqlite3_int64; resetFlag: cint): cint; cdecl; external;

{ backups, serialized databases }
function sqlite3_backup_init(pDest: psqlite3; const zDestName: pansichar; pSource: psqlite3; const zSourceName: pansichar): psqlite3backup; cdecl; external;
function sqlite3_backup_step(p: psqlite3backup; nPage: cint): cint; cdecl; external;
function sqlite3_backup_finish(p: psqlite3backup): cint; cdecl; external;
function sqlite3_backup_remaining(p: psqlite3backup): cint; cdecl; external;
function sqlite3_backup_pagecount(p: psqlite3backup): cint; cdecl; external;
function sqlite3_serialize(db: psqlite3; zSchema: pansichar; piSize: psqlite3_int64; mFlags: cuint): pointer; cdecl; external;
function sqlite3_deserialize(db: psqlite3; zSchema: pansichar; pData: pointer; szDb: sqlite3_int64; szBuf: sqlite3_int64;
  mFlags: cuint): cint; cdecl; external;

{ text }
function sqlite3_strglob(zGlob, zStr: pansichar): cint; cdecl; external;
function sqlite3_strlike(zGlob, zStr: pansichar; cEsc: cuint): cint; cdecl; external;
function sqlite3_stricmp(a, b: pansichar): cint; cdecl; external;
function sqlite3_strnicmp(a, b: pansichar; n: cint): cint; cdecl; external;
function sqlite3_keyword_count(): cint; cdecl; external;
function sqlite3_keyword_name(i: cint; pz: ppansichar; pn: pcint): cint; cdecl; external;
function sqlite3_keyword_check(z: pansichar; n: cint): cint; cdecl; external;

implementation

{ C's "..." functions. A call through a prototype with integer- and pointer-sized arguments in place of the
  "..." is what the C call would be on Windows, Linux, the BSDs and GemX (x86, x64, ARM, RISC-V: the same
  registers and stack slots); on the web (wasm32) a "..." function takes a pointer to its arguments, laid out
  one after the other (int and pointer: 4 bytes each). }
type
  TVaArgs = array[0..3] of PtrInt;

{$IFDEF WASM}
function c_sqlite3_config(op: cint; va: pointer): cint; cdecl; external name 'sqlite3_config';
function c_sqlite3_db_config(db: psqlite3; op: cint; va: pointer): cint; cdecl; external name 'sqlite3_db_config';
procedure c_sqlite3_log(code: cint; fmt: pansichar; va: pointer); cdecl; external name 'sqlite3_log';
function c_sqlite3_test_control(op: cint; va: pointer): cint; cdecl; external name 'sqlite3_test_control';
{$ELSE}
function c_sqlite3_config(op: cint; a1, a2, a3: PtrInt): cint; cdecl; external name 'sqlite3_config';
function c_sqlite3_db_config(db: psqlite3; op: cint; a1, a2, a3: PtrInt): cint; cdecl; external name 'sqlite3_db_config';
procedure c_sqlite3_log(code: cint; fmt: pansichar; a1: PtrInt); cdecl; external name 'sqlite3_log';
function c_sqlite3_test_control(op: cint; a1, a2, a3, a4: PtrInt): cint; cdecl; external name 'sqlite3_test_control';
{$ENDIF}

function VaConfig(op: cint; a1, a2, a3: PtrInt): cint;
{$IFDEF WASM}
var
  V: TVaArgs;
begin
  V[0] := a1;
  V[1] := a2;
  V[2] := a3;
  V[3] := 0;
  Result := c_sqlite3_config(op, @V[0]);
end;
{$ELSE}
begin
  Result := c_sqlite3_config(op, a1, a2, a3);
end;
{$ENDIF}

function VaDbConfig(db: psqlite3; op: cint; a1, a2, a3: PtrInt): cint;
{$IFDEF WASM}
var
  V: TVaArgs;
begin
  V[0] := a1;
  V[1] := a2;
  V[2] := a3;
  V[3] := 0;
  Result := c_sqlite3_db_config(db, op, @V[0]);
end;
{$ELSE}
begin
  Result := c_sqlite3_db_config(db, op, a1, a2, a3);
end;
{$ENDIF}

function sqlite3_config(op: cint): cint;
begin
  Result := VaConfig(op, 0, 0, 0);
end;

function sqlite3_config(op: cint; a: cint): cint;
begin
  Result := VaConfig(op, a, 0, 0);
end;

function sqlite3_config(op: cint; p: pointer): cint;
begin
  Result := VaConfig(op, PtrInt(p), 0, 0);
end;

function sqlite3_config(op: cint; p1, p2: pointer): cint;
begin
  Result := VaConfig(op, PtrInt(p1), PtrInt(p2), 0);
end;

function sqlite3_config(op: cint; a, b: cint): cint;
begin
  Result := VaConfig(op, a, b, 0);
end;

function sqlite3_config(op: cint; p: pointer; a, b: cint): cint;
begin
  Result := VaConfig(op, PtrInt(p), a, b);
end;

function sqlite3_db_config(db: psqlite3; op: cint): cint;
begin
  Result := VaDbConfig(db, op, 0, 0, 0);
end;

function sqlite3_db_config(db: psqlite3; op: cint; p: pointer): cint;
begin
  Result := VaDbConfig(db, op, PtrInt(p), 0, 0);
end;

function sqlite3_db_config(db: psqlite3; op: cint; a: cint; pres: pcint): cint;
begin
  Result := VaDbConfig(db, op, a, PtrInt(pres), 0);
end;

function sqlite3_db_config(db: psqlite3; op: cint; p: pointer; a, b: cint): cint;
begin
  Result := VaDbConfig(db, op, PtrInt(p), a, b);
end;

procedure sqlite3_log(iErrCode: cint; fmt: pansichar);
{$IFDEF WASM}
var
  V: TVaArgs;
begin
  V[0] := PtrInt(fmt);
  c_sqlite3_log(iErrCode, '%s', @V[0]);
end;
{$ELSE}
begin
  c_sqlite3_log(iErrCode, '%s', PtrInt(fmt));
end;
{$ENDIF}

function sqlite3_test_control(op: cint; args: array of const): cint;
var
  V: TVaArgs;
  I: Integer;
begin
  for I := 0 to High(V) do
    V[I] := 0;
  for I := 0 to High(args) do
    if I <= High(V) then
      case args[I].VType of
        vtInteger: V[I] := args[I].VInteger;
        vtBoolean: V[I] := Ord(args[I].VBoolean);
        vtInt64: V[I] := PtrInt(args[I].VInt64);
        vtPChar: V[I] := PtrInt(args[I].VPChar);
        vtPointer: V[I] := PtrInt(args[I].VPointer);
      end;
{$IFDEF WASM}
  Result := c_sqlite3_test_control(op, @V[0]);
{$ELSE}
  Result := c_sqlite3_test_control(op, V[0], V[1], V[2], V[3]);
{$ENDIF}
end;

function sqlite3_version(): pansichar;
begin
  Result := sqlite3_libversion();
end;

{ (SQLITE_ENABLE_COLUMN_METADATA is off: no origin to tell) }
function sqlite3_column_database_name(stmt: psqlite3_stmt; N: cint): pansichar;
begin
  Result := nil;
end;

function sqlite3_column_database_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
begin
  Result := nil;
end;

function sqlite3_column_table_name(stmt: psqlite3_stmt; N: cint): pansichar;
begin
  Result := nil;
end;

function sqlite3_column_table_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
begin
  Result := nil;
end;

function sqlite3_column_origin_name(stmt: psqlite3_stmt; N: cint): pansichar;
begin
  Result := nil;
end;

function sqlite3_column_origin_name16(stmt: psqlite3_stmt; N: cint): pwidechar;
begin
  Result := nil;
end;

function sqlite3_key(db: psqlite3; pKey: pointer; nKey: cint): cint;
begin
  Result := SQLITE_ERROR;
end;

function sqlite3_key_v2(db: psqlite3; zDbName: pansichar; pKey: pointer; nKey: cint): cint;
begin
  Result := SQLITE_ERROR;
end;

function sqlite3_rekey(db: psqlite3; pKey: pointer; nKey: cint): cint;
begin
  Result := SQLITE_ERROR;
end;

function sqlite3_rekey_v2(db: psqlite3; zDbName: pansichar; pKey: pointer; nKey: cint): cint;
begin
  Result := SQLITE_ERROR;
end;

{ the message in memory from sqlite3_malloc, as SQLite's own (the caller frees it with sqlite3_free) }
function SqliteText(const S: AnsiString): pansichar;
var
  I: Integer;
begin
  Result := sqlite3_malloc(Length(S) + 1);
  if Result <> nil then
  begin
    for I := 1 to Length(S) do
      Result[I - 1] := S[I];
    Result[Length(S)] := #0;
  end;
end;

function sqlite3_load_extension(db: psqlite3; zFile: pansichar; zProc: pansichar; pzErrMsg: ppansichar): cint;
begin
  if pzErrMsg <> nil then
    pzErrMsg^ := SqliteText('extensions cannot be loaded in this SQLite');
  Result := SQLITE_ERROR;
end;

function sqlite3_enable_load_extension(db: psqlite3; onoff: cint): cint;
begin
  if onoff = 0 then
    Result := SQLITE_OK
  else
    Result := SQLITE_ERROR;
end;

function sqlite3_unlock_notify(pBlocked: psqlite3; xNotify: xNotifycb; arg: pointer): cint;
begin
  if Assigned(xNotify) then
    xNotify(@arg, 1);
  Result := SQLITE_OK;
end;

procedure sqlite3_mutex_ente(mtx: psqlite3_mutex);
begin
  sqlite3_mutex_enter(mtx);
end;

function sqlite3_mutex_held(mtx: psqlite3_mutex): cint;
begin
  Result := 1;
end;

function sqlite3_mutex_notheld(mtx: psqlite3_mutex): cint;
begin
  Result := 1;
end;

end.
