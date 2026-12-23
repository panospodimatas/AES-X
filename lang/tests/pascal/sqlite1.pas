program sqlite1;
// not: tos (SQLite isn't built for the Atari)
{ The sqlite3 unit: a database in memory -- statements prepared, bound (integers, Int64, Double, UTF-8 text,
  blobs, NULL), stepped and read back with their types and names; errors; sqlite3_exec with a callback;
  transactions; the program's own SQL functions (scalar and aggregate); GROUP BY; 1000 rows in a transaction;
  sqlite3_get_table; the "..." functions sqlite3_config, sqlite3_db_config, sqlite3_log, sqlite3_test_control. }

uses
  SysUtils, ctypes, sqlite3;

type
  TValues = array[0..63] of psqlite3_value;
  PValues = ^TValues;
  TTexts = array[0..63] of PAnsiChar;
  PTexts = ^TTexts;

var
  db: psqlite3;

{ a C string as text; bytes above 127 as <hex> (Free Pascal on Windows would convert them as it writes) }
function S(P: PAnsiChar): string;
const
  Digits: array[0..15] of Char = '0123456789ABCDEF';
begin
  if P = nil then
  begin
    Result := '(nil)';
    Exit;
  end;
  Result := '';
  while P^ <> #0 do
  begin
    if Ord(P^) < 128 then
      Result := Result + P^
    else
      Result := Result + '<' + Digits[Ord(P^) shr 4] + Digits[Ord(P^) and 15] + '>';
    Inc(P);
  end;
end;

function Hex(P: PByte; N: Integer): string;
const
  Digits: array[0..15] of Char = '0123456789ABCDEF';
var
  I: Integer;
begin
  Result := '';
  for I := 0 to N - 1 do
  begin
    Result := Result + Digits[P^ shr 4] + Digits[P^ and 15];
    Inc(P);
  end;
end;

procedure Exec(const SQL: string);
var
  E: PAnsiChar;
  R: Integer;
begin
  E := nil;
  R := sqlite3_exec(db, PAnsiChar(SQL), nil, nil, @E);
  if R <> SQLITE_OK then
    WriteLn('exec ', R, ': ', S(E));
  if E <> nil then
    sqlite3_free(E);
end;

function Count(const SQL: string): Int64;
var
  St: psqlite3_stmt;
begin
  Result := -1;
  if sqlite3_prepare_v2(db, PAnsiChar(SQL), -1, @St, nil) = SQLITE_OK then
  begin
    if sqlite3_step(St) = SQLITE_ROW then
      Result := sqlite3_column_int64(St, 0);
    sqlite3_finalize(St);
  end;
end;

