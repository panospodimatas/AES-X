unit SQLite3Conn;
{ gxPascal's SQLite3Conn: SQLDB's connection to SQLite, by Free Pascal's names. SQLite is part of the run
  time: there is no library to install or to load.

  A field's type comes from its column's declared type, as in Free Pascal (VARCHAR(20) a string, TEXT a memo,
  DATE a date ...); a column of an expression has the type of the first row's value. Dates are written as
  Julian day numbers, and read as these or as text ('2026-12-31 23:59:59') }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, DB, BufDataset, SQLDB, SQLite3Dyn;

const
  { the last of SQLite's codes for errors }
  SQLiteErrorMax = 99;

type
  TStringArray = array of string;
  PStringArray = ^TStringArray;
  TArrayStringArray = array of TStringArray;
  PArrayStringArray = ^TArrayStringArray;

  TSQLiteOpenFlag = (sofReadOnly, sofReadWrite, sofCreate, sofNoMutex, sofFullMutex, sofSharedCache,
    sofPrivateCache, sofURI, sofMemory);
  TSQLiteOpenFlags = set of TSQLiteOpenFlag;

const
  DefaultOpenFlags = [sofReadWrite, sofCreate];

type
  TSQLite3Connection = class(TSQLConnection)
  private
    FHandle: psqlite3;
    FOpenFlags: TSQLiteOpenFlags;
    FVFS: string;
    function NativeOpenFlags: Integer;
    procedure SetOpenFlags(AValue: TSQLiteOpenFlags);
    procedure SetVFS(const AValue: string);
    procedure ReadPrimaryKey(const Schema, Table: string; Key: TStrings);
    procedure AddIndexDef(IndexDefs: TIndexDefs; const AName: string; Unique: Boolean; Key: TStrings);
    function RequiredColumns(FieldDefs: TFieldDefs): TStringList;
  protected
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    function GetHandle: Pointer; override;
    function GetConnectionCharSet: string; override;
    function AllocateCursorHandle: TSQLCursor; override;
    procedure DeAllocateCursorHandle(var Cursor: TSQLCursor); override;
    function AllocateTransactionHandle: TSQLHandle; override;
    function StrToStatementType(S: string): TStatementType; override;
    procedure PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
      AParams: TParams); override;
    procedure UnPrepareStatement(Cursor: TSQLCursor); override;
    procedure Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams); override;
    function Fetch(Cursor: TSQLCursor): Boolean; override;
    procedure AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs); override;
    function LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
      Boolean; override;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
      ATransaction: TSQLTransaction); override;
    function GetTransactionHandle(Trans: TSQLHandle): Pointer; override;
    function Commit(Trans: TSQLHandle): Boolean; override;
    function RollBack(Trans: TSQLHandle): Boolean; override;
    function StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean; override;
    procedure CommitRetaining(Trans: TSQLHandle); override;
    procedure RollBackRetaining(Trans: TSQLHandle); override;
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    function RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean; override;
    { raises SQLite's error unless AError is SQLITE_OK }
    procedure CheckError(const AError: Integer);
    { the rows ASQL gives, as texts }
    function StringsQuery(const ASQL: string): TArrayStringArray;
    procedure ExecSQL(const ASQL: string);
    function GetAlwaysUseBigint: Boolean; virtual;
    procedure SetAlwaysUseBigint(AValue: Boolean); virtual;
  public
    constructor Create(AOwner: TComponent); override;
    procedure GetFieldNames(const TableName: string; List: TStrings); override;
    function GetConnectionInfo(InfoType: TConnInfoType): string; override;
    procedure CreateDB; override;
    procedure DropDB; override;
    function GetInsertID: Int64;
    { A way of comparing texts, for COLLATE; with eTextRep 0 our own, which compares UTF-8 texts }
    procedure CreateCollation(const CollationName: string; eTextRep: Integer; Arg: Pointer = nil;
      Compare: xCompare = nil);
    procedure LoadExtension(const LibraryFile: string);
  published
    property OpenFlags: TSQLiteOpenFlags read FOpenFlags write SetOpenFlags default DefaultOpenFlags;
    property VFS: string read FVFS write SetVFS;
    { All whole numbers as ftLargeint }
    property AlwaysUseBigint: Boolean read GetAlwaysUseBigint write SetAlwaysUseBigint;
  end;

  TSQLite3ConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

implementation

uses
  SysUtils, DateUtils, Variants, DBConst, FmtBCD, SQLTypes;

const
  { Julian day 0 }
  JulianEpoch = -2415018.5;
  SUseBigint = 'AlwaysUseBigint';

type
  { a query's protected parts }
  TQueryParts = class(TCustomSQLQuery);

  { A statement }
  TSQLite3Cursor = class(TSQLCursor)
  private
    FConnection: TSQLite3Connection;
    FStatement: psqlite3_stmt;
    { which parameter each ? is }
    FBinding: TParamBinding;
    FChanged: TRowsCount;
    { at a row; and at the first one, which running the statement got }
    FHasRow, FFirst: Boolean;
    procedure Prepare(SQL: string; AParams: TParams);
    procedure UnPrepare;
    procedure Bind(N: Integer; P: TParam);
    procedure Run(AParams: TParams);
    procedure Step;
    function NextRow: Boolean;
  end;

{ --- statements --- }

procedure TSQLite3Cursor.Prepare(SQL: string; AParams: TParams);
begin
  FBinding := nil;
  if (AParams <> nil) and (AParams.Count > 0) then
    SQL := AParams.ParseSQL(SQL, False, False, False, psInterbase, FBinding);
  FConnection.Log(detActualSQL, SQL);
  FConnection.CheckError(sqlite3_prepare_v2(FConnection.FHandle, PChar(SQL), Length(SQL), @FStatement, nil));
  FPrepared := True;
end;

procedure TSQLite3Cursor.UnPrepare;
begin
  sqlite3_finalize(FStatement);
  FStatement := nil;
  FPrepared := False;
end;

{ P's value for the Nth ?, counted from 1 }
procedure TSQLite3Cursor.Bind(N: Integer; P: TParam);
var
  S: string;
  R: Integer;
begin
  if P.IsNull then
    R := sqlite3_bind_null(FStatement, N)
  else
    case P.DataType of
      ftInteger, ftAutoInc, ftSmallint, ftWord: R := sqlite3_bind_int(FStatement, N, P.AsInteger);
      ftBoolean: R := sqlite3_bind_int(FStatement, N, Ord(P.AsBoolean));
      ftLargeint: R := sqlite3_bind_int64(FStatement, N, P.AsLargeInt);
      ftBCD, ftFloat, ftCurrency: R := sqlite3_bind_double(FStatement, N, P.AsFloat);
      ftDate, ftTime, ftDateTime: R := sqlite3_bind_double(FStatement, N, P.AsFloat - JulianEpoch);
      ftFMTBcd:
        begin
          S := BCDToStr(P.AsFMTBCD, FConnection.FSQLFormatSettings);
          R := sqlite3_bind_text(FStatement, N, PChar(S), Length(S), SQLITE_TRANSIENT);
        end;
      ftString, ftFixedChar, ftMemo, ftWideString, ftFixedWideChar, ftWideMemo:
        begin
          S := P.AsString;
          R := sqlite3_bind_text(FStatement, N, PChar(S), Length(S), SQLITE_TRANSIENT);
        end;
      ftBytes, ftVarBytes, ftBlob:
        begin
          S := P.AsString;
          R := sqlite3_bind_blob(FStatement, N, PChar(S), Length(S), SQLITE_TRANSIENT);
        end;
    else
      DatabaseErrorFmt(SUnsupportedParameter, [Fieldtypenames[P.DataType]], FConnection);
    end;
  FConnection.CheckError(R);
end;

procedure TSQLite3Cursor.Step;
var
  R: Integer;
begin
  R := sqlite3_step(FStatement);
  FHasRow := R = SQLITE_ROW;
  if not FHasRow and (R <> SQLITE_DONE) then
    FConnection.CheckError(sqlite3_reset(FStatement));
end;

procedure TSQLite3Cursor.Run(AParams: TParams);
var
  I: Integer;
begin
  sqlite3_reset(FStatement); { (what it gives is the last run's error) }
  for I := 0 to High(FBinding) do
    Bind(I + 1, AParams[FBinding[I]]);
  FConnection.LogParams(AParams);
  Step;
  FFirst := FHasRow;
  FSelectable := sqlite3_column_count(FStatement) > 0;
  FChanged := sqlite3_changes(FConnection.FHandle);
end;

function TSQLite3Cursor.NextRow: Boolean;
begin
  if FHasRow and not FFirst then
    Step;
  FFirst := False;
  Result := FHasRow;
end;

{ --- the connection --- }

constructor TSQLite3Connection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnOptions := [sqEscapeRepeat, sqEscapeSlash, sqImplicitTransaction, sqLastInsertID, sqSequences];
  FOpenFlags := DefaultOpenFlags;
end;

procedure TSQLite3Connection.CheckError(const AError: Integer);
begin
  if AError <> SQLITE_OK then
    raise ESQLDatabaseError.CreateFmt(StrPas(sqlite3_errmsg(FHandle)), [], Self,
      sqlite3_extended_errcode(FHandle), '');
end;

procedure TSQLite3Connection.SetOpenFlags(AValue: TSQLiteOpenFlags);
begin
  if FOpenFlags = AValue then
    Exit;
  CheckDisConnected;
  FOpenFlags := AValue;
end;

procedure TSQLite3Connection.SetVFS(const AValue: string);
begin
  if FVFS = AValue then
    Exit;
  CheckDisConnected;
  FVFS := AValue;
end;

function TSQLite3Connection.GetAlwaysUseBigint: Boolean;
begin
  Result := Params.Values[SUseBigint] = '1';
end;

procedure TSQLite3Connection.SetAlwaysUseBigint(AValue: Boolean);
var
  I: Integer;
begin
  I := Params.IndexOfName(SUseBigint);
  if AValue then
    Params.Values[SUseBigint] := '1'
  else if I >= 0 then
    Params.Delete(I);
end;

function TSQLite3Connection.NativeOpenFlags: Integer;
const
  Native: array[TSQLiteOpenFlag] of Integer = (SQLITE_OPEN_READONLY, SQLITE_OPEN_READWRITE,
    SQLITE_OPEN_CREATE, SQLITE_OPEN_NOMUTEX, SQLITE_OPEN_FULLMUTEX, SQLITE_OPEN_SHAREDCACHE,
    SQLITE_OPEN_PRIVATECACHE, SQLITE_OPEN_URI, SQLITE_OPEN_MEMORY);
var
  F: TSQLiteOpenFlag;
begin
  Result := 0;
  for F := Low(TSQLiteOpenFlag) to High(TSQLiteOpenFlag) do
    if F in FOpenFlags then
      Result := Result or Native[F];
end;

procedure TSQLite3Connection.DoInternalConnect;
var
  Vfs: PChar;
begin
  inherited DoInternalConnect;
  InitializeSqlite;
  Vfs := nil;
  if FVFS <> '' then
    Vfs := PChar(FVFS);
  try
    CheckError(sqlite3_open_v2(PChar(DatabaseName), @FHandle, NativeOpenFlags, Vfs));
  except
    { SQLite gives a handle even when it can't open the file }
    sqlite3_close(FHandle);
    FHandle := nil;
    raise;
  end;
  if Params.IndexOfName('foreign_keys') >= 0 then
    ExecSQL('PRAGMA foreign_keys = ' + Params.Values['foreign_keys']);
end;

procedure TSQLite3Connection.DoInternalDisconnect;
begin
  inherited DoInternalDisconnect;
  if FHandle = nil then
    Exit;
  CheckError(sqlite3_close(FHandle));
  FHandle := nil;
  ReleaseSqlite;
end;

procedure TSQLite3Connection.CreateDB;
begin
  CheckDisConnected;
  InitializeSqlite;
  try
    try
      CheckError(sqlite3_open(PChar(DatabaseName), @FHandle));
    finally
      sqlite3_close(FHandle);
      FHandle := nil;
    end;
  finally
    ReleaseSqlite;
  end;
end;

procedure TSQLite3Connection.DropDB;
begin
  CheckDisConnected;
  DeleteFile(DatabaseName);
end;

function TSQLite3Connection.GetHandle: Pointer;
begin
  Result := FHandle;
end;

function TSQLite3Connection.GetConnectionCharSet: string;
begin
  Result := 'utf8';
end;

function TSQLite3Connection.GetConnectionInfo(InfoType: TConnInfoType): string;
begin
  case InfoType of
    citServerType: Result := TSQLite3ConnectionDef.TypeName;
    citServerVersion, citClientVersion: Result := IntToStr(sqlite3_libversion_number());
    citServerVersionString: Result := StrPas(sqlite3_libversion());
    citClientName:
      begin
        InitializeSqlite;
        Result := TSQLite3ConnectionDef.LoadedLibraryName;
        ReleaseSqlite;
      end;
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

{ --- SQL of its own --- }

procedure TSQLite3Connection.ExecSQL(const ASQL: string);
begin
  if sqlite3_exec(FHandle, PChar(ASQL), nil, nil, nil) <> SQLITE_OK then
    DatabaseError(StrPas(sqlite3_errmsg(FHandle)));
end;

function TSQLite3Connection.StringsQuery(const ASQL: string): TArrayStringArray;
var
  St: psqlite3_stmt;
  I, N: Integer;
begin
  Result := nil;
  CheckError(sqlite3_prepare_v2(FHandle, PChar(ASQL), Length(ASQL), @St, nil));
  try
    while sqlite3_step(St) = SQLITE_ROW do
    begin
      N := Length(Result);
      SetLength(Result, N + 1);
      SetLength(Result[N], sqlite3_column_count(St));
      for I := 0 to High(Result[N]) do
        Result[N][I] := StrPas(sqlite3_column_text(St, I));
    end;
  finally
    I := sqlite3_finalize(St);
  end;
  CheckError(I);
end;

{ --- transactions --- }

function TSQLite3Connection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TSQLHandle.Create;
end;

function TSQLite3Connection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
end;

function TSQLite3Connection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  ExecSQL('BEGIN');
  Result := True;
end;

function TSQLite3Connection.Commit(Trans: TSQLHandle): Boolean;
begin
  ExecSQL('COMMIT');
  Result := True;
end;

function TSQLite3Connection.RollBack(Trans: TSQLHandle): Boolean;
begin
  ExecSQL('ROLLBACK');
  Result := True;
end;

procedure TSQLite3Connection.CommitRetaining(Trans: TSQLHandle);
begin
  Commit(Trans);
  ExecSQL('BEGIN');
end;

procedure TSQLite3Connection.RollBackRetaining(Trans: TSQLHandle);
begin
  RollBack(Trans);
  ExecSQL('BEGIN');
end;

{ --- SQLDB's statements --- }

function TSQLite3Connection.StrToStatementType(S: string): TStatementType;
begin
  if SameText(S, 'pragma') then
    Result := stSelect
  else
    Result := inherited StrToStatementType(S);
end;

function TSQLite3Connection.AllocateCursorHandle: TSQLCursor;
var
  C: TSQLite3Cursor;
begin
  C := TSQLite3Cursor.Create;
  C.FConnection := Self;
  Result := C;
end;

procedure TSQLite3Connection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  FreeAndNil(Cursor);
end;

procedure TSQLite3Connection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction;
  Buf: string; AParams: TParams);
begin
  TSQLite3Cursor(Cursor).Prepare(Buf, AParams);
end;

procedure TSQLite3Connection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  TSQLite3Cursor(Cursor).UnPrepare;
end;

procedure TSQLite3Connection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
begin
  TSQLite3Cursor(Cursor).Run(AParams);
end;

function TSQLite3Connection.Fetch(Cursor: TSQLCursor): Boolean;
begin
  Result := TSQLite3Cursor(Cursor).NextRow;
end;

function TSQLite3Connection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  Result := -1;
  if Cursor <> nil then
    Result := TSQLite3Cursor(Cursor).FChanged;
end;

function TSQLite3Connection.GetInsertID: Int64;
begin
  Result := sqlite3_last_insert_rowid(FHandle);
end;

function TSQLite3Connection.RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean;
begin
  Field.AsLargeInt := GetInsertID;
  Result := True;
end;

{ --- the fields --- }

type
  TDeclared = record
    Name: string;
    FieldType: TFieldType;
  end;

const
  { by what the declared type starts with; the first that fits }
  Declared: array[0..27] of TDeclared = (
    (Name: 'INT'; FieldType: ftInteger), (Name: 'LARGEINT'; FieldType: ftLargeint),
    (Name: 'BIGINT'; FieldType: ftLargeint), (Name: 'SMALLINT'; FieldType: ftSmallint),
    (Name: 'TINYINT'; FieldType: ftSmallint), (Name: 'WORD'; FieldType: ftWord),
    (Name: 'BOOLEAN'; FieldType: ftBoolean), (Name: 'REAL'; FieldType: ftFloat),
    (Name: 'FLOAT'; FieldType: ftFloat), (Name: 'DOUBLE'; FieldType: ftFloat),
    (Name: 'TIMESTAMP'; FieldType: ftDateTime), (Name: 'DATETIME'; FieldType: ftDateTime),
    (Name: 'DATE'; FieldType: ftDate), (Name: 'TIME'; FieldType: ftTime),
    (Name: 'CURRENCY'; FieldType: ftCurrency), (Name: 'MONEY'; FieldType: ftCurrency),
    (Name: 'VARCHAR'; FieldType: ftString), (Name: 'CHAR'; FieldType: ftFixedChar),
    (Name: 'NUMERIC'; FieldType: ftBCD), (Name: 'DECIMAL'; FieldType: ftBCD),
    (Name: 'TEXT'; FieldType: ftMemo), (Name: 'CLOB'; FieldType: ftMemo), (Name: 'BLOB'; FieldType: ftBlob),
    (Name: 'NCHAR'; FieldType: ftFixedWideChar), (Name: 'NVARCHAR'; FieldType: ftWideString),
    (Name: 'NCLOB'; FieldType: ftWideMemo), (Name: 'VARBINARY'; FieldType: ftVarBytes),
    (Name: 'BINARY'; FieldType: ftBytes));

function TypeOfDeclared(const S: string): TFieldType;
var
  I: Integer;
begin
  for I := 0 to High(Declared) do
    if Pos(Declared[I].Name, S) = 1 then
      Exit(Declared[I].FieldType);
  Result := ftUnknown;
end;

{ (A) or (A,B) in S; what S doesn't say stays }
procedure ReadSizes(const S: string; var A, B: Integer);
var
  P, Q: Integer;
  T: string;
begin
  P := Pos('(', S);
  Q := Pos(')', S);
  if (P = 0) or (Q < P) then
    Exit;
  T := Copy(S, P + 1, Q - P - 1);
  P := Pos(',', T);
  if P = 0 then
  begin
    A := StrToIntDef(Trim(T), A);
    B := 0;
  end
  else
  begin
    A := StrToIntDef(Trim(Copy(T, 1, P - 1)), A);
    B := StrToIntDef(Trim(Copy(T, P + 1, MaxInt)), B);
  end;
end;

{ The columns of FieldDefs' query's table that can't be null }
function TSQLite3Connection.RequiredColumns(FieldDefs: TFieldDefs): TStringList;
var
  Rows: TArrayStringArray;
  I: Integer;
  Schema, Table: string;
begin
  Result := TStringList.Create;
  if not (FieldDefs.DataSet is TCustomSQLQuery) then
    Exit;
  Table := TQueryParts(FieldDefs.DataSet).TableName;
  if Table = '' then
    Exit;
  Schema := '';
  I := Pos('.', Table);
  if (I > 0) and (Pos('"', Table) = 0) then
  begin
    Schema := Copy(Table, 1, I);
    System.Delete(Table, 1, I);
  end;
  Rows := StringsQuery('PRAGMA ' + Schema + 'table_info(' + Table + ')');
  for I := 0 to High(Rows) do
    if Rows[I][3] = '1' then
      Result.Add(Rows[I][1]);
end;

{ The only field of the query's table's primary key, '' without one }
function KeyField(FieldDefs: TFieldDefs): string;
var
  Defs: TServerIndexDefs;
  I: Integer;
begin
  Result := '';
  if not (FieldDefs.DataSet is TCustomSQLQuery) then
    Exit;
  Defs := TQueryParts(FieldDefs.DataSet).ServerIndexDefs;
  for I := Defs.Count - 1 downto 0 do
    if ixPrimary in Defs[I].Options then
      Exit(Defs[I].Fields);
end;

procedure TSQLite3Connection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  St: psqlite3_stmt;
  Required: TStringList;
  I, Size, Precision: Integer;
  Name, Decl, Key: string;
  T: TFieldType;
begin
  St := TSQLite3Cursor(Cursor).FStatement;
  Key := KeyField(FieldDefs);
  Required := RequiredColumns(FieldDefs);
  try
    for I := 0 to sqlite3_column_count(St) - 1 do
    begin
      Name := StrPas(sqlite3_column_name(St, I));
      Decl := UpperCase(StrPas(sqlite3_column_decltype(St, I)));
      T := TypeOfDeclared(Decl);
      { INTEGER PRIMARY KEY is the row's number, which SQLite gives }
      if (Decl = 'INTEGER') and SameText(Name, Key) then
        T := ftAutoInc;
      if T = ftUnknown then
        { an expression, or a type we don't know: by the first row's value }
        case sqlite3_column_type(St, I) of
          SQLITE_INTEGER: T := ftLargeint;
          SQLITE_FLOAT: T := ftFloat;
          SQLITE_BLOB: T := ftBlob;
        else
          T := ftString;
        end;
      Size := 0;
      Precision := 0;
      case T of
        ftInteger, ftSmallint, ftWord:
          if AlwaysUseBigint then
            T := ftLargeint;
        ftString, ftFixedChar, ftWideString, ftFixedWideChar, ftBytes, ftVarBytes:
          begin
            Size := 255;
            ReadSizes(Decl, Size, Precision);
            if Size > MaxSmallint then
              Size := MaxSmallint;
          end;
        ftBCD:
          begin
            { (digits, digits after the point) }
            Precision := MaxBCDPrecision;
            ReadSizes(Decl, Precision, Size);
            if (Size = 0) and (Precision <= 18) then
              T := ftLargeint
            else if (Size > MaxBCDScale) or (Precision - Size > MaxBCDPrecision - MaxBCDScale) then
              T := ftFMTBcd;
          end;
      end;
      FieldDefs.Add(Name, T, Size, Precision, Required.IndexOf(Name) >= 0, False, I + 1, CP_UTF8);
    end;
  finally
    Required.Free;
  end;
end;

{ --- values --- }

{ The numbers in S, up to N of them: '2026-12-31', '23:59:59.999'; how many there were }
function ReadNumbers(const S: string; out V: array of Integer): Integer;
var
  I: Integer;
begin
  for I := 0 to High(V) do
    V[I] := 0;
  Result := 0;
  I := 1;
  while (I <= Length(S)) and (S[I] in ['0'..'9']) and (Result <= High(V)) do
  begin
    while (I <= Length(S)) and (S[I] in ['0'..'9']) do
    begin
      V[Result] := V[Result] * 10 + Ord(S[I]) - Ord('0');
      Inc(I);
    end;
    Inc(Result);
    if (I <= Length(S)) and (S[I] in ['-', ':', '.']) then
      Inc(I);
  end;
end;

{ '2026-12-31'; 0 when it isn't one }
function DateOfText(const S: string): TDateTime;
var
  V: array[0..2] of Integer;
begin
  Result := 0;
  if (ReadNumbers(S, V) = 3) and not TryEncodeDate(V[0], V[1], V[2], Result) then
    Result := 0;
end;

{ '23:59', '23:59:59' or '23:59:59.999', hours over 24 too; 0 when it isn't one }
function TimeOfText(const S: string): TDateTime;
var
  V: array[0..3] of Integer;
begin
  Result := 0;
  if ReadNumbers(S, V) >= 2 then
    Result := ((V[0] * 60.0 + V[1]) * 60000.0 + V[2] * 1000.0 + V[3]) / 86400000.0;
end;

{ A date, a time, or both with T or a blank between }
function DateTimeOfText(const S: string): TDateTime;
var
  P: Integer;
begin
  P := Pos('T', S);
  if P = 0 then
    P := Pos(' ', S);
  if P > 0 then
    Result := ComposeDateTime(DateOfText(Copy(S, 1, P - 1)), TimeOfText(Copy(S, P + 1, MaxInt)))
  else if Pos('-', S) > 0 then
    Result := DateOfText(S)
  else
    Result := TimeOfText(S);
end;

function ColumnText(St: psqlite3_stmt; N: Integer): string;
begin
  { (text before bytes: the count is then the text's) }
  Result := '';
  SetString(Result, sqlite3_column_text(St, N), sqlite3_column_bytes(St, N));
end;

function ColumnDate(St: psqlite3_stmt; N: Integer; T: TFieldType): TDateTime;
begin
  if sqlite3_column_type(St, N) = SQLITE_TEXT then
    case T of
      ftDate: Result := DateOfText(ColumnText(St, N));
      ftTime: Result := TimeOfText(ColumnText(St, N));
    else
      Result := DateTimeOfText(ColumnText(St, N));
    end
  else
  begin
    Result := sqlite3_column_double(St, N);
    { a Julian day after the year 0; less is a TDateTime somebody wrote }
    if Result > 1721059.5 then
      Result := Result + JulianEpoch;
  end;
end;

{ A column's text into a field of Size characters, CharSize bytes for each at most }
procedure ColumnToText(St: psqlite3_stmt; N, Most: Integer; Buffer: PByte);
var
  P: PByte;
  L: Integer;
begin
  P := PByte(sqlite3_column_text(St, N));
  L := sqlite3_column_bytes(St, N);
  if L > Most then
    L := Most;
  { not in the middle of a character }
  while (L > 0) and (L < sqlite3_column_bytes(St, N)) and (P[L] and $C0 = $80) do
    Dec(L);
  if L > 0 then
    Move(P^, Buffer^, L);
  Buffer[L] := 0;
end;

procedure ColumnToWideText(St: psqlite3_stmt; N, Size: Integer; Buffer: PWord);
var
  P: Pointer;
  L: Integer;
begin
  P := sqlite3_column_text16(St, N);
  L := sqlite3_column_bytes16(St, N) div 2;
  if L > Size then
    L := Size;
  if L > 0 then
    Move(P^, Buffer^, L * 2);
  Buffer[L] := 0;
end;

procedure ColumnToBytes(St: psqlite3_stmt; N, Size: Integer; Buffer: PByte; WithLength: Boolean);
var
  P: Pointer;
  L: Integer;
begin
  P := sqlite3_column_blob(St, N);
  L := sqlite3_column_bytes(St, N);
  if L > Size then
    L := Size;
  if WithLength then
  begin
    PWord(Buffer)^ := L;
    Inc(Buffer, 2);
  end;
  if L > 0 then
    Move(P^, Buffer^, L);
end;

function TSQLite3Connection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  St: psqlite3_stmt;
  N: Integer;
  B: TBCD;
begin
  St := TSQLite3Cursor(Cursor).FStatement;
  N := FieldDef.FieldNo - 1;
  CreateBlob := False;
  Result := sqlite3_column_type(St, N) <> SQLITE_NULL;
  if not Result then
    Exit;
  case FieldDef.DataType of
    ftInteger, ftAutoInc: PInteger(Buffer)^ := sqlite3_column_int(St, N);
    ftSmallint: PSmallInt(Buffer)^ := sqlite3_column_int(St, N);
    ftWord: PWord(Buffer)^ := sqlite3_column_int(St, N);
    ftBoolean: PWordBool(Buffer)^ := sqlite3_column_int(St, N) <> 0;
    ftLargeint: PInt64(Buffer)^ := sqlite3_column_int64(St, N);
    ftFloat, ftCurrency: PDouble(Buffer)^ := sqlite3_column_double(St, N);
    ftBCD: PCurrency(Buffer)^ := Round(sqlite3_column_double(St, N) * 10000) / 10000;
    ftDate, ftTime, ftDateTime: PDateTime(Buffer)^ := ColumnDate(St, N, FieldDef.DataType);
    ftString, ftFixedChar: ColumnToText(St, N, FieldDef.Size * FieldDef.CharSize, Buffer);
    ftWideString, ftFixedWideChar: ColumnToWideText(St, N, FieldDef.Size, Buffer);
    ftBytes, ftVarBytes: ColumnToBytes(St, N, FieldDef.Size, Buffer, FieldDef.DataType = ftVarBytes);
    ftFMTBcd:
      begin
        { a text that is no number is 0, as for SQLite }
        if not TryStrToBCD(ColumnText(St, N), B, FSQLFormatSettings) then
          B := IntegerToBCD(0);
        PBCD(Buffer)^ := B;
      end;
    ftMemo, ftWideMemo, ftBlob: CreateBlob := True;
  else
    Result := False;
  end;
end;

procedure TSQLite3Connection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField;
  Cursor: TSQLCursor; ATransaction: TSQLTransaction);
var
  St: psqlite3_stmt;
  N, L: Integer;
  P: Pointer;
  B: PBlobBuffer;
begin
  St := TSQLite3Cursor(Cursor).FStatement;
  N := FieldDef.FieldNo - 1;
  case FieldDef.DataType of
    ftMemo:
      begin
        P := sqlite3_column_text(St, N);
        L := sqlite3_column_bytes(St, N);
      end;
    ftWideMemo:
      begin
        P := sqlite3_column_text16(St, N);
        L := sqlite3_column_bytes16(St, N);
      end;
  else
    P := sqlite3_column_blob(St, N);
    L := sqlite3_column_bytes(St, N);
  end;
  B := ABlobBuf^.BlobBuffer;
  ReallocMem(B^.Buffer, L);
  if L > 0 then
    Move(P^, B^.Buffer^, L);
  B^.Size := L;
end;

{ --- the database about itself --- }

function TSQLite3Connection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern:
  string): string;
begin
  case SchemaType of
    stTables: Result := 'select name as table_name from sqlite_master where type = ''table'' order by 1';
    stSysTables: Result := 'select ''sqlite_master'' as table_name';
    stColumns: Result := 'pragma table_info(' + QuotedStr(SchemaObjectName) + ')';
    stSequences:
      Result := 'select 1 as recno, ' + QuotedStr(DatabaseName) + ' as sequence_catalog, '''' as ' +
        'sequence_schema, name as sequence_name from sqlite_sequence order by name';
  else
    DatabaseError(SMetadataUnavailable);
  end;
end;

procedure TSQLite3Connection.GetFieldNames(const TableName: string; List: TStrings);
begin
  GetDBInfo(stColumns, TableName, 'name', List);
end;

function TSQLite3Connection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := Format('SELECT seq+%d FROM sqlite_sequence WHERE (name=''%s'')', [IncrementBy, SequenceName]);
end;

{ The names of the columns of the primary key }
procedure TSQLite3Connection.ReadPrimaryKey(const Schema, Table: string; Key: TStrings);
var
  Rows: TArrayStringArray;
  I: Integer;
begin
  Rows := StringsQuery('PRAGMA ' + Schema + 'table_info(' + Table + ')');
  for I := 0 to High(Rows) do
    if (Length(Rows[I]) > 5) and (StrToIntDef(Rows[I][5], 0) > 0) then
      Key.Add(Rows[I][1]);
end;

{ The names in L, a;b }
function Listed(L: TStrings): string;
var
  I: Integer;
begin
  Result := '';
  for I := 0 to L.Count - 1 do
  begin
    if I > 0 then
      Result := Result + ';';
    Result := Result + L[I];
  end;
end;

{ The index AName; when its columns are Key's it is the primary key's, and Key becomes empty }
procedure TSQLite3Connection.AddIndexDef(IndexDefs: TIndexDefs; const AName: string; Unique: Boolean;
  Key: TStrings);
var
  Rows: TArrayStringArray;
  Columns: TStringList;
  I: Integer;
  Primary: Boolean;
  Options: TIndexOptions;
begin
  Options := [];
  if Unique then
    Options := [ixUnique];
  Rows := StringsQuery('PRAGMA index_info(' + QuotedStr(AName) + ')');
  Columns := TStringList.Create;
  try
    for I := 0 to High(Rows) do
      Columns.Add(Rows[I][2]);
    Primary := Columns.Count = Key.Count;
    for I := 0 to Columns.Count - 1 do
      Primary := Primary and (Key.IndexOf(Columns[I]) >= 0);
    if Primary then
    begin
      Include(Options, ixPrimary);
      Key.Clear;
    end;
    IndexDefs.Add(AName, Listed(Columns), Options);
  finally
    Columns.Free;
  end;
end;

procedure TSQLite3Connection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  Rows: TArrayStringArray;
  Key: TStringList;
  Schema: string;
  I: Integer;
begin
  { schema.table, unless it is quoted }
  Schema := '';
  I := Pos('.', TableName);
  if (I > 0) and (Pos('"', TableName) = 0) then
  begin
    Schema := Copy(TableName, 1, I);
    System.Delete(TableName, 1, I);
  end;
  Key := TStringList.Create;
  try
    ReadPrimaryKey(Schema, TableName, Key);
    Rows := StringsQuery('PRAGMA ' + Schema + 'index_list(' + TableName + ')');
    for I := 0 to High(Rows) do
      AddIndexDef(IndexDefs, Rows[I][1], Rows[I][2] = '1', Key);
    { INTEGER PRIMARY KEY has no index of its own }
    if Key.Count > 0 then
      IndexDefs.Add('$PRIMARY_KEY$', Listed(Key), [ixPrimary, ixUnique]);
  finally
    Key.Free;
  end;
end;

{ --- collations and extensions --- }

function CompareUTF8(User: Pointer; Len1: LongInt; Data1: Pointer; Len2: LongInt; Data2: Pointer): LongInt;
  cdecl;
var
  A, B: string;
begin
  SetString(A, PChar(Data1), Len1);
  SetString(B, PChar(Data2), Len2);
  Result := AnsiCompareStr(A, B);
end;

procedure TSQLite3Connection.CreateCollation(const CollationName: string; eTextRep: Integer; Arg: Pointer;
  Compare: xCompare);
begin
  CheckConnected;
  if eTextRep = 0 then
  begin
    eTextRep := SQLITE_UTF8;
    Compare := CompareUTF8;
  end;
  CheckError(sqlite3_create_collation(FHandle, PChar(CollationName), eTextRep, Arg, Compare));
end;

{ (SQLite is built without extensions here: it always says no) }
procedure TSQLite3Connection.LoadExtension(const LibraryFile: string);
begin
  CheckConnected;
  if (sqlite3_enable_load_extension(FHandle, 1) <> SQLITE_OK) or
    (sqlite3_load_extension(FHandle, PChar(LibraryFile), nil, nil) <> SQLITE_OK) then
    DatabaseError('LoadExtension: failed to load SQLite extension.', Self);
end;

{ --- for TSQLConnector --- }

function LoadSQLite(const S: AnsiString): Integer;
begin
  Result := InitializeSqliteANSI(S);
end;

procedure UnloadSQLite;
begin
  ReleaseSqlite;
end;

class function TSQLite3ConnectionDef.TypeName: string;
begin
  Result := 'SQLite3';
end;

class function TSQLite3ConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TSQLite3Connection;
end;

class function TSQLite3ConnectionDef.Description: string;
begin
  Result := 'Connect to a SQLite3 database directly via the client library';
end;

class function TSQLite3ConnectionDef.DefaultLibraryName: string;
begin
  Result := SQLiteDefaultLibrary;
end;

class function TSQLite3ConnectionDef.LoadedLibraryName: string;
begin
  Result := SQLiteLoadedLibrary;
end;

class function TSQLite3ConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := LoadSQLite;
end;

class function TSQLite3ConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := UnloadSQLite;
end;

initialization
  RegisterConnection(TSQLite3ConnectionDef);

finalization
  UnRegisterConnection(TSQLite3ConnectionDef);
end.
