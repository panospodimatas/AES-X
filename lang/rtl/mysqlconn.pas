unit MySQLConn;
{ gxPascal's own: SQLDB's connection to MySQL and MariaDB. The units with Free Pascal's names (MySQL80Conn,
  MySQL57Conn ...) and MariaDBConn have a class each that comes from TCustomMySQLConnection.

  The client library, libmariadb.dll or libmysql.dll (libmariadb.so, libmysqlclient.so), is loaded when a
  connection opens: it can be beside the program, on the PATH, or as the database's installation left it. Any
  version goes with any of the classes, since what is used of it has stayed the same from MySQL 4.1 on.

  Statements go to the server with their parameters written into them; texts are UTF-8 (CharSet changes what
  the server takes them for). An update counts the records it finds, also those that were so already. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, CTypes, DB, BufDataset, SQLDB;

type
  TCustomMySQLConnection = class(TSQLConnection)
  private
    FHandle: Pointer;
    FSkipLibraryVersionCheck: Boolean;
    function GetClientInfo: string;
    function GetHostInfo: string;
    function GetServerInfo: string;
    function GetServerStatus: string;
    function NewConnection(const Database: string): Pointer;
    procedure Check(AHandle: Pointer; Failed: Boolean; const Fmt: string);
    procedure RunDirect(const ASQL: string);
    procedure Run(const ASQL: string);
  protected
    function EscapeString(const Str: string): string;
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    function GetHandle: Pointer; override;
    function GetConnectionCharSet: string; override;
    function GetAsSQLText(Param: TParam): string; overload; override;
    function AllocateCursorHandle: TSQLCursor; override;
    procedure DeAllocateCursorHandle(var Cursor: TSQLCursor); override;
    function AllocateTransactionHandle: TSQLHandle; override;
    function StrToStatementType(S: string): TStatementType; override;
    procedure PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
      AParams: TParams); override;
    procedure UnPrepareStatement(Cursor: TSQLCursor); override;
    procedure FreeFldBuffers(Cursor: TSQLCursor); override;
    procedure Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams); override;
    procedure AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs); override;
    function Fetch(Cursor: TSQLCursor): Boolean; override;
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
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    function RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean; override;
  public
    constructor Create(AOwner: TComponent); override;
    function GetConnectionInfo(InfoType: TConnInfoType): string; override;
    { The number that the last insert gave its AUTO_INCREMENT field }
    function GetInsertID: Int64;
    procedure CreateDB; override;
    procedure DropDB; override;
    property ServerInfo: string read GetServerInfo;
    property HostInfo: string read GetHostInfo;
    property ClientInfo: string read GetClientInfo;
    property ServerStatus: string read GetServerStatus;
  published
    { Only kept: every version will do }
    property SkipLibraryVersionCheck: Boolean read FSkipLibraryVersionCheck write FSkipLibraryVersionCheck;
    { Port, and the client's options by their names: CONNECT_TIMEOUT, MYSQL_OPT_SSL_CA ... }
    property Params;
    property Port stored False;
  end;

  TMySQLConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

{ The client library; how many use it }
function InitialiseMySQL(const LibraryName: string = ''): Integer;
procedure ReleaseMySQL;

implementation

uses
  SQLValues, FmtBCD, DBConst;

const
  SErrServerConnectFailed = 'Server connect failed.';
  SErrSetCharsetFailed = 'Failed to set connection character set.';
  SErrExecuting = 'Error executing query';
  SErrGettingResult = 'Error getting result set';
  SErrOption = 'Error setting "%s"';
  SMySQLError = '%s: %s';

  CLIENT_FOUND_ROWS = 2;
  CLIENT_MULTI_RESULTS = $20000;

  NOT_NULL_FLAG = 1;
  UNSIGNED_FLAG = 32;
  ENUM_FLAG = 256;
  AUTO_INCREMENT_FLAG = 512;
  SET_FLAG = 2048;
  NO_DEFAULT_VALUE_FLAG = 4096;
  BinaryCharSet = 63;
  NoSuchTable = 1146;
  { the longest character, in bytes }
  LongestChar = 4;

type
  PMyField = ^TMyField;
  TMyField = record
    Name, OrgName, Table, OrgTable, DB, Catalog, Def: PChar;
    Length, MaxLength: culong;
    NameLength, OrgNameLength, TableLength, OrgTableLength, DBLength, CatalogLength, DefLength: cuint;
    Flags, Decimals, CharSetNr, FieldType: cuint;
    Extension: Pointer;
  end;
  PRow = ^TRow;
  TRow = array[0..65535] of PChar;
  PLengths = ^TLengths;
  TLengths = array[0..65535] of culong;

  TGive = function(H: Pointer): Pointer; cdecl;
  TGiveText = function(H: Pointer): PChar; cdecl;
  TGiveNumber = function(H: Pointer): cuint; cdecl;
  TGiveLong = function(H: Pointer): culong; cdecl;
  TGiveLarge = function(H: Pointer): QWord; cdecl;
  TDo = procedure(H: Pointer); cdecl;
  TInfo = function: PChar; cdecl;
  TSetText = function(H: Pointer; S: PChar): cint; cdecl;
  TSetOption = function(H: Pointer; Option: cint; Value: Pointer): cint; cdecl;
  TConnect = function(H: Pointer; Host, User, Password, DB: PChar; Port: cuint; Socket: PChar;
    Flags: culong): Pointer; cdecl;
  TQuery = function(H: Pointer; S: PChar; L: culong): cint; cdecl;
  TFieldAt = function(Res: Pointer; N: cuint): PMyField; cdecl;
  TEscape = function(H: Pointer; Into, From: PChar; L: culong): culong; cdecl;

  TMyLibrary = class(TClientLibrary)
    Init, StoreResult, FetchRow, FetchLengths: TGive;
    Error, SQLState, CharSetName, GetServerInfo, GetHostInfo, Stat: TGiveText;
    Errno, NumFields: TGiveNumber;
    ServerVersion: TGiveLong;
    AffectedRows, InsertID: TGiveLarge;
    CloseIt, FreeResult: TDo;
    ClientInfo: TInfo;
    SetCharSet: TSetText;
    NextResult: TGiveNumber;
    SetOption: TSetOption;
    Connect: TConnect;
    Query: TQuery;
    FieldAt: TFieldAt;
    Escape: TEscape;
    { MySQL's own from 8 on, which has other numbers for some options }
    Is8: Boolean;
    procedure Loaded(Sender: TObject);
    function NumberOf(Option: Integer): Integer;
  end;

  TMySQLCursor = class(TSQLCursor)
    { with ReplaceString and its number for each parameter }
    SQL, ReplaceString: string;
    Binding: TParamBinding;
    Res: Pointer;
    Row: PRow;
    Lengths: PLengths;
    Changed: TRowsCount;
  end;

  TMyOption = record
    Name: string;
    Number: Integer;
    { Value is a number, a text or a byte }
    Kind: Char;
  end;

const
  { Number: mysql_option, as MariaDB and MySQL before 8 have it }
  ClientOptions: array[0..18] of TMyOption = (
    (Name: 'OPT_CONNECT_TIMEOUT'; Number: 0; Kind: 'n'), (Name: 'OPT_COMPRESS'; Number: 1; Kind: 't'),
    (Name: 'OPT_NAMED_PIPE'; Number: 2; Kind: 't'), (Name: 'INIT_COMMAND'; Number: 3; Kind: 't'),
    (Name: 'READ_DEFAULT_FILE'; Number: 4; Kind: 't'), (Name: 'READ_DEFAULT_GROUP'; Number: 5; Kind: 't'),
    (Name: 'SET_CHARSET_DIR'; Number: 6; Kind: 't'), (Name: 'SET_CHARSET_NAME'; Number: 7; Kind: 't'),
    (Name: 'OPT_LOCAL_INFILE'; Number: 8; Kind: 'n'), (Name: 'OPT_PROTOCOL'; Number: 9; Kind: 'n'),
    (Name: 'OPT_READ_TIMEOUT'; Number: 11; Kind: 'n'), (Name: 'OPT_WRITE_TIMEOUT'; Number: 12; Kind: 'n'),
    (Name: 'OPT_RECONNECT'; Number: 20; Kind: 'b'), (Name: 'OPT_SSL_VERIFY_SERVER_CERT'; Number: 21; Kind: 'b'),
    (Name: 'OPT_SSL_KEY'; Number: 25; Kind: 't'), (Name: 'OPT_SSL_CERT'; Number: 26; Kind: 't'),
    (Name: 'OPT_SSL_CA'; Number: 27; Kind: 't'), (Name: 'OPT_SSL_CAPATH'; Number: 28; Kind: 't'),
    (Name: 'OPT_SSL_CIPHER'; Number: 29; Kind: 't'));

var
  My: TMyLibrary;

procedure TMyLibrary.Loaded(Sender: TObject);
begin
  Init := Find('mysql_init');
  StoreResult := Find('mysql_store_result');
  FetchRow := Find('mysql_fetch_row');
  FetchLengths := Find('mysql_fetch_lengths');
  Error := Find('mysql_error');
  SQLState := Find('mysql_sqlstate');
  CharSetName := Find('mysql_character_set_name');
  GetServerInfo := Find('mysql_get_server_info');
  GetHostInfo := Find('mysql_get_host_info');
  Stat := Find('mysql_stat');
  Errno := Find('mysql_errno');
  NumFields := Find('mysql_num_fields');
  ServerVersion := Find('mysql_get_server_version');
  AffectedRows := Find('mysql_affected_rows');
  InsertID := Find('mysql_insert_id');
  CloseIt := Find('mysql_close');
  FreeResult := Find('mysql_free_result');
  ClientInfo := Find('mysql_get_client_info');
  SetCharSet := Find('mysql_set_character_set');
  NextResult := Find('mysql_next_result');
  SetOption := Find('mysql_options');
  Connect := Find('mysql_real_connect');
  Query := Find('mysql_real_query');
  FieldAt := Find('mysql_fetch_field_direct');
  Escape := Find('mysql_real_escape_string');
  Is8 := (Find('mysql_optionsv', False) = nil) and (StrToIntDef(Copy(StrPas(ClientInfo()), 1,
    Pos('.', StrPas(ClientInfo())) - 1), 0) >= 8);
end;

{ -1: it has none such }
function TMyLibrary.NumberOf(Option: Integer): Integer;
begin
  Result := Option;
  if Is8 then
    case Option of
      20: Result := 15;
      21: Result := -1;
      25..29: Result := Option - 6;
    end;
end;

function InitialiseMySQL(const LibraryName: string): Integer;
begin
  Result := My.Load(LibraryName);
end;

procedure ReleaseMySQL;
begin
  My.Release;
end;

{ --- the connection --- }

constructor TCustomMySQLConnection.Create(AOwner: TComponent);
const
  BackQuotes: TQuoteChars = ('`', '`');
begin
  inherited Create(AOwner);
  FConnOptions := [sqEscapeRepeat, sqEscapeSlash, sqImplicitTransaction, sqLastInsertID];
  FieldNameQuoteChars := BackQuotes;
end;

{ Raises the client's error when Failed }
procedure TCustomMySQLConnection.Check(AHandle: Pointer; Failed: Boolean; const Fmt: string);
begin
  if Failed then
    raise ESQLDatabaseError.CreateFmt(SMySQLError, [Fmt, StrPas(My.Error(AHandle))], Self, My.Errno(AHandle),
      StrPas(My.SQLState(AHandle)));
end;

function TCustomMySQLConnection.NewConnection(const Database: string): Pointer;
var
  I, K, N, Code: Integer;
  Name, Value, Chars: string;
  B: Byte;
  DB: PChar;
begin
  Result := My.Init(nil);
  try
    for I := 0 to Params.Count - 1 do
    begin
      Name := UpperCase(Params.Names[I]);
      if Copy(Name, 1, 6) = 'MYSQL_' then
        Delete(Name, 1, 6);
      if Name = 'CONNECT_TIMEOUT' then
        Name := 'OPT_' + Name;
      for K := 0 to High(ClientOptions) do
        if ClientOptions[K].Name = Name then
        begin
          Value := Params.ValueFromIndex[I];
          Val(Value, N, Code);
          B := Ord(N <> 0);
          case ClientOptions[K].Kind of
            'n': N := My.SetOption(Result, My.NumberOf(ClientOptions[K].Number), @N);
            'b': N := My.SetOption(Result, My.NumberOf(ClientOptions[K].Number), @B);
          else
            N := My.SetOption(Result, My.NumberOf(ClientOptions[K].Number), PChar(Value));
          end;
          Check(Result, N <> 0, Format(SErrOption, [Params.Names[I]]));
        end;
    end;
    DB := nil;
    if Database <> '' then
      DB := PChar(Database);
    Check(Result, My.Connect(Result, PChar(HostName), PChar(UserName), PChar(Password), DB,
      StrToIntDef(Params.Values['Port'], 0), nil, CLIENT_FOUND_ROWS or CLIENT_MULTI_RESULTS) = nil,
      SErrServerConnectFailed);
    Chars := Trim(CharSet);
    if Chars <> '' then
      Check(Result, My.SetCharSet(Result, PChar(Chars)) <> 0, SErrSetCharsetFailed)
    else if My.SetCharSet(Result, 'utf8mb4') <> 0 then
      { a server before 5.5.3 }
      Check(Result, My.SetCharSet(Result, 'utf8') <> 0, SErrSetCharsetFailed);
  except
    My.CloseIt(Result);
    raise;
  end;
end;

procedure TCustomMySQLConnection.DoInternalConnect;
begin
  inherited DoInternalConnect;
  InitialiseMySQL;
  try
    FHandle := NewConnection(DatabaseName);
  except
    ReleaseMySQL;
    raise;
  end;
end;

procedure TCustomMySQLConnection.DoInternalDisconnect;
begin
  inherited DoInternalDisconnect;
  if FHandle = nil then
    Exit;
  My.CloseIt(FHandle);
  FHandle := nil;
  ReleaseMySQL;
end;

function TCustomMySQLConnection.GetHandle: Pointer;
begin
  Result := FHandle;
end;

function TCustomMySQLConnection.GetConnectionCharSet: string;
begin
  Result := StrPas(My.CharSetName(FHandle));
  if Pos('utf8', Result) = 1 then
    Result := 'utf8';
end;

function TCustomMySQLConnection.GetClientInfo: string;
begin
  InitialiseMySQL;
  try
    Result := StrPas(My.ClientInfo());
  finally
    ReleaseMySQL;
  end;
end;

function TCustomMySQLConnection.GetServerInfo: string;
begin
  CheckConnected;
  Result := StrPas(My.GetServerInfo(FHandle));
end;

function TCustomMySQLConnection.GetHostInfo: string;
begin
  CheckConnected;
  Result := StrPas(My.GetHostInfo(FHandle));
end;

function TCustomMySQLConnection.GetServerStatus: string;
begin
  CheckConnected;
  Result := StrPas(My.Stat(FHandle));
end;

function TCustomMySQLConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
begin
  Result := '';
  case InfoType of
    citServerType:
      begin
        Result := 'MySQL';
        if Connected and (Pos('MariaDB', ServerInfo) > 0) then
          Result := 'MariaDB';
      end;
    citServerVersion:
      if Connected then
        Result := Format('%.6d', [Integer(My.ServerVersion(FHandle))]);
    citServerVersionString:
      if Connected then
        Result := ServerInfo;
    citClientVersion: Result := ClientInfo;
    citClientName: Result := TMySQLConnectionDef.LoadedLibraryName;
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

{ --- statements outside of a cursor --- }

procedure TCustomMySQLConnection.Run(const ASQL: string);
begin
  Check(FHandle, My.Query(FHandle, PChar(ASQL), Length(ASQL)) <> 0, SErrExecuting);
end;

{ On a connection for it alone, without a database }
procedure TCustomMySQLConnection.RunDirect(const ASQL: string);
var
  H: Pointer;
begin
  CheckDisConnected;
  InitialiseMySQL;
  try
    H := NewConnection('');
    try
      Check(H, My.Query(H, PChar(ASQL), Length(ASQL)) <> 0, SErrExecuting);
    finally
      My.CloseIt(H);
    end;
  finally
    ReleaseMySQL;
  end;
end;

procedure TCustomMySQLConnection.CreateDB;
begin
  RunDirect('CREATE DATABASE `' + DatabaseName + '`');
end;

procedure TCustomMySQLConnection.DropDB;
begin
  RunDirect('DROP DATABASE `' + DatabaseName + '`');
end;

{ --- transactions --- }

function TCustomMySQLConnection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TSQLHandle.Create;
end;

function TCustomMySQLConnection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
end;

function TCustomMySQLConnection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  Run('START TRANSACTION');
  Result := True;
end;

function TCustomMySQLConnection.Commit(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    Run('COMMIT');
  Result := True;
end;

function TCustomMySQLConnection.RollBack(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    Run('ROLLBACK');
  Result := True;
end;

procedure TCustomMySQLConnection.CommitRetaining(Trans: TSQLHandle);
begin
  Run('COMMIT');
  Run('START TRANSACTION');
end;

procedure TCustomMySQLConnection.RollBackRetaining(Trans: TSQLHandle);
begin
  Run('ROLLBACK');
  Run('START TRANSACTION');
end;

{ --- SQLDB's statements --- }

function TCustomMySQLConnection.StrToStatementType(S: string): TStatementType;
begin
  S := LowerCase(S);
  if (S = 'show') or (S = 'describe') or (S = 'desc') or (S = 'explain') or (S = 'with') then
    Result := stSelect
  else if S = 'call' then
    Result := stExecProcedure
  else
    Result := inherited StrToStatementType(S);
end;

function TCustomMySQLConnection.EscapeString(const Str: string): string;
begin
  SetLength(Result, Length(Str) * 2 + 1);
  SetLength(Result, My.Escape(FHandle, PChar(Result), PChar(Str), Length(Str)));
end;

{ A parameter as it is written into a statement }
function TCustomMySQLConnection.GetAsSQLText(Param: TParam): string;
begin
  if (Param = nil) or Param.IsNull then
    Exit('Null');
  case Param.DataType of
    ftString, ftFixedChar, ftMemo, ftWideString, ftFixedWideChar, ftWideMemo, ftGuid, ftUnknown:
      Result := '''' + EscapeString(GetAsString(Param)) + '''';
    ftBlob, ftBytes, ftVarBytes, ftGraphic: Result := 'x''' + BytesToHex(Param.AsString) + '''';
    ftBoolean: Result := IntToStr(Ord(Param.AsBoolean));
    ftDate: Result := '''' + Copy(DateTimeToText(Param.AsDateTime), 1, 10) + '''';
    ftDateTime, ftTimeStamp: Result := '''' + DateTimeToText(Param.AsDateTime) + '''';
    ftTime: Result := '''' + TimeToText(Param.AsDateTime) + '''';
    ftFloat: Result := FloatToText(Param.AsFloat);
  else
    Result := inherited GetAsSQLText(Param);
  end;
end;

function TCustomMySQLConnection.AllocateCursorHandle: TSQLCursor;
begin
  Result := TMySQLCursor.Create;
end;

procedure TCustomMySQLConnection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  FreeFldBuffers(Cursor);
  FreeAndNil(Cursor);
end;

procedure TCustomMySQLConnection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction;
  Buf: string; AParams: TParams);
var
  C: TMySQLCursor;
begin
  C := TMySQLCursor(Cursor);
  C.Binding := nil;
  C.ReplaceString := '';
  C.SQL := Buf;
  if (AParams <> nil) and (AParams.Count > 0) then
    C.SQL := AParams.ParseSQL(Buf, False, True, True, psSimulated, C.Binding, C.ReplaceString);
  C.FPrepared := True;
end;

procedure TCustomMySQLConnection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  FreeFldBuffers(Cursor);
  Cursor.FPrepared := False;
end;

procedure TCustomMySQLConnection.FreeFldBuffers(Cursor: TSQLCursor);
var
  C: TMySQLCursor;
begin
  C := TMySQLCursor(Cursor);
  if C = nil then
    Exit;
  if C.Res <> nil then
    My.FreeResult(C.Res);
  C.Res := nil;
  C.Row := nil;
  inherited FreeFldBuffers(Cursor);
end;

procedure TCustomMySQLConnection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
var
  C: TMySQLCursor;
  S: string;
  Values: array of string;
  N: Integer;
  Res: Pointer;
begin
  C := TMySQLCursor(Cursor);
  FreeFldBuffers(C);
  S := C.SQL;
  if C.ReplaceString <> '' then
  begin
    SetLength(Values, AParams.Count);
    for N := 0 to AParams.Count - 1 do
      Values[N] := GetAsSQLText(AParams[N]);
    S := WithValues(S, C.ReplaceString, Values);
  end;
  LogParams(AParams);
  Log(detActualSQL, S);
  Run(S);
  C.Changed := TRowsCount(My.AffectedRows(FHandle));
  { a procedure's first rows, and no others; all have to be read }
  repeat
    Res := My.StoreResult(FHandle);
    Check(FHandle, (Res = nil) and (My.Errno(FHandle) <> 0), SErrGettingResult);
    if C.Res = nil then
      C.Res := Res
    else if Res <> nil then
      My.FreeResult(Res);
    N := Integer(My.NextResult(FHandle));
    Check(FHandle, N > 0, SErrGettingResult);
  until N <> 0;
  C.FSelectable := C.Res <> nil;
end;

function TCustomMySQLConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  Result := -1;
  if Cursor <> nil then
    Result := TMySQLCursor(Cursor).Changed;
end;

function TCustomMySQLConnection.GetInsertID: Int64;
begin
  CheckConnected;
  Result := Int64(My.InsertID(FHandle));
end;

function TCustomMySQLConnection.RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean;
begin
  Field.AsLargeInt := GetInsertID;
  Result := True;
end;

{ --- the fields --- }

procedure TCustomMySQLConnection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  C: TMySQLCursor;
  I, Size, Chars: Integer;
  F: PMyField;
  T: TFieldType;
  Unsigned: Boolean;
begin
  C := TMySQLCursor(Cursor);
  if C.Res = nil then
    Exit;
  for I := 0 to Integer(My.NumFields(C.Res)) - 1 do
  begin
    F := My.FieldAt(C.Res, I);
    Unsigned := F^.Flags and UNSIGNED_FLAG <> 0;
    Size := 0;
    { a LONGTEXT's length doesn't fit }
    Chars := MaxInt;
    if F^.Length < MaxInt then
      Chars := F^.Length;
    case F^.FieldType of
      1, 2, 13:
        begin
          { TINYINT, SMALLINT, YEAR }
          T := ftSmallint;
          if Unsigned then
            T := ftWord;
        end;
      3, 9:
        begin
          { INT, MEDIUMINT }
          T := ftInteger;
          if F^.Flags and AUTO_INCREMENT_FLAG <> 0 then
            T := ftAutoInc
          else if Unsigned and (F^.FieldType = 3) then
            T := ftLargeint;
        end;
      8, 16: T := ftLargeint; { BIGINT, BIT }
      4, 5: T := ftFloat;
      0, 246:
        begin
          { DECIMAL; the length has the sign and the point }
          Size := F^.Decimals;
          if (Size < 5) and (Chars - 2 - Size < 15) then
            T := ftBCD
          else if (Size = 0) and (Chars < 20) then
            T := ftLargeint
          else
            T := ftFMTBcd;
        end;
      7, 12: T := ftDateTime;
      10, 14: T := ftDate;
      11: T := ftTime;
      249..252:
        begin
          T := ftMemo;
          if F^.CharSetNr = BinaryCharSet then
            T := ftBlob;
        end;
      245: T := ftMemo; { MySQL's JSON }
      255: T := ftBlob; { GEOMETRY }
    else
      T := ftString;
      if (F^.FieldType = 254) and (F^.Flags and (ENUM_FLAG or SET_FLAG) = 0) then
        T := ftFixedChar;
      Size := Chars;
      if F^.CharSetNr <> BinaryCharSet then
        Size := (Chars + LongestChar - 1) div LongestChar
      else if T = ftFixedChar then
        T := ftBytes
      else if F^.FieldType <> 6 then
        T := ftVarBytes;
    end;
    AddColumn(FieldDefs, StrPas(F^.Name), T, Size, Chars, F^.Flags and (NOT_NULL_FLAG or AUTO_INCREMENT_FLAG or
      NO_DEFAULT_VALUE_FLAG) = NOT_NULL_FLAG or NO_DEFAULT_VALUE_FLAG);
  end;
end;

function TCustomMySQLConnection.Fetch(Cursor: TSQLCursor): Boolean;
var
  C: TMySQLCursor;
begin
  C := TMySQLCursor(Cursor);
  C.Row := nil;
  if C.Res <> nil then
    C.Row := PRow(My.FetchRow(C.Res));
  Result := C.Row <> nil;
  if Result then
    C.Lengths := PLengths(My.FetchLengths(C.Res));
end;

function TCustomMySQLConnection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  C: TMySQLCursor;
  P: PChar;
  N, I: Integer;
  V: Int64;
begin
  C := TMySQLCursor(Cursor);
  N := FieldDef.FieldNo - 1;
  CreateBlob := False;
  P := C.Row^[N];
  Result := P <> nil;
  if not Result then
    Exit;
  if (FieldDef.DataType = ftLargeint) and (My.FieldAt(C.Res, N)^.FieldType = 16) then
  begin
    { BIT: bytes, the highest first }
    V := 0;
    for I := 0 to Integer(C.Lengths^[N]) - 1 do
      V := V shl 8 or Ord(P[I]);
    PInt64(Buffer)^ := V;
    Exit;
  end;
  { MySQL's date that is none }
  if (FieldDef.DataType in [ftDate, ftDateTime]) and (StrLComp(P, '0000-00-00', 10) = 0) then
    Exit(False);
  Result := TextToField(P, C.Lengths^[N], FieldDef, Buffer, CreateBlob);
end;

procedure TCustomMySQLConnection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField;
  Cursor: TSQLCursor; ATransaction: TSQLTransaction);
var
  C: TMySQLCursor;
begin
  C := TMySQLCursor(Cursor);
  BytesToBlob(C.Row^[FieldDef.FieldNo - 1], C.Lengths^[FieldDef.FieldNo - 1], ABlobBuf);
end;

{ --- the database about itself --- }

function TCustomMySQLConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern:
  string): string;
const
  Info = 'SELECT * FROM INFORMATION_SCHEMA.';
begin
  case SchemaType of
    stTables:
      Result := Info + 'TABLES WHERE TABLE_SCHEMA=SCHEMA() AND TABLE_TYPE IN (''BASE TABLE'',''VIEW'')';
    stColumns:
      Result := Info + 'COLUMNS WHERE TABLE_SCHEMA=SCHEMA() AND TABLE_NAME=' + QuotedStr(SchemaObjectName) +
        ' ORDER BY ORDINAL_POSITION';
  else
    Result := inherited GetSchemaInfoSQL(SchemaType, SchemaObjectName, SchemaPattern);
  end;
end;

procedure TCustomMySQLConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  Res: Pointer;
  Row: PRow;
  Name: string;
  D: TIndexDef;
begin
  TableName := 'SHOW INDEX FROM ' + TableName;
  if (My.Query(FHandle, PChar(TableName), Length(TableName)) <> 0) and (My.Errno(FHandle) = NoSuchTable) then
    { a name of the statement's own: with n as (select ...) select * from n }
    Exit;
  Res := My.StoreResult(FHandle);
  Check(FHandle, Res = nil, SErrGettingResult);
  try
    D := nil;
    repeat
      { Table, Non_unique, Key_name, Seq_in_index, Column_name }
      Row := PRow(My.FetchRow(Res));
      if Row = nil then
        Break;
      Name := StrPas(Row^[2]);
      if (D = nil) or (D.Name <> Name) then
      begin
        D := IndexDefs.AddIndexDef;
        D.Name := Name;
        D.Fields := StrPas(Row^[4]);
        if Name = 'PRIMARY' then
          D.Options := D.Options + [ixPrimary];
        if StrPas(Row^[1]) = '0' then
          D.Options := D.Options + [ixUnique];
      end
      else
        D.Fields := D.Fields + ';' + StrPas(Row^[4]);
    until False;
  finally
    My.FreeResult(Res);
  end;
end;

{ --- the kind of connection --- }

class function TMySQLConnectionDef.TypeName: string;
begin
  Result := 'MySQL';
end;

class function TMySQLConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TCustomMySQLConnection;
end;

class function TMySQLConnectionDef.Description: string;
begin
  Result := 'Connect to a ' + TypeName + ' database directly via the client library';
end;

class function TMySQLConnectionDef.DefaultLibraryName: string;
begin
  Result := My.DefaultName;
end;

class function TMySQLConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := @InitialiseMySQL;
end;

class function TMySQLConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := @ReleaseMySQL;
end;

class function TMySQLConnectionDef.LoadedLibraryName: string;
begin
  Result := My.LoadedName;
end;

initialization
  My := TMyLibrary.Create('MySQL and MariaDB',
{$IFDEF WINDOWS}
    ['libmariadb.dll', 'libmysql.dll'], ['MariaDB*\lib', 'MySQL\*\lib']);
{$ELSE}
    ['libmariadb.so.3', 'libmariadb.so', 'libmysqlclient.so', 'libmysqlclient.so.24', 'libmysqlclient.so.21',
    'libmysqlclient.so.20', 'libmysqlclient.so.18'], []);
{$ENDIF}
  My.OnLoad := My.Loaded;

finalization
  FreeAndNil(My);
end.