{ SQLite's log: SQLite writes its own messages there too, which depend on its version: only ours are shown }
procedure LogCallback(user: pointer; code: cint; msg: PAnsiChar); cdecl;
begin
  if code = 4242 then
    WriteLn('  log ', PAnsiChar(user), ' ', code, ' ', S(msg));
end;

procedure Library_;
const
  Tag: PAnsiChar = 'tag';
var
  R: Integer;
  Opt: QWord;
begin
  WriteLn('== library');
  { (before SQLite is initialized: sqlite3_config is refused after) }
  WriteLn('config log: ', sqlite3_config(SQLITE_CONFIG_LOG, @LogCallback, Tag));
  sqlite3_log(4242, 'a message of our own');
  WriteLn('version >= 3.0.0: ', sqlite3_libversion_number >= 3000000);
  WriteLn('version text: ', sqlite3_libversion <> nil, ' ', (S(sqlite3_version) = S(sqlite3_libversion)));
  WriteLn('complete: ', sqlite3_complete('select 1;'), ' ', sqlite3_complete('select 1'));
  WriteLn('errstr: ', S(sqlite3_errstr(SQLITE_CONSTRAINT)), ' / ', S(sqlite3_errstr(SQLITE_BUSY)));
  R := sqlite3_open(':memory:', @db);
  WriteLn('open: ', R, ' ', db <> nil);
  WriteLn('autocommit: ', sqlite3_get_autocommit(db));
  WriteLn('test control, byte order: ', sqlite3_test_control(SQLITE_TESTCTRL_BYTEORDER, []));
  Opt := 12345;
  R := sqlite3_test_control(16 { SQLITE_TESTCTRL_GETOPT: not in Free Pascal 3.2.2 }, [db, @Opt]);
  WriteLn('test control, optimizations: ', R, ' ', Opt < 12345);
end;

procedure Insert;
const
  Blob: array[0..4] of Byte = ($00, $01, $7F, $80, $FF);
var
  St: psqlite3_stmt;
  T: string;
begin
  WriteLn('== insert');
  Exec('create table t(id integer primary key, i integer, big integer, d real, s text, b blob, n)');
  WriteLn('prepare: ', sqlite3_prepare_v2(db, 'insert into t(i, big, d, s, b, n) values (?, ?, ?, :text, ?, ?)', -1, @St, nil));
  WriteLn('parameters: ', sqlite3_bind_parameter_count(St), ' ', S(sqlite3_bind_parameter_name(St, 4)), ' ',
    sqlite3_bind_parameter_index(St, ':text'), ' ', S(sqlite3_bind_parameter_name(St, 1)));
  T := 'caf' + #$C3#$A9 + ' na' + #$C3#$AF + 've ' + #$CE#$B1#$CE#$B2#$CE#$B3;
  sqlite3_bind_int(St, 1, -42);
  sqlite3_bind_int64(St, 2, Int64(1234567890123456789));
  sqlite3_bind_double(St, 3, 3.25);
  sqlite3_bind_text(St, 4, PAnsiChar(T), -1, SQLITE_TRANSIENT);
  sqlite3_bind_blob(St, 5, @Blob[0], 5, SQLITE_STATIC);
  sqlite3_bind_null(St, 6);
  T := 'overwritten after the bind';
  WriteLn('step: ', sqlite3_step(St), ' changes: ', sqlite3_changes(db), ' rowid: ', sqlite3_last_insert_rowid(db));
  WriteLn('reset: ', sqlite3_reset(St), ' clear: ', sqlite3_clear_bindings(St));
  sqlite3_bind_int(St, 1, 7);
  sqlite3_bind_int64(St, 2, -9000000000);
  sqlite3_bind_double(St, 3, -0.5);
  sqlite3_bind_text(St, 4, 'plain', 3, SQLITE_STATIC);
  WriteLn('step: ', sqlite3_step(St), ' changes: ', sqlite3_changes(db), ' rowid: ', sqlite3_last_insert_rowid(db));
  WriteLn('finalize: ', sqlite3_finalize(St));
  Exec('insert into t(id, i, s) values (10, 1, ''ten'')');
  WriteLn('rowid: ', sqlite3_last_insert_rowid(db), ' total changes: ', sqlite3_total_changes(db));
end;

procedure ShowColumn(St: psqlite3_stmt; C: Integer);
var
  Ty, N: Integer;
begin
  Ty := sqlite3_column_type(St, C);
  Write('  ', S(sqlite3_column_name(St, C)), ' (', Ty, '): ');
  case Ty of
    SQLITE_INTEGER: WriteLn(sqlite3_column_int64(St, C), ' int ', sqlite3_column_int(St, C));
    SQLITE_FLOAT: WriteLn(sqlite3_column_double(St, C):0:3);
    SQLITE_TEXT:
      begin
        N := sqlite3_column_bytes(St, C);
        WriteLn(S(sqlite3_column_text(St, C)), ' [', N, ' bytes ', Hex(PByte(sqlite3_column_text(St, C)), N), ']');
      end;
    SQLITE_BLOB:
      begin
        N := sqlite3_column_bytes(St, C);
        WriteLn(N, ' bytes ', Hex(sqlite3_column_blob(St, C), N));
      end;
    SQLITE_NULL: WriteLn('NULL ', S(sqlite3_column_text(St, C)), ' ', sqlite3_column_bytes(St, C));
  end;
end;

procedure Select;
var
  St: psqlite3_stmt;
  C, R: Integer;
begin
  WriteLn('== select');
  sqlite3_prepare_v2(db, 'select * from t order by id', -1, @St, nil);
  WriteLn('columns: ', sqlite3_column_count(St));
  for C := 0 to sqlite3_column_count(St) - 1 do
    WriteLn('  ', C, ' ', S(sqlite3_column_name(St, C)), ' ', S(sqlite3_column_decltype(St, C)));
  WriteLn('sql: ', S(sqlite3_sql(St)));
  R := sqlite3_step(St);
  while R = SQLITE_ROW do
  begin
    WriteLn('row, data count ', sqlite3_data_count(St));
    for C := 0 to sqlite3_column_count(St) - 1 do
      ShowColumn(St, C);
    R := sqlite3_step(St);
  end;
  WriteLn('end: ', R);
  sqlite3_finalize(St);
  { a text column read as a number, a number read as text }
  sqlite3_prepare_v2(db, 'select ''12abc'', 2.5, 40 + 2', -1, @St, nil);
  sqlite3_step(St);
  WriteLn('conversions: ', sqlite3_column_int(St, 0), ' ', S(sqlite3_column_text(St, 1)), ' ', S(sqlite3_column_text(St, 2)),
    ' ', sqlite3_column_double(St, 2):0:1);
  sqlite3_finalize(St);
end;

procedure Errors;
var
  St: psqlite3_stmt;
  E: PAnsiChar;
  R: Integer;
begin
  WriteLn('== errors');
  St := nil;
  R := sqlite3_prepare_v2(db, 'selec 1', -1, @St, nil);
  WriteLn('prepare: ', R, ' ', St = nil);
  WriteLn('errcode: ', sqlite3_errcode(db), ' ', S(sqlite3_errmsg(db)));
  WriteLn('prepare: ', sqlite3_prepare_v2(db, 'select * from nosuchtable', -1, @St, nil));
  WriteLn('errmsg: ', S(sqlite3_errmsg(db)));
  sqlite3_prepare_v2(db, 'insert into t(id) values (1)', -1, @St, nil);
  WriteLn('step: ', sqlite3_step(St), ' errcode: ', sqlite3_errcode(db), ' extended: ', sqlite3_extended_errcode(db),
    ' (', SQLITE_CONSTRAINT_PRIMARYKEY, ')');
  WriteLn('errmsg: ', S(sqlite3_errmsg(db)));
  WriteLn('finalize: ', sqlite3_finalize(St));
  E := nil;
  R := sqlite3_exec(db, 'create table t(x)', nil, nil, @E);
  WriteLn('exec: ', R, ' ', S(E));
  sqlite3_free(E);
  R := sqlite3_prepare_v2(db, 'select ?', -1, @St, nil);
  WriteLn('bind out of range: ', R, ' ', sqlite3_bind_int(St, 2, 1));
  sqlite3_finalize(St);
end;

function RowCallback(user: pointer; cols: cint; values, name: ppansichar): cint; cdecl;
var
  I: Integer;
begin
  Inc(PInteger(user)^);
  Write('  row', PInteger(user)^, ':');
  for I := 0 to cols - 1 do
    Write(' ', S(PTexts(name)^[I]), '=', S(PTexts(values)^[I]));
  WriteLn;
  Result := 0;
end;

function StopCallback(user: pointer; cols: cint; values, name: ppansichar): cint; cdecl;
begin
  Inc(PInteger(user)^);
  Result := 1;
end;

procedure Callbacks;
var
  N, R: Integer;
  E: PAnsiChar;
begin
  WriteLn('== exec with a callback');
  N := 0;
  R := sqlite3_exec(db, 'select id, s, n from t order by id', @RowCallback, @N, nil);
  WriteLn('exec: ', R, ' rows: ', N);
  N := 0;
  E := nil;
  R := sqlite3_exec(db, 'select id from t', @StopCallback, @N, @E);
  WriteLn('stopped: ', R, ' rows: ', N, ' ', S(E));
  sqlite3_free(E);
end;

procedure Transactions;
begin
  WriteLn('== transactions');
  WriteLn('rows: ', Count('select count(*) from t'));
  Exec('begin');
  WriteLn('autocommit in a transaction: ', sqlite3_get_autocommit(db));
  Exec('insert into t(i) values (100)');
  Exec('insert into t(i) values (101)');
  WriteLn('rows inside: ', Count('select count(*) from t'));
  Exec('rollback');
  WriteLn('rows after rollback: ', Count('select count(*) from t'), ' autocommit: ', sqlite3_get_autocommit(db));
  Exec('begin');
  Exec('insert into t(i) values (102)');
  Exec('commit');
  WriteLn('rows after commit: ', Count('select count(*) from t'));
  Exec('savepoint a');
  Exec('delete from t');
  Exec('rollback to a');
  Exec('release a');
  WriteLn('rows after rollback to a savepoint: ', Count('select count(*) from t'));
end;

procedure Twice(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
var
  A: psqlite3_value;
begin
  A := PValues(V)^[0];
  case sqlite3_value_type(A) of
    SQLITE_INTEGER: sqlite3_result_int64(ctx, sqlite3_value_int64(A) * 2);
    SQLITE_FLOAT: sqlite3_result_double(ctx, sqlite3_value_double(A) * 2);
    SQLITE_NULL: sqlite3_result_null(ctx);
  else
    sqlite3_result_error(ctx, 'twice: a number expected', -1);
  end;
end;

procedure Greet(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
var
  T: string;
begin
  T := string(PAnsiChar(sqlite3_value_text(PValues(V)^[0])));
  T := PAnsiChar(sqlite3_user_data(ctx)) + T + '!';
  sqlite3_result_text(ctx, PAnsiChar(T), Length(T), SQLITE_TRANSIENT);
end;

procedure SumSqStep(ctx: psqlite3_context; N: cint; V: ppsqlite3_value); cdecl;
var
  P: PInt64;
begin
  P := sqlite3_aggregate_context(ctx, SizeOf(Int64));
  P^ := P^ + sqlite3_value_int64(PValues(V)^[0]) * sqlite3_value_int64(PValues(V)^[0]);
end;

procedure SumSqFinal(ctx: psqlite3_context); cdecl;
var
  P: PInt64;
begin
  P := sqlite3_aggregate_context(ctx, 0);
  if P = nil then
    sqlite3_result_int64(ctx, 0)
  else
    sqlite3_result_int64(ctx, P^);
end;

procedure ShowQuery(const SQL: string);
var
  St: psqlite3_stmt;
  C, R: Integer;
begin
  R := sqlite3_prepare_v2(db, PAnsiChar(SQL), -1, @St, nil);
  if R <> SQLITE_OK then
  begin
    WriteLn('  prepare ', R, ': ', S(sqlite3_errmsg(db)));
    Exit;
  end;
  R := sqlite3_step(St);
  while R = SQLITE_ROW do
  begin
    Write(' ');
    for C := 0 to sqlite3_column_count(St) - 1 do
      Write(' ', S(sqlite3_column_text(St, C)));
    WriteLn;
    R := sqlite3_step(St);
  end;
  if R <> SQLITE_DONE then
    WriteLn('  step ', R, ': ', S(sqlite3_errmsg(db)));
  sqlite3_finalize(St);
end;

procedure Functions;
const
  Hello: PAnsiChar = 'hello, ';
begin
  WriteLn('== functions of the program''s own');
  WriteLn('twice: ', sqlite3_create_function(db, 'twice', 1, SQLITE_UTF8 or SQLITE_DETERMINISTIC, nil, @Twice, nil, nil));
  WriteLn('greet: ', sqlite3_create_function(db, 'greet', 1, SQLITE_UTF8, Hello, @Greet, nil, nil));
  WriteLn('sumsq: ', sqlite3_create_function_v2(db, 'sumsq', 1, SQLITE_UTF8, nil, nil, @SumSqStep, @SumSqFinal, nil));
  ShowQuery('select twice(21), twice(1.25), twice(null) is null, greet(''world'')');
  ShowQuery('select twice(''x'')');
  ShowQuery('select sumsq(value) from (select 1 as value union all select 2 union all select 3)');
  ShowQuery('select sumsq(i) from t where 0');
  ShowQuery('select id, twice(id) from t order by id');
end;

procedure Aggregates;
begin
  WriteLn('== aggregates');
  Exec('create table sales(region text, amount integer)');
  Exec('insert into sales values (''north'', 10), (''south'', 5), (''north'', 7), (''east'', 1), (''south'', 20), (''north'', 3)');
  ShowQuery('select count(*), sum(amount), min(amount), max(amount), avg(amount) from sales');
  ShowQuery('select region, count(*), sum(amount) from sales group by region order by region');
  ShowQuery('select region, sum(amount) as total from sales group by region having total > 10 order by total desc');
  ShowQuery('select group_concat(amount, ''+'') from (select amount from sales order by amount)');
end;

procedure Bulk;
var
  St: psqlite3_stmt;
  I, Bad: Integer;
  T: string;
begin
  WriteLn('== 1000 rows in a transaction');
  Exec('create table bulk(k integer primary key, v integer, name text)');
  Exec('begin');
  sqlite3_prepare_v2(db, 'insert into bulk(v, name) values (?1, ?2)', -1, @St, nil);
  Bad := 0;
  for I := 1 to 1000 do
  begin
    T := 'item' + IntToStr(I);
    sqlite3_bind_int(St, 1, I * 3);
    sqlite3_bind_text(St, 2, PAnsiChar(T), -1, SQLITE_TRANSIENT);
    if sqlite3_step(St) <> SQLITE_DONE then
      Inc(Bad);
    sqlite3_reset(St);
  end;
  sqlite3_finalize(St);
  Exec('commit');
  WriteLn('failed steps: ', Bad, ' last rowid: ', sqlite3_last_insert_rowid(db));
  ShowQuery('select count(*), sum(v), min(v), max(v), max(name) from bulk');
  ShowQuery('select name from bulk where k in (1, 500, 1000) order by k');
  Exec('update bulk set v = v + 1 where k % 10 = 0');
  WriteLn('updated: ', sqlite3_changes(db));
  Exec('delete from bulk where k > 900');
  WriteLn('deleted: ', sqlite3_changes(db), ' left: ', Count('select count(*) from bulk'));
end;

procedure Table;
var
  R: PPAnsiChar;
  NRow, NCol, I: cint;
  E: PAnsiChar;
begin
  WriteLn('== sqlite3_get_table');
  E := nil;
  I := sqlite3_get_table(db, 'select region, sum(amount) from sales group by region order by 1', @R, @NRow, @NCol, @E);
  WriteLn('get_table: ', I);
  WriteLn('rows ', NRow, ' columns ', NCol);
  for I := 0 to (NRow + 1) * NCol - 1 do
    Write(' ', S(PTexts(R)^[I]));
  WriteLn;
  sqlite3_free_table(R);
end;

procedure Config;
var
  Res: cint;
begin
  WriteLn('== sqlite3_config, sqlite3_db_config');
  { (SQLite is initialized by now: sqlite3_config is refused) }
  WriteLn('config after initialize: ', sqlite3_config(SQLITE_CONFIG_URI, 1));
  Res := -1;
  WriteLn('enable foreign keys: ', sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_FKEY, 1, @Res), ' ', Res);
  Res := -1;
  WriteLn('query triggers: ', sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_TRIGGER, -1, @Res), ' ', Res);
  Exec('create table parent(id integer primary key)');
  Exec('create table child(pid integer references parent(id))');
  Exec('insert into child values (5)');
  Res := -1;
  WriteLn('disable foreign keys: ', sqlite3_db_config(db, SQLITE_DBCONFIG_ENABLE_FKEY, 0, @Res), ' ', Res);
  Exec('insert into child values (6)');
  WriteLn('children: ', Count('select count(*) from child'));
end;

begin
  Library_;
  Insert;
  Select;
  Errors;
  Callbacks;
  Transactions;
  Functions;
  Aggregates;
  Bulk;
  Table;
  Config;
  WriteLn('close: ', sqlite3_close(db));
end.
