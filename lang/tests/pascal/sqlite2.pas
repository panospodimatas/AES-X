program sqlite2;
// not: tos web (SQLite isn't built for the Atari; the web's test runner gives the program Windows's paths, D:\..., which
// SQLite's Unix files don't take as whole -- a page's own files, /..., aren't this case's)
{ The sqlite3dyn unit (Free Pascal's loading routines; all of sqlite3's declarations through it) and a database
  in a file: in a folder the test makes beside itself, written, closed, opened again read-only and read-write,
  read back (a blob piece by piece too), copied with the backup API; then the file and the folder are deleted.
  (Free Pascal 3.2.2's sqlite3dyn loads no sqlite3_db_filename or sqlite3_db_readonly: not used here.) }

uses
  SysUtils, sqlite3dyn;

const
  Dir = 'sqlite2.dir';

var
  FileName: string;
  Text8: string;

function S(P: PAnsiChar): string;
begin
  if P = nil then
    Result := '(nil)'
  else
    Result := string(P);
end;

procedure Loading;
var
  Failed: Boolean;
begin
  WriteLn('== loading');
  WriteLn('initialize: ', InitializeSqlite());
  WriteLn('handle: ', SQLiteLibraryHandle <> 0, ' loaded: ', SQLiteLoadedLibrary = SQLiteDefaultLibrary);
  WriteLn('again: ', InitializeSqlite(''), ' try: ', TryInitializeSqlite(''), ' ansi: ', InitializeSqliteANSI(''));
  Failed := False;
  try
    InitializeSqlite('another-sqlite.lib');
  except
    on E: EInOutError do
    begin
      Failed := True;
      WriteLn('another library: ', E.ClassName, ' ', Pos('already initialized', E.Message) > 0);
    end;
  end;
  WriteLn('failed: ', Failed);
  ReleaseSqlite;
  ReleaseSqlite;
  ReleaseSqlite;
  WriteLn('still loaded: ', SQLiteLibraryHandle <> 0);
  ReleaseSqlite;
  WriteLn('released: ', SQLiteLibraryHandle = 0, ' ', SQLiteLoadedLibrary = '');
  WriteLn('initialize: ', InitializeSqlite(), ' version >= 3.0.0: ', sqlite3_libversion_number() >= 3000000);
end;

procedure Check(R: Integer; const What: string; db: psqlite3);
begin
  if R <> SQLITE_OK then
    WriteLn(What, ': ', R, ' ', S(sqlite3_errmsg(db)));
end;

procedure Write_;
var
  db: psqlite3;
  St: psqlite3_stmt;
  Blob: array[0..999] of Byte;
  I: Integer;
begin
  WriteLn('== a new file');
  WriteLn('folder: ', ForceDirectories(Dir), ' ', DirectoryExists(Dir), ' file there: ', FileExists(FileName));
  WriteLn('open: ', sqlite3_open_v2(PAnsiChar(FileName), @db, SQLITE_OPEN_READWRITE or SQLITE_OPEN_CREATE, nil));
  Check(sqlite3_exec(db, 'create table things(id integer primary key, name text, price real, data blob)', nil, nil, nil), 'create', db);
  Check(sqlite3_prepare_v2(db, 'insert into things(name, price, data) values (?, ?, ?)', -1, @St, nil), 'prepare', db);
  for I := 0 to High(Blob) do
    Blob[I] := Byte(I * 7);
  sqlite3_bind_text(St, 1, PAnsiChar(Text8), -1, SQLITE_TRANSIENT);
  sqlite3_bind_double(St, 2, 12.5);
  sqlite3_bind_blob(St, 3, @Blob[0], Length(Blob), SQLITE_TRANSIENT);
  WriteLn('insert: ', sqlite3_step(St));
  sqlite3_reset(St);
  sqlite3_clear_bindings(St);
  sqlite3_bind_text(St, 1, 'second', -1, SQLITE_STATIC);
  sqlite3_bind_double(St, 2, 0.25);
  WriteLn('insert: ', sqlite3_step(St));
  sqlite3_finalize(St);
  WriteLn('autocommit: ', sqlite3_get_autocommit(db), ' total changes: ', sqlite3_total_changes(db));
  WriteLn('close: ', sqlite3_close(db));
  WriteLn('file there: ', FileExists(FileName));
end;

procedure ReadOnly;
var
  db: psqlite3;
  St: psqlite3_stmt;
  P: PByte;
  I, N, Bad, R: Integer;
begin
  WriteLn('== opened again, read-only');
  WriteLn('open: ', sqlite3_open_v2(PAnsiChar(FileName), @db, SQLITE_OPEN_READONLY, nil));
  Check(sqlite3_prepare_v2(db, 'select id, name, price, data from things order by id', -1, @St, nil), 'prepare', db);
  while sqlite3_step(St) = SQLITE_ROW do
  begin
    N := sqlite3_column_bytes(St, 3);
    P := sqlite3_column_blob(St, 3);
    Bad := 0;
    for I := 0 to N - 1 do
    begin
      if P^ <> Byte(I * 7) then
        Inc(Bad);
      Inc(P);
    end;
    WriteLn('  ', sqlite3_column_int(St, 0), ' text as written: ', S(sqlite3_column_text(St, 1)) = Text8, ' ',
      sqlite3_column_double(St, 2):0:2, ' blob ', N, ' bytes, ', Bad, ' wrong');
  end;
  sqlite3_finalize(St);
  R := sqlite3_exec(db, 'insert into things(name) values (''x'')', nil, nil, nil);
  WriteLn('write: ', R, ' ', S(sqlite3_errmsg(db)));
  WriteLn('close: ', sqlite3_close(db));
end;

procedure ReadWrite;
var
  db, mem: psqlite3;
  St: psqlite3_stmt;
  Blob: psqlite3_blob;
  Part: array[0..3] of Byte;
  Backup: psqlite3backup;
  R: Integer;
begin
  WriteLn('== opened again, read-write');
  WriteLn('open: ', sqlite3_open(PAnsiChar(FileName), @db));
  Check(sqlite3_exec(db, 'update things set price = price * 2', nil, nil, nil), 'update', db);
  WriteLn('updated: ', sqlite3_changes(db));
  Check(sqlite3_prepare_v2(db, 'select sum(price), count(*) from things', -1, @St, nil), 'prepare', db);
  if sqlite3_step(St) = SQLITE_ROW then
    WriteLn('sum ', sqlite3_column_double(St, 0):0:2, ' rows ', sqlite3_column_int(St, 1));
  sqlite3_finalize(St);
  { a blob read in pieces }
  R := sqlite3_blob_open(db, 'main', 'things', 'data', 1, 0, @Blob);
  WriteLn('blob open: ', R, ' bytes: ', sqlite3_blob_bytes(Blob));
  WriteLn('read at 10: ', sqlite3_blob_read(Blob, @Part[0], 4, 10), ' ', Part[0], ' ', Part[1], ' ', Part[2], ' ', Part[3]);
  WriteLn('read past the end: ', sqlite3_blob_read(Blob, @Part[0], 4, 998));
  WriteLn('blob close: ', sqlite3_blob_close(Blob));
  { the whole database copied into memory }
  WriteLn('memory: ', sqlite3_open(':memory:', @mem));
  Backup := sqlite3_backup_init(mem, 'main', db, 'main');
  WriteLn('backup: ', Backup <> nil);
  WriteLn('step: ', sqlite3_backup_step(Backup, -1), ' remaining: ', sqlite3_backup_remaining(Backup));
  WriteLn('finish: ', sqlite3_backup_finish(Backup));
  Check(sqlite3_prepare_v2(mem, 'select name from things order by id desc', -1, @St, nil), 'prepare', mem);
  while sqlite3_step(St) = SQLITE_ROW do
    WriteLn('  copied: ', S(sqlite3_column_text(St, 0)) = Text8, ' ', sqlite3_column_bytes(St, 0));
  sqlite3_finalize(St);
  WriteLn('close: ', sqlite3_close(mem), ' ', sqlite3_close(db));
end;

procedure Missing;
var
  db: psqlite3;
  R: Integer;
begin
  WriteLn('== a file that isn''t there');
  db := nil;
  R := sqlite3_open_v2(PAnsiChar(Dir + PathDelim + 'none.db'), @db, SQLITE_OPEN_READWRITE, nil);
  WriteLn('open: ', R, ' ', S(sqlite3_errmsg(db)));
  WriteLn('close: ', sqlite3_close(db));
  WriteLn('made: ', FileExists(Dir + PathDelim + 'none.db'));
end;

begin
  FileName := Dir + PathDelim + 'test.db';
  Text8 := #$CE#$95#$CE#$BB#$CE#$BB#$CE#$AC#$CE#$B4#$CE#$B1 + ' caf' + #$C3#$A9;
  if FileExists(FileName) then
    DeleteFile(FileName);
  Loading;
  Write_;
  ReadOnly;
  ReadWrite;
  Missing;
  WriteLn('== cleaning up');
  WriteLn('delete: ', DeleteFile(FileName), ' ', FileExists(FileName));
  WriteLn('remove folder: ', RemoveDir(Dir), ' ', DirectoryExists(Dir));
  ReleaseSqlite;
end.
