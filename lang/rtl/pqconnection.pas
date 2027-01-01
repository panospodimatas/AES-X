unit PQConnection;
{ gxPascal's own: SQLDB's connection to PostgreSQL, by Free Pascal's names.

  The client library, libpq, is loaded when a connection opens: it can be beside the program, on the PATH, or
  as PostgreSQL's installation left it. Params takes libpq's own words (port=5433, sslmode=require,
  connect_timeout=5). Texts are UTF-8.

  PostgreSQL has one transaction to a connection: when there are more TSQLTransactions, each one that is
  active has a connection of its own. Parameters go to the server by themselves, not within the statement.
  After an error PostgreSQL refuses the rest of the transaction: roll it back. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, CTypes, DB, BufDataset, SQLDB;

type
  EPQDatabaseError = class(ESQLDatabaseError)
  public
    SEVERITY: string;
    MESSAGE_PRIMARY: string;
    MESSAGE_DETAIL: string;
    MESSAGE_HINT: string;
    STATEMENT_POSITION: string;
  end;

  TPQConnection = class(TSQLConnection)
  private
    { TSession: the connections to the server; the first one is there from Open to Close }
    FSessions: TList;
    { the types that aren't built in, by their numbers: 'e' for an enumeration }
    FTypes: TStringList;
    FVerboseErrors: Boolean;
    function NewSession(const Database: string): Pointer;
    function MainSession: Pointer;
    function IsEnumeration(Session: Pointer; AType: cuint): Boolean;
    procedure Run(Session: Pointer; const ASQL: string);
    procedure RunDirect(const ASQL: string);
    procedure CheckResult(Session: Pointer; var Res: Pointer; const Fmt: string);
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
    function StartStep(ATransaction: TSQLTransaction): Boolean; override;
    procedure EndStep(ATransaction: TSQLTransaction; Failed: Boolean); override;
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; override;
  public
    constructor Create(AOwner: TComponent); override;
    destructor Destroy; override;
    function GetConnectionInfo(InfoType: TConnInfoType): string; override;
    procedure CreateDB; override;
    procedure DropDB; override;
  published
    property DatabaseName;
    property KeepConnection;
    property LoginPrompt;
    property Params;
    property OnLogin;
    { An error's message with its detail and its hint }
    property VerboseErrors: Boolean read FVerboseErrors write FVerboseErrors default True;
  end;

  TPQConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

{ The client library; how many use it }
function InitialisePostgres3(const LibraryName: string = ''): Integer;
procedure ReleasePostgres3;

implementation

uses
  SQLValues, DBConst;

const
  SErrConnectionFailed = 'Connection to database failed';
  SErrExecuteFailed = 'Execution of query failed';

  CONNECTION_OK = 0;
  PGRES_EMPTY_QUERY = 0;
  PGRES_COMMAND_OK = 1;
  PGRES_TUPLES_OK = 2;

  { pg_type }
  OidBool = 16;
  OidBytea = 17;
  OidChar = 18;
  OidName = 19;
  OidInt8 = 20;
  OidInt2 = 21;
  OidInt4 = 23;
  OidText = 25;
  OidOid = 26;
  OidFloat4 = 700;
  OidFloat8 = 701;
  OidMoney = 790;
  OidMacAddr = 829;
  OidInet = 869;
  OidBPChar = 1042;
  OidVarChar = 1043;
  OidDate = 1082;
  OidTime = 1083;
  OidTimeStamp = 1114;
  OidTimeStampTZ = 1184;
  OidInterval = 1186;
  OidTimeTZ = 1266;
  OidNumeric = 1700;
  OidUUID = 2950;
  FirstOwnOid = 16384;

  { a VARCHAR that says no length, as Free Pascal takes it }
  AnyLength = 8192;

type
  TGive = function(P: Pointer): Pointer; cdecl;
  TGiveText = function(P: Pointer): PChar; cdecl;
  TGiveNumber = function(P: Pointer): cint; cdecl;
  TDo = procedure(P: Pointer); cdecl;
  TConnectDB = function(Info: PChar): Pointer; cdecl;
  TExec = function(Conn: Pointer; SQL: PChar): Pointer; cdecl;
  TExecParams = function(Conn: Pointer; SQL: PChar; Count: cint; Types, Values, Lengths, Formats: Pointer;
    ResultFormat: cint): Pointer; cdecl;
  TErrorField = function(Res: Pointer; Code: cint): PChar; cdecl;
  TColumnText = function(Res: Pointer; Column: cint): PChar; cdecl;
  TColumnNumber = function(Res: Pointer; Column: cint): cint; cdecl;
  TCellText = function(Res: Pointer; Row, Column: cint): PChar; cdecl;
  TCellNumber = function(Res: Pointer; Row, Column: cint): cint; cdecl;
  TStatusText = function(Conn: Pointer; Name: PChar): PChar; cdecl;
  TUnescape = function(Text: PChar; Len: pculong): Pointer; cdecl;
  TVersion = function: cint; cdecl;
  TNotice = procedure(Arg: Pointer; Msg: PChar); cdecl;
  TSetNotice = function(Conn: Pointer; Proc: TNotice; Arg: Pointer): Pointer; cdecl;

  TPQLibrary = class(TClientLibrary)
    ConnectDB: TConnectDB;
    ErrorMessage, CmdTuples, ResultError: TGiveText;
    Status, ServerVersion, ResultStatus, NTuples, NFields: TGiveNumber;
    Finish, Clear, FreeMem_: TDo;
    Exec: TExec;
    ExecParams: TExecParams;
    ErrorField: TErrorField;
    FName: TColumnText;
    FType, FMod: TColumnNumber;
    GetValue: TCellText;
    GetLength, GetIsNull: TCellNumber;
    ParameterStatus: TStatusText;
    Unescape: TUnescape;
    Version: TVersion;
    SetNotice: TSetNotice;
    procedure Loaded(Sender: TObject);
  end;

  { A connection to the server }
  TSession = class
    Conn: Pointer;
    { a transaction has it }
    Busy: Boolean;
    destructor Destroy; override;
  end;

  TPQTrans = class(TSQLHandle)
    Session: TSession;
  end;

  TPQCursor = class(TSQLCursor)
    SQL: string;
    Binding: TParamBinding;
    Session: TSession;
    Res: Pointer;
    Row, Rows: Integer;
  end;

var
  PQ: TPQLibrary;

procedure TPQLibrary.Loaded(Sender: TObject);
begin
  ConnectDB := Find('PQconnectdb');
  ErrorMessage := Find('PQerrorMessage');
  CmdTuples := Find('PQcmdTuples');
  ResultError := Find('PQresultErrorMessage');
  Status := Find('PQstatus');
  ServerVersion := Find('PQserverVersion');
  ResultStatus := Find('PQresultStatus');
  NTuples := Find('PQntuples');
  NFields := Find('PQnfields');
  Finish := Find('PQfinish');
  Clear := Find('PQclear');
  FreeMem_ := Find('PQfreemem');
  Exec := Find('PQexec');
  ExecParams := Find('PQexecParams');
  ErrorField := Find('PQresultErrorField');
  FName := Find('PQfname');
  FType := Find('PQftype');
  FMod := Find('PQfmod');
  GetValue := Find('PQgetvalue');
  GetLength := Find('PQgetlength');
  GetIsNull := Find('PQgetisnull');
  ParameterStatus := Find('PQparameterStatus');
  Unescape := Find('PQunescapeBytea');
  Version := Find('PQlibVersion', False);
  SetNotice := Find('PQsetNoticeProcessor');
end;

function InitialisePostgres3(const LibraryName: string): Integer;
begin
  Result := PQ.Load(LibraryName);
end;

procedure ReleasePostgres3;
begin
  PQ.Release;
end;

{ libpq writes the server's notices to the error output }
procedure NoNotice(Arg: Pointer; Msg: PChar); cdecl;
begin
end;

destructor TSession.Destroy;
begin
  if Conn <> nil then
    PQ.Finish(Conn);
  inherited Destroy;
end;

{ --- the connection --- }

constructor TPQConnection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnOptions := [sqSupportParams, sqSupportEmptyDatabaseName, sqEscapeRepeat, sqImplicitTransaction,
    sqSupportReturning, sqSequences];
  FieldNameQuoteChars := DoubleQuotes;
  FVerboseErrors := True;
  FSessions := TList.Create;
  FTypes := TStringList.Create;
end;

destructor TPQConnection.Destroy;
begin
  inherited Destroy;
  FSessions.Free;
  FTypes.Free;
end;

{ Raises the server's error, after which Res is gone }
procedure TPQConnection.CheckResult(Session: Pointer; var Res: Pointer; const Fmt: string);
var
  E: EPQDatabaseError;
  Msg, State: string;

  function Part(C: Char): string;
  begin
    Result := StrPas(PQ.ErrorField(Res, Ord(C)));
  end;

begin
  if (Res <> nil) and (PQ.ResultStatus(Res) in [PGRES_EMPTY_QUERY, PGRES_COMMAND_OK, PGRES_TUPLES_OK]) then
    Exit;
  if Res = nil then
    raise EPQDatabaseError.CreateFmt('%s (PostgreSQL: %s)', [Fmt,
      Trim(StrPas(PQ.ErrorMessage(TSession(Session).Conn)))], Self, 0, '');
  State := Part('C');
  Msg := Trim(StrPas(PQ.ResultError(Res)));
  if not FVerboseErrors then
    Msg := Part('M');
  E := EPQDatabaseError.CreateFmt('%s (PostgreSQL: %s)', [Fmt, Msg], Self, 0, State);
  E.SEVERITY := Part('S');
  E.MESSAGE_PRIMARY := Part('M');
  E.MESSAGE_DETAIL := Part('D');
  E.MESSAGE_HINT := Part('H');
  E.STATEMENT_POSITION := Part('P');
  PQ.Clear(Res);
  Res := nil;
  raise E;
end;

procedure TPQConnection.Run(Session: Pointer; const ASQL: string);
var
  Res: Pointer;
begin
  Res := PQ.Exec(TSession(Session).Conn, PChar(ASQL));
  CheckResult(Session, Res, SErrExecuteFailed);
  PQ.Clear(Res);
end;

function TPQConnection.NewSession(const Database: string): Pointer;
var
  S: TSession;
  Info, Chars: string;
  I: Integer;

  procedure Put(const Name, Value: string);
  begin
    if Value <> '' then
      Info := Info + Name + '=''' + StringReplace(StringReplace(Value, '\', '\\', [rfReplaceAll]), '''', '\''',
        [rfReplaceAll]) + ''' ';
  end;

begin
  Info := '';
  Put('user', UserName);
  Put('password', Password);
  Put('host', HostName);
  Put('dbname', Database);
  for I := 0 to Params.Count - 1 do
    if Params.Names[I] <> '' then
      Put(Trim(Params.Names[I]), AnsiDequotedStr(Trim(Params.ValueFromIndex[I]), ''''));
  Chars := Trim(CharSet);
  if Chars = '' then
    Chars := 'UTF8';
  Put('client_encoding', Chars);
  S := TSession.Create;
  Result := S;
  try
    S.Conn := PQ.ConnectDB(PChar(Info));
    if (S.Conn = nil) or (PQ.Status(S.Conn) <> CONNECTION_OK) then
      raise EPQDatabaseError.CreateFmt('%s (PostgreSQL: %s)', [SErrConnectionFailed,
        Trim(StrPas(PQ.ErrorMessage(S.Conn)))], Self, 0, '');
    PQ.SetNotice(S.Conn, @NoNotice, nil);
    { as TextToField reads them }
    Run(S, 'SET DateStyle TO ISO');
    Run(S, 'SET IntervalStyle TO postgres');
  except
    S.Free;
    raise;
  end;
end;

procedure TPQConnection.DoInternalConnect;
begin
  inherited DoInternalConnect;
  InitialisePostgres3;
  try
    FSessions.Add(NewSession(DatabaseName));
  except
    ReleasePostgres3;
    raise;
  end;
end;

procedure TPQConnection.DoInternalDisconnect;
var
  I: Integer;
begin
  inherited DoInternalDisconnect;
  if FSessions.Count = 0 then
    Exit;
  for I := 0 to FSessions.Count - 1 do
    TSession(FSessions[I]).Free;
  FSessions.Clear;
  FTypes.Clear;
  ReleasePostgres3;
end;

function TPQConnection.MainSession: Pointer;
begin
  CheckConnected;
  Result := FSessions[0];
end;

function TPQConnection.GetHandle: Pointer;
begin
  Result := nil;
  if FSessions.Count > 0 then
    Result := TSession(FSessions[0]).Conn;
end;

function TPQConnection.GetConnectionCharSet: string;
begin
  Result := LowerCase(StrPas(PQ.ParameterStatus(TSession(MainSession).Conn, 'client_encoding')));
end;

function TPQConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
begin
  Result := '';
  case InfoType of
    citServerType: Result := 'PostgreSQL';
    citServerVersion:
      if Connected then
        Result := Format('%.6d', [PQ.ServerVersion(GetHandle)]);
    citServerVersionString:
      if Connected then
        Result := StrPas(PQ.ParameterStatus(GetHandle, 'server_version'));
    citClientVersion:
      if Connected and Assigned(PQ.Version) then
        Result := Format('%.6d', [PQ.Version()]);
    citClientName: Result := TPQConnectionDef.LoadedLibraryName;
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

{ On a connection for it alone, to the database that always is there }
procedure TPQConnection.RunDirect(const ASQL: string);
var
  S: TSession;
begin
  CheckDisConnected;
  InitialisePostgres3;
  try
    S := TSession(NewSession('postgres'));
    try
      Run(S, ASQL);
    finally
      S.Free;
    end;
  finally
    ReleasePostgres3;
  end;
end;

procedure TPQConnection.CreateDB;
begin
  RunDirect('CREATE DATABASE "' + DatabaseName + '"');
end;

procedure TPQConnection.DropDB;
begin
  RunDirect('DROP DATABASE "' + DatabaseName + '"');
end;

{ --- transactions --- }

function TPQConnection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TPQTrans.Create;
end;

function TPQConnection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
  if (Trans <> nil) and (TPQTrans(Trans).Session <> nil) then
    Result := TPQTrans(Trans).Session.Conn;
end;

function TPQConnection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
var
  I: Integer;
  S: TSession;
  L: TStringList;
begin
  S := nil;
  for I := 0 to FSessions.Count - 1 do
    if (S = nil) and not TSession(FSessions[I]).Busy then
      S := TSession(FSessions[I]);
  if S = nil then
  begin
    S := TSession(NewSession(DatabaseName));
    FSessions.Add(S);
  end;
  { 'isolation level serializable', 'read only' }
  L := TStringList.Create;
  try
    L.CommaText := AParams;
    AParams := '';
    for I := 0 to L.Count - 1 do
      if Trim(L[I]) <> '' then
      begin
        if AParams <> '' then
          AParams := AParams + ',';
        AParams := AParams + ' ' + L[I];
      end;
  finally
    L.Free;
  end;
  Run(S, 'BEGIN' + AParams);
  S.Busy := True;
  TPQTrans(Trans).Session := S;
  Result := True;
end;

function TPQConnection.Commit(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    Run(TPQTrans(Trans).Session, 'COMMIT');
  TPQTrans(Trans).Session.Busy := False;
  Result := True;
end;

function TPQConnection.RollBack(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    Run(TPQTrans(Trans).Session, 'ROLLBACK');
  TPQTrans(Trans).Session.Busy := False;
  Result := True;
end;

procedure TPQConnection.CommitRetaining(Trans: TSQLHandle);
begin
  Run(TPQTrans(Trans).Session, 'COMMIT');
  Run(TPQTrans(Trans).Session, 'BEGIN');
end;

procedure TPQConnection.RollBackRetaining(Trans: TSQLHandle);
begin
  Run(TPQTrans(Trans).Session, 'ROLLBACK');
  Run(TPQTrans(Trans).Session, 'BEGIN');
end;

function TPQConnection.StartStep(ATransaction: TSQLTransaction): Boolean;
var
  Res: Pointer;
begin
  Result := (ATransaction <> nil) and ATransaction.Active;
  if not Result then
    Exit;
  Res := PQ.Exec(ATransaction.Handle, 'SAVEPOINT gx_step');
  CheckResult(MainSession, Res, SErrExecuteFailed);
  PQ.Clear(Res);
end;

procedure TPQConnection.EndStep(ATransaction: TSQLTransaction; Failed: Boolean);
begin
  if Failed then
    PQ.Clear(PQ.Exec(ATransaction.Handle, 'ROLLBACK TO SAVEPOINT gx_step'));
  PQ.Clear(PQ.Exec(ATransaction.Handle, 'RELEASE SAVEPOINT gx_step'));
end;

{ --- statements --- }

function TPQConnection.StrToStatementType(S: string): TStatementType;
begin
  S := LowerCase(S);
  if (S = 'show') or (S = 'explain') or (S = 'with') or (S = 'values') or (S = 'table') then
    Result := stSelect
  else
    Result := inherited StrToStatementType(S);
end;

function TPQConnection.AllocateCursorHandle: TSQLCursor;
begin
  Result := TPQCursor.Create;
end;

procedure TPQConnection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  FreeFldBuffers(Cursor);
  FreeAndNil(Cursor);
end;

procedure TPQConnection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
  AParams: TParams);
var
  C: TPQCursor;
begin
  C := TPQCursor(Cursor);
  C.Binding := nil;
  C.SQL := Buf;
  if (AParams <> nil) and (AParams.Count > 0) then
    C.SQL := AParams.ParseSQL(Buf, False, False, True, psPostgreSQL, C.Binding);
  C.FPrepared := True;
end;

procedure TPQConnection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  FreeFldBuffers(Cursor);
  Cursor.FPrepared := False;
end;

procedure TPQConnection.FreeFldBuffers(Cursor: TSQLCursor);
var
  C: TPQCursor;
begin
  C := TPQCursor(Cursor);
  if C = nil then
    Exit;
  if C.Res <> nil then
    PQ.Clear(C.Res);
  C.Res := nil;
  inherited FreeFldBuffers(Cursor);
end;

{ The type that a parameter says it has; 0: what the statement needs there }
function ParamOid(P: TParam): cuint;
begin
  case P.DataType of
    ftSmallint, ftWord, ftInteger, ftAutoInc: Result := OidInt4;
    ftLargeint: Result := OidInt8;
    ftBoolean: Result := OidBool;
    ftFloat: Result := OidFloat8;
    ftCurrency, ftBCD, ftFMTBcd: Result := OidNumeric;
    ftDate: Result := OidDate;
    ftTime: Result := OidTime;
    ftDateTime, ftTimeStamp: Result := OidTimeStamp;
    ftBlob, ftBytes, ftVarBytes, ftGraphic: Result := OidBytea;
  else
    Result := 0;
  end;
end;

procedure TPQConnection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
var
  C: TPQCursor;
  Types, Lengths, Formats: array of cuint;
  Texts: array of string;
  Values: array of PChar;
  I, N, K: Integer;
  P: TParam;
  Res: Pointer;
  T: TPQTrans;
begin
  C := TPQCursor(Cursor);
  FreeFldBuffers(C);
  C.Session := TSession(MainSession);
  for I := 0 to FSessions.Count - 1 do
    if TSession(FSessions[I]).Conn = ATransaction.Handle then
      C.Session := TSession(FSessions[I]);
  N := 0;
  for I := 0 to High(C.Binding) do
    if C.Binding[I] >= N then
      N := C.Binding[I] + 1;
  LogParams(AParams);
  if N = 0 then
    { (can be more than one statement) }
    Res := PQ.Exec(C.Session.Conn, PChar(C.SQL))
  else
  begin
    SetLength(Types, N);
    SetLength(Lengths, N);
    SetLength(Formats, N);
    SetLength(Texts, N);
    SetLength(Values, N);
    for I := 0 to N - 1 do
    begin
      P := AParams[I];
      Types[I] := ParamOid(P);
      Formats[I] := Ord(Types[I] = OidBytea);
      Values[I] := nil;
      if P.IsNull then
        Continue;
      Texts[I] := ParamToText(P);
      Lengths[I] := Length(Texts[I]);
      Values[I] := PChar(Texts[I]);
    end;
    Res := PQ.ExecParams(C.Session.Conn, PChar(C.SQL), N, @Types[0], @Values[0], @Lengths[0], @Formats[0], 0);
  end;
  CheckResult(C.Session, Res, SErrExecuteFailed);
  C.Res := Res;
  C.Row := -1;
  C.Rows := PQ.NTuples(Res);
  C.FSelectable := PQ.ResultStatus(Res) = PGRES_TUPLES_OK;
end;

function TPQConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  Result := -1;
  if (Cursor <> nil) and (TPQCursor(Cursor).Res <> nil) then
    Result := StrToInt64Def(StrPas(PQ.CmdTuples(TPQCursor(Cursor).Res)), -1);
end;

{ --- the fields --- }

{ A type that a CREATE TYPE ... AS ENUM made }
function TPQConnection.IsEnumeration(Session: Pointer; AType: cuint): Boolean;
var
  Res: Pointer;
  Name, Kind: string;
begin
  Name := IntToStr(AType);
  Kind := FTypes.Values[Name];
  if Kind = '' then
  begin
    Kind := '?';
    Res := PQ.Exec(TSession(Session).Conn, PChar('SELECT typtype FROM pg_catalog.pg_type WHERE oid=' + Name));
    if (PQ.ResultStatus(Res) = PGRES_TUPLES_OK) and (PQ.NTuples(Res) > 0) then
      Kind := StrPas(PQ.GetValue(Res, 0, 0));
    PQ.Clear(Res);
    FTypes.Values[Name] := Kind;
  end;
  Result := Kind = 'e';
end;

procedure TPQConnection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  C: TPQCursor;
  I, Size, Precision, M: Integer;
  T: TFieldType;
  O: cuint;
begin
  C := TPQCursor(Cursor);
  if C.Res = nil then
    Exit;
  for I := 0 to PQ.NFields(C.Res) - 1 do
  begin
    O := cuint(PQ.FType(C.Res, I));
    { the length, or the precision and the scale, and 4 }
    M := PQ.FMod(C.Res, I);
    Size := 0;
    Precision := 0;
    case O of
      OidVarChar, OidBPChar:
        begin
          T := ftString;
          Size := AnyLength;
          if M >= 4 then
            Size := M - 4;
        end;
      OidName:
        begin
          T := ftString;
          Size := 64;
        end;
      OidInet:
        begin
          T := ftString;
          Size := 43;
        end;
      OidChar:
        begin
          T := ftFixedChar;
          Size := 1;
        end;
      OidMacAddr:
        begin
          T := ftFixedChar;
          Size := 17;
        end;
      OidUUID:
        begin
          T := ftGuid;
          Size := 38;
        end;
      OidBool: T := ftBoolean;
      OidInt2: T := ftSmallint;
      OidInt4: T := ftInteger;
      OidOid, OidInt8: T := ftLargeint;
      OidFloat4, OidFloat8: T := ftFloat;
      OidMoney: T := ftCurrency;
      OidNumeric:
        begin
          { without a precision it can have any }
          T := ftFMTBcd;
          Size := 20;
          if M >= 4 then
          begin
            Size := (M - 4) and $7FF;
            Precision := (M - 4) shr 16;
            if (Size < 5) and (Precision - Size < 15) then
              T := ftBCD;
          end;
        end;
      OidDate: T := ftDate;
      OidTime, OidTimeTZ, OidInterval: T := ftTime;
      OidTimeStamp, OidTimeStampTZ: T := ftDateTime;
      OidBytea: T := ftBlob;
    else
      T := ftMemo;
      if (O >= FirstOwnOid) and IsEnumeration(C.Session, O) then
      begin
        T := ftString;
        Size := 63;
      end;
    end;
    AddColumn(FieldDefs, StrPas(PQ.FName(C.Res, I)), T, Size, Precision, False);
  end;
end;

function TPQConnection.Fetch(Cursor: TSQLCursor): Boolean;
var
  C: TPQCursor;
begin
  C := TPQCursor(Cursor);
  Inc(C.Row);
  Result := (C.Res <> nil) and (C.Row < C.Rows);
end;

{ '1 year 2 mons 3 days -04:05:06.7', a month as 30 days }
function IntervalToTime(const S: string): TDateTime;
var
  L: TStringList;
  I: Integer;
  N: Double;
begin
  Result := 0;
  L := TStringList.Create;
  try
    L.Delimiter := ' ';
    L.DelimitedText := S;
    I := 0;
    while I < L.Count do
    begin
      if Pos(':', L[I]) > 0 then
        Result := Result + TextToTime(StringReplace(L[I], '+', '', []))
      else if I + 1 < L.Count then
      begin
        N := StrToIntDef(L[I], 0);
        Inc(I);
        case L[I][1] of
          'y': Result := Result + N * 365;
          'm': Result := Result + N * 30;
          'd': Result := Result + N;
        end;
      end;
      Inc(I);
    end;
  finally
    L.Free;
  end;
end;

{ '-$1,234.50', as the server's locale writes it }
function MoneyToText(const S: string): string;
var
  I, Last: Integer;
begin
  Result := '';
  Last := 0;
  for I := 1 to Length(S) do
    if S[I] in ['.', ','] then
      Last := I;
  { a group has three digits }
  if Length(S) - Last = 3 then
    Last := 0;
  for I := 1 to Length(S) do
    if S[I] in ['0'..'9', '-'] then
      Result := Result + S[I]
    else if (S[I] = '(') and (Result = '') then
      Result := '-'
    else if I = Last then
      Result := Result + '.';
end;

function TPQConnection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  C: TPQCursor;
  P: PChar;
  N, L: Integer;
  S: string;
begin
  C := TPQCursor(Cursor);
  N := FieldDef.FieldNo - 1;
  CreateBlob := False;
  Result := PQ.GetIsNull(C.Res, C.Row, N) = 0;
  if not Result then
    Exit;
  P := PQ.GetValue(C.Res, C.Row, N);
  L := PQ.GetLength(C.Res, C.Row, N);
  case cuint(PQ.FType(C.Res, N)) of
    OidUUID: S := '{' + UpperCase(StrPas(P)) + '}';
    OidMoney: S := MoneyToText(StrPas(P));
    OidInterval:
      begin
        PDateTime(Buffer)^ := IntervalToTime(StrPas(P));
        Exit;
      end;
    OidNumeric, OidFloat4, OidFloat8:
      begin
        S := StrPas(P);
        { 'NaN', 'Infinity' }
        if S[Length(S)] in ['N', 'y'] then
          Exit(False);
      end;
  else
    Result := TextToField(P, L, FieldDef, Buffer, CreateBlob);
    Exit;
  end;
  Result := TextToField(PChar(S), Length(S), FieldDef, Buffer, CreateBlob);
end;

procedure TPQConnection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
  ATransaction: TSQLTransaction);
var
  C: TPQCursor;
  N: Integer;
  P: Pointer;
  L: culong;
begin
  C := TPQCursor(Cursor);
  N := FieldDef.FieldNo - 1;
  if PQ.FType(C.Res, N) <> OidBytea then
  begin
    BytesToBlob(PQ.GetValue(C.Res, C.Row, N), PQ.GetLength(C.Res, C.Row, N), ABlobBuf);
    Exit;
  end;
  L := 0;
  P := PQ.Unescape(PQ.GetValue(C.Res, C.Row, N), @L);
  BytesToBlob(P, L, ABlobBuf);
  PQ.FreeMem_(P);
end;

{ --- the database about itself --- }

function TPQConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
const
  Relations = 'SELECT c.oid AS recno, current_database() AS catalog_name, n.nspname AS schema_name, ' +
    'c.relname AS table_name, 0 AS table_type FROM pg_catalog.pg_class c ' +
    'LEFT JOIN pg_catalog.pg_namespace n ON c.relnamespace=n.oid WHERE c.relkind IN (''r'',''p'') AND n.nspname ';
  System = 'IN (''pg_catalog'',''information_schema'') ORDER BY c.relname';
begin
  case SchemaType of
    stTables: Result := Relations + 'NOT ' + System;
    stSysTables: Result := Relations + System;
    stColumns:
      Result := 'SELECT a.attnum AS recno, current_database() AS catalog_name, n.nspname AS schema_name, ' +
        'c.relname AS table_name, a.attname AS column_name, a.attnum AS column_position, 0 AS column_type, ' +
        'a.atttypid AS column_datatype, t.typname AS column_typename, 0 AS column_subtype, ' +
        '0 AS column_precision, 0 AS column_scale, a.atttypmod AS column_length, ' +
        'NOT a.attnotnull AS column_nullable FROM pg_catalog.pg_class c ' +
        'JOIN pg_catalog.pg_attribute a ON c.oid=a.attrelid JOIN pg_catalog.pg_type t ON t.oid=a.atttypid ' +
        'LEFT JOIN pg_catalog.pg_namespace n ON c.relnamespace=n.oid WHERE a.attnum>0 AND NOT a.attisdropped ' +
        'AND upper(c.relname)=' + QuotedStr(UpperCase(SchemaObjectName)) + ' ORDER BY a.attnum';
  else
    Result := inherited GetSchemaInfoSQL(SchemaType, SchemaObjectName, SchemaPattern);
  end;
end;

function TPQConnection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := 'SELECT nextval(' + QuotedStr(SequenceName) + ')';
end;

procedure TPQConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  Res, Conn: Pointer;
  Name, S: string;
  D: TIndexDef;
  I: Integer;
begin
  Conn := GetHandle;
  if (Transaction <> nil) and Transaction.Active then
    Conn := Transaction.Handle;
  { to_regclass finds the name as a statement does, and nothing isn't an error, which would cost the
    transaction }
  if PQ.ServerVersion(Conn) >= 90600 then
    S := 'i.indrelid=to_regclass(' + QuotedStr(TableName) + ')'
  else
    S := 'i.indrelid IN (SELECT oid FROM pg_catalog.pg_class WHERE relname=lower(' +
      QuotedStr(StringReplace(TableName, '"', '', [rfReplaceAll])) + ') AND pg_table_is_visible(oid))';
  S := 'SELECT ic.relname, ta.attname, i.indisprimary, i.indisunique FROM pg_catalog.pg_index i ' +
    'JOIN pg_catalog.pg_class ic ON ic.oid=i.indexrelid ' +
    'JOIN pg_catalog.pg_attribute ia ON ia.attrelid=i.indexrelid ' +
    'JOIN pg_catalog.pg_attribute ta ON ta.attrelid=i.indrelid AND ta.attnum=i.indkey[ia.attnum-1] ' +
    'WHERE i.indpred IS NULL AND ' + S + ' ORDER BY ic.relname, ia.attnum';
  Res := PQ.Exec(Conn, PChar(S));
  CheckResult(MainSession, Res, SErrExecuteFailed);
  try
    D := nil;
    for I := 0 to PQ.NTuples(Res) - 1 do
    begin
      Name := StrPas(PQ.GetValue(Res, I, 0));
      if (D <> nil) and (D.Name = Name) then
      begin
        D.Fields := D.Fields + ';' + StrPas(PQ.GetValue(Res, I, 1));
        Continue;
      end;
      D := IndexDefs.AddIndexDef;
      D.Name := Name;
      D.Fields := StrPas(PQ.GetValue(Res, I, 1));
      if StrPas(PQ.GetValue(Res, I, 2)) = 't' then
        D.Options := D.Options + [ixPrimary];
      if StrPas(PQ.GetValue(Res, I, 3)) = 't' then
        D.Options := D.Options + [ixUnique];
    end;
  finally
    PQ.Clear(Res);
  end;
end;

{ --- the kind of connection --- }

class function TPQConnectionDef.TypeName: string;
begin
  Result := 'PostgreSQL';
end;

class function TPQConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TPQConnection;
end;

class function TPQConnectionDef.Description: string;
begin
  Result := 'Connect to a PostgreSQL database directly via the client library';
end;

class function TPQConnectionDef.DefaultLibraryName: string;
begin
  Result := PQ.DefaultName;
end;

class function TPQConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := @InitialisePostgres3;
end;

class function TPQConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := @ReleasePostgres3;
end;

class function TPQConnectionDef.LoadedLibraryName: string;
begin
  Result := PQ.LoadedName;
end;

initialization
{$IFDEF WINDOWS}
  PQ := TPQLibrary.Create('PostgreSQL', ['libpq.dll'], ['PostgreSQL\*\bin', 'PostgreSQL\*\pgAdmin 4\runtime']);
{$ELSE}
  PQ := TPQLibrary.Create('PostgreSQL', ['libpq.so.5', 'libpq.so'], []);
{$ENDIF}
  PQ.OnLoad := PQ.Loaded;
  RegisterConnection(TPQConnectionDef);

finalization
  UnRegisterConnection(TPQConnectionDef);
  FreeAndNil(PQ);
end.
