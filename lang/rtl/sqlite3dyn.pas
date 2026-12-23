unit sqlite3dyn;

{ gxPascal's RTL: Free Pascal's sqlite3dyn unit. Free Pascal's loads sqlite3.dll (libsqlite3.so) while the
  program runs; here SQLite is part of the run time, so this unit is the sqlite3 unit under the other name: it
  passes on all of sqlite3's declarations (REEXPORT ON: a program that uses sqlite3dyn sees them, the same
  types and routines), and adds Free Pascal's loading routines, which find SQLite there at once:
  InitializeSqlite (InitializeSqliteANSI, TryInitializeSqlite, the old InitialiseSQLite) counts the calls and
  gives the count, ReleaseSqlite counts them down; SQLiteLibraryHandle is not NilHandle while initialized,
  SQLiteLoadedLibrary the name asked for (SQLiteDefaultLibrary when none). As Free Pascal's, InitializeSqlite
  raises EInOutError when asked for another library than the one it "loaded".

  Unlike Free Pascal's, the sqlite3_* routines are routines, not procedure variables: they can be called before
  InitializeSqlite, and Assigned(sqlite3_open) or Pointer(sqlite3_open) := ... don't compile. Written from
  Free Pascal's documentation and declarations. }

{$MODE OBJFPC}
{$H+}
{$REEXPORT ON}

interface

uses
  sqlite3;

function InitializeSqliteANSI(const LibraryName: AnsiString = ''): Integer;
function InitializeSqlite(const LibraryName: UnicodeString = ''): Integer;
function TryInitializeSqlite(const LibraryName: UnicodeString = ''): Integer;
procedure ReleaseSqlite;
function InitialiseSQLite: Integer; overload; deprecated;
function InitialiseSQLite(const LibraryName: UnicodeString): Integer; overload; deprecated;

var
  SQLiteLibraryHandle: PtrInt;   { (DynLibs' TLibHandle) }
  SQLiteDefaultLibrary: String = Sqlite3Lib;
  SQLiteLoadedLibrary: UnicodeString;

implementation

uses
  SysUtils;

var
  RefCount: LongInt;

function TryInitializeSqlite(const LibraryName: UnicodeString): Integer;
begin
  Result := InterlockedIncrement(RefCount);
  if Result = 1 then
  begin
    { (no library to load: a handle that is not NilHandle, never unloaded) }
    SQLiteLibraryHandle := 1;
    if LibraryName = '' then
      SQLiteLoadedLibrary := SQLiteDefaultLibrary
    else
      SQLiteLoadedLibrary := LibraryName;
  end;
end;

function InitializeSqlite(const LibraryName: UnicodeString): Integer;
begin
  if (LibraryName <> '') and (SQLiteLoadedLibrary <> '') and (SQLiteLoadedLibrary <> LibraryName) then
    raise EInOutError.CreateFmt('SQLite interface already initialized from library %s.', [SQLiteLoadedLibrary]);
  Result := TryInitializeSqlite(LibraryName);
end;

function InitializeSqliteANSI(const LibraryName: AnsiString): Integer;
begin
  Result := InitializeSqlite(LibraryName);
end;

function InitialiseSQLite: Integer;
begin
  Result := InitializeSqlite(SQLiteDefaultLibrary);
end;

function InitialiseSQLite(const LibraryName: UnicodeString): Integer;
begin
  Result := InitializeSqlite(LibraryName);
end;

procedure ReleaseSqlite;
begin
  if InterlockedDecrement(RefCount) <= 0 then
  begin
    SQLiteLibraryHandle := 0;
    SQLiteLoadedLibrary := '';
    RefCount := 0;
  end;
end;

end.
