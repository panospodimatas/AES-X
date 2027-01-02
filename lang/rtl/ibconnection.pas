unit IBConnection;
{ gxPascal's own: SQLDB's connection to Firebird (and InterBase), by Free Pascal's names.

  The client library, fbclient, is loaded when a connection opens: it can be beside the program, on the PATH,
  or as Firebird's installation left it. With an empty HostName it opens the file itself when it is (or has)
  the embedded engine. Texts are UTF-8 unless CharSet says another.

  The library changes values to and from texts, so what a newer server has (INT128, DECFLOAT, times with a
  zone) works as well; only floating point numbers and blobs go as they are. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, CTypes, DB, BufDataset, SQLDB;

const
  DEFDIALECT = 3;

type
  ISC_STATUS = PtrInt;
  TStatusVector = array[0..19] of ISC_STATUS;

  EIBDatabaseError = class(ESQLDatabaseError)
  private
    FStatusVector: TStatusVector;
  public
    property StatusVector: TStatusVector read FStatusVector write FStatusVector;
    property GDSErrorCode: Integer read ErrorCode;
  end;

  TIBConnection = class(TSQLConnection)
  private
    FDatabaseHandle: cuint;
    FStatus: TStatusVector;
    FDialect, FServerDialect, FODSMajorVersion: Integer;
    FServerVersionString: string;
    FBlobSegmentSize: Word;
    FCheckTransactionParams, FUseConnectionCharSetIfNone, FWireCompression: Boolean;
    function GetDialect: Integer;
    function GetODSMajorVersion: Integer;
    function IsDialectStored: Boolean;
    function FullName: string;
    procedure Attach;
    procedure ReadDatabaseInfo;
    procedure Check(const What: string; Code: ISC_STATUS);
    procedure TransactionWords(const AParams: string; out Block: RawByteString);
    procedure SetParam(Cursor: TSQLCursor; Index: Integer; P: TParam);
    function WriteBlob(Trans: cuint; const S: RawByteString): Int64;
    procedure Drop(Cursor: TSQLCursor);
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
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; override;
  public
    constructor Create(AOwner: TComponent); override;
    function GetConnectionInfo(InfoType: TConnInfoType): string; override;
    { Params: PAGE_SIZE=16384 }
    procedure CreateDB; override;
    procedure DropDB; override;
    { Only kept }
    property BlobSegmentSize: Word read FBlobSegmentSize write FBlobSegmentSize;
    property ODSMajorVersion: Integer read GetODSMajorVersion;
  published
    property DatabaseName;
    property Dialect: Integer read GetDialect write FDialect stored IsDialectStored default DEFDIALECT;
    { A word in a transaction's Params that isn't one of Firebird's is an error }
    property CheckTransactionParams: Boolean read FCheckTransactionParams write FCheckTransactionParams;
    property KeepConnection;
    property LoginPrompt;
    property Params;
    property OnLogin;
    property Port stored False;
    { Only kept }
    property UseConnectionCharSetIfNone: Boolean read FUseConnectionCharSetIfNone write
      FUseConnectionCharSetIfNone;
    property WireCompression: Boolean read FWireCompression write FWireCompression default False;
  end;

  TIBConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

{ The client library; how many use it }
function InitialiseIBase60(const LibraryName: string = ''): Integer;
procedure ReleaseIBase60;

implementation

uses
  SQLValues, DBConst;

const
  SErrTransactionWord = 'Invalid parameter for transaction: "%s"';
  SErrParameters = 'The statement has more parameters than were found in it';
  SErrTooLong = 'The value of parameter "%s" is too long';

  SQL_VARYING = 448;
  SQL_TEXT = 452;
  SQL_DOUBLE = 480;
  SQL_FLOAT = 482;
  SQL_LONG = 496;
  SQL_SHORT = 500;
  SQL_TIMESTAMP = 510;
  SQL_BLOB = 520;
  SQL_D_FLOAT = 530;
  SQL_ARRAY = 540;
  SQL_TYPE_TIME = 560;
  SQL_TYPE_DATE = 570;
  SQL_INT64 = 580;
  SQL_BOOLEAN_INTERBASE = 590;
  SQL_TIMESTAMP_TZ_EX = 32748;
  SQL_TIME_TZ_EX = 32750;
  SQL_INT128 = 32752;
  SQL_TIMESTAMP_TZ = 32754;
  SQL_TIME_TZ = 32756;
  SQL_DEC16 = 32760;
  SQL_DEC34 = 32762;
  SQL_BOOLEAN = 32764;
  SQL_NULL = 32766;

  CharSetOctets = 1;
  CharSetUnicodeFSS = 3;
  CharSetUTF8 = 4;
  { room for any number or time as a text }
  TextLength = 100;
  LongestText = 32765;

  DSQL_close = 1;
  DSQL_drop = 2;
  isc_segment = 335544366;
  isc_segstr_eof = 335544367;

  isc_dpb_version1 = 1;
  isc_dpb_user_name = 28;
  isc_dpb_password = 29;
  isc_dpb_lc_ctype = 48;
  isc_dpb_sql_role_name = 60;
  isc_dpb_utf8_filename = 77;
  isc_dpb_config = 87;

  isc_info_end = 1;
  isc_info_ods_version = 32;
  isc_info_db_sql_dialect = 62;
  isc_info_firebird_version = 103;
  isc_info_sql_stmt_type = 21;
  isc_info_sql_records = 23;
  isc_info_req_select_count = 13;

  stmt_select = 1;
  stmt_insert = 2;
  stmt_update = 3;
  stmt_delete = 4;
  stmt_ddl = 5;
  stmt_exec_procedure = 8;
  stmt_select_for_upd = 12;

  { isc_tpb_ and the word; its place is its number, from 1 }
  TransactionWord: array[1..21] of string = ('consistency', 'concurrency', 'shared', 'protected', 'exclusive',
    'wait', 'nowait', 'read', 'write', 'lock_read', 'lock_write', 'verb_time', 'commit_time', 'ignore_limbo',
    'read_committed', 'autocommit', 'rec_version', 'no_rec_version', 'restart_requests', 'no_auto_undo',
    'lock_timeout');

type
  PHandle = ^cuint;
  PStatus = ^TStatusVector;
  PPStatus = ^PStatus;

  PSQLVar = ^TSQLVar;
  TSQLVar = record
    SQLType, SQLScale, SQLSubType, SQLLen: SmallInt;
    SQLData: PChar;
    SQLInd: PSmallInt;
    NameLength: SmallInt;
    Name: array[0..31] of Char;
    RelLength: SmallInt;
    RelName: array[0..31] of Char;
    OwnLength: SmallInt;
    OwnName: array[0..31] of Char;
    AliasLength: SmallInt;
    AliasName: array[0..31] of Char;
  end;
  PSQLDA = ^TSQLDA;
  TSQLDA = record
    Version: SmallInt;
    Id: array[0..7] of Char;
    Size: cint;
    { the room there is, and how many there are }
    SQLN, SQLD: SmallInt;
    Vars: array[0..16383] of TSQLVar;
  end;

  { the columns or the parameters of a statement }
  TVars = class
    DA: PSQLDA;
    { a value and its null mark each }
    Room: array of TBytes;
    Nulls: array of SmallInt;
    { as the server told them, before they became texts }
    SQLType, SQLSubType, SQLScale, SQLLen: array of Integer;
    constructor Create(Count: Integer);
    destructor Destroy; override;
    procedure Keep;
    procedure SetRoom(Index, AType, Bytes: Integer);
  end;

  TIBCursor = class(TSQLCursor)
    Statement, Trans: cuint;
    Kind: Integer;
    Binding: TParamBinding;
    Into, From: TVars;
    { a row that came with the execution }
    Single, IsOpen: Boolean;
  end;

  TIBTrans = class(TSQLHandle)
    Trans: cuint;
  end;

  TTeb = record
    DB: PHandle;
    { (a long; with its padding both systems read it right) }
    Length: PtrInt;
    Block: PChar;
  end;

  TAttach = function(St: PStatus; NameLen: SmallInt; Name: PChar; DB: PHandle; DPBLen: SmallInt; DPB: PChar):
    ISC_STATUS; cdecl;
  TOnHandle = function(St: PStatus; H: PHandle): ISC_STATUS; cdecl;
  TStartMultiple = function(St: PStatus; Trans: PHandle; Count: SmallInt; Teb: Pointer): ISC_STATUS; cdecl;
  TInfo = function(St: PStatus; H: PHandle; ItemsLen: SmallInt; Items: PChar; BufLen: SmallInt; Buf: PChar):
    ISC_STATUS; cdecl;
  TAllocate = function(St: PStatus; DB, Statement: PHandle): ISC_STATUS; cdecl;
  TPrepare = function(St: PStatus; Trans, Statement: PHandle; Len: Word; SQL: PChar; Dialect: Word; DA: PSQLDA):
    ISC_STATUS; cdecl;
  TDescribe = function(St: PStatus; Statement: PHandle; Version: Word; DA: PSQLDA): ISC_STATUS; cdecl;
  TExecute = function(St: PStatus; Trans, Statement: PHandle; Version: Word; DA: PSQLDA): ISC_STATUS; cdecl;
  TExecute2 = function(St: PStatus; Trans, Statement: PHandle; Version: Word; InDA, OutDA: PSQLDA): ISC_STATUS;
    cdecl;
  TImmediate = function(St: PStatus; DB, Trans: PHandle; Len: Word; SQL: PChar; Dialect: Word; DA: PSQLDA):
    ISC_STATUS; cdecl;
  TFreeStatement = function(St: PStatus; Statement: PHandle; Option: Word): ISC_STATUS; cdecl;
  TBlob = function(St: PStatus; DB, Trans, Blob: PHandle; Id: PInt64; BPBLen: SmallInt; BPB: PChar): ISC_STATUS;
    cdecl;
  TGetSegment = function(St: PStatus; Blob: PHandle; Actual: PWord; Len: Word; Buf: PChar): ISC_STATUS; cdecl;
  TPutSegment = function(St: PStatus; Blob: PHandle; Len: Word; Buf: PChar): ISC_STATUS; cdecl;
  TInterpret = function(Buf: PChar; Len: cuint; St: PPStatus): cint; cdecl;
  TSQLCode = function(St: PStatus): cint; cdecl;
  TGetState = procedure(Buf: PChar; St: PStatus); cdecl;
  TClientVersion = procedure(Buf: PChar); cdecl;
  TShutdown = function(Timeout: cuint; Reason: cint): cint; cdecl;

  TFBLibrary = class(TClientLibrary)
    Attach: TAttach;
    Detach, DropDatabase, Commit, Rollback, CommitRetaining, RollbackRetaining, CloseBlob: TOnHandle;
    StartMultiple: TStartMultiple;
    DatabaseInfo, SQLInfo: TInfo;
    Allocate: TAllocate;
    Prepare: TPrepare;
    Describe, DescribeBind, Fetch: TDescribe;
    Execute: TExecute;
    Execute2: TExecute2;
    Immediate: TImmediate;
    FreeStatement: TFreeStatement;
    OpenBlob, CreateBlob: TBlob;
    GetSegment: TGetSegment;
    PutSegment: TPutSegment;
    Interpret: TInterpret;
    SQLCode: TSQLCode;
    GetState: TGetState;
    ClientVersion: TClientVersion;
    Shutdown: TShutdown;
    procedure Loaded(Sender: TObject);
    procedure Unloading(Sender: TObject);
  end;

var
  FB: TFBLibrary;

procedure TFBLibrary.Loaded(Sender: TObject);
begin
  Attach := Find('isc_attach_database');
  Detach := Find('isc_detach_database');
  DropDatabase := Find('isc_drop_database');
  Commit := Find('isc_commit_transaction');
  Rollback := Find('isc_rollback_transaction');
  CommitRetaining := Find('isc_commit_retaining');
  RollbackRetaining := Find('isc_rollback_retaining');
  CloseBlob := Find('isc_close_blob');
  StartMultiple := Find('isc_start_multiple');
  DatabaseInfo := Find('isc_database_info');
  SQLInfo := Find('isc_dsql_sql_info');
  Allocate := Find('isc_dsql_allocate_statement');
  Prepare := Find('isc_dsql_prepare');
  Describe := Find('isc_dsql_describe');
  DescribeBind := Find('isc_dsql_describe_bind');
  Fetch := Find('isc_dsql_fetch');
  Execute := Find('isc_dsql_execute');
  Execute2 := Find('isc_dsql_execute2');
  Immediate := Find('isc_dsql_execute_immediate');
  FreeStatement := Find('isc_dsql_free_statement');
  OpenBlob := Find('isc_open_blob2');
  CreateBlob := Find('isc_create_blob2');
  GetSegment := Find('isc_get_segment');
  PutSegment := Find('isc_put_segment');
  Interpret := Find('fb_interpret');
  SQLCode := Find('isc_sqlcode');
  GetState := Find('fb_sqlstate', False);
  ClientVersion := Find('isc_get_client_version', False);
  Shutdown := Find('fb_shutdown', False);
end;

{ The embedded engine has threads that must be gone before its library is }
procedure TFBLibrary.Unloading(Sender: TObject);
begin
  if Assigned(Shutdown) then
    Shutdown(300, 1);
end;

function InitialiseIBase60(const LibraryName: string): Integer;
begin
  Result := FB.Load(LibraryName);
end;

procedure ReleaseIBase60;
begin
  FB.Release;
end;

{ --- columns and parameters --- }

constructor TVars.Create(Count: Integer);
var
  Bytes: Integer;
begin
  inherited Create;
  if Count < 1 then
    Count := 1;
  Bytes := SizeOf(TSQLDA) - (16384 - Count) * SizeOf(TSQLVar);
  DA := AllocMem(Bytes);
  DA^.Version := 1;
  DA^.SQLN := Count;
end;

destructor TVars.Destroy;
begin
  FreeMem(DA);
  inherited Destroy;
end;

procedure TVars.Keep;
var
  I, N: Integer;
begin
  N := DA^.SQLD;
  SetLength(Room, N);
  SetLength(Nulls, N);
  SetLength(SQLType, N);
  SetLength(SQLSubType, N);
  SetLength(SQLScale, N);
  SetLength(SQLLen, N);
  for I := 0 to N - 1 do
  begin
    { the lowest bit: it can be null }
    SQLType[I] := DA^.Vars[I].SQLType and not 1;
    SQLSubType[I] := DA^.Vars[I].SQLSubType;
    SQLScale[I] := DA^.Vars[I].SQLScale;
    SQLLen[I] := Word(DA^.Vars[I].SQLLen);
  end;
end;

procedure TVars.SetRoom(Index, AType, Bytes: Integer);
var
  V: PSQLVar;
  L: Integer;
begin
  V := @DA^.Vars[Index];
  V^.SQLType := AType or 1;
  V^.SQLLen := Bytes;
  L := Bytes;
  if AType = SQL_VARYING then
    L := Bytes + 2;
  if Length(Room[Index]) < L + 8 then
    SetLength(Room[Index], L + 8);
  V^.SQLData := PChar(@Room[Index][0]);
  V^.SQLInd := @Nulls[Index];
  if AType = SQL_NULL then
    V^.SQLData := nil;
  { as a text a number has no scale, and its subtype would be a character set }
  if AType <> SQL_BLOB then
  begin
    V^.SQLScale := 0;
    if (SQLType[Index] <> SQL_TEXT) and (SQLType[Index] <> SQL_VARYING) then
      V^.SQLSubType := 0;
  end;
end;

{ --- the connection --- }

constructor TIBConnection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnOptions := [sqSupportParams, sqEscapeRepeat, sqSupportReturning, sqSequences];
  FieldNameQuoteChars := DoubleQuotes;
  FDialect := -1;
  FBlobSegmentSize := 80;
end;

{ Raises the library's error; 0 is none }
procedure TIBConnection.Check(const What: string; Code: ISC_STATUS);
var
  Msg, State: string;
  Buf: array[0..1023] of Char;
  P: PStatus;
  E: EIBDatabaseError;
begin
  if Code = 0 then
    Exit;
  Msg := '';
  P := @FStatus;
  while FB.Interpret(@Buf[0], SizeOf(Buf), @P) <> 0 do
    Msg := Msg + LineEnding + ' -' + StrPas(@Buf[0]);
  State := '';
  if Assigned(FB.GetState) then
  begin
    FB.GetState(@Buf[0], @FStatus);
    State := StrPas(@Buf[0]);
  end;
  E := EIBDatabaseError.CreateFmt('%s : %s', [What, Msg], Self, FStatus[1], State);
  E.StatusVector := FStatus;
  raise E;
end;

function TIBConnection.FullName: string;
begin
  Result := DatabaseName;
  if HostName = '' then
    Exit;
  if Port <> 0 then
    Result := HostName + '/' + IntToStr(Port) + ':' + Result
  else
    Result := HostName + ':' + Result;
end;

procedure TIBConnection.Attach;
var
  DPB, Name: RawByteString;
  I: Integer;

  procedure Put(Item: Integer; const S: string);
  begin
    if S <> '' then
      DPB := DPB + Chr(Item) + Chr(Length(S)) + S;
  end;

begin
  DPB := Chr(isc_dpb_version1);
  Put(isc_dpb_user_name, UserName);
  Put(isc_dpb_password, Password);
  Put(isc_dpb_sql_role_name, Role);
  Put(isc_dpb_lc_ctype, GetConnectionCharSet);
  if WireCompression or SameText(Params.Values['WireCompression'], 'true') then
    Put(isc_dpb_config, 'WireCompression=true');
  Name := FullName;
  for I := 1 to Length(Name) do
    if Name[I] > #127 then
    begin
      DPB := DPB + Chr(isc_dpb_utf8_filename) + #0;
      Break;
    end;
  FDatabaseHandle := 0;
  Check('DoInternalConnect', FB.Attach(@FStatus, Length(Name), PChar(Name), @FDatabaseHandle, Length(DPB),
    PChar(DPB)));
end;

{ A number of the library's answers: N bytes, the lowest first }
function Number(P: PChar; N: Integer): Int64;
var
  I: Integer;
begin
  Result := 0;
  for I := N - 1 downto 0 do
    Result := Result shl 8 or Ord(P[I]);
end;

procedure TIBConnection.ReadDatabaseInfo;
var
  Items: RawByteString;
  Buf: array[0..1023] of Char;
  P, L: Integer;
begin
  Items := Chr(isc_info_db_sql_dialect) + Chr(isc_info_ods_version) + Chr(isc_info_firebird_version) +
    Chr(isc_info_end);
  Check('ReadDatabaseInfo', FB.DatabaseInfo(@FStatus, @FDatabaseHandle, Length(Items), PChar(Items), SizeOf(Buf),
    @Buf[0]));
  P := 0;
  while (P < SizeOf(Buf) - 3) and (Buf[P] <> Chr(isc_info_end)) do
  begin
    L := Number(@Buf[P + 1], 2);
    case Ord(Buf[P]) of
      isc_info_db_sql_dialect: FServerDialect := Number(@Buf[P + 3], L);
      isc_info_ods_version: FODSMajorVersion := Number(@Buf[P + 3], L);
      isc_info_firebird_version:
        { how many, and the first one's length }
        if Buf[P + 3] > #0 then
          SetString(FServerVersionString, PChar(@Buf[P + 5]), Ord(Buf[P + 4]));
    end;
    Inc(P, L + 3);
  end;
end;

procedure TIBConnection.DoInternalConnect;
begin
  inherited DoInternalConnect;
  InitialiseIBase60;
  try
    Attach;
    ReadDatabaseInfo;
  except
    ReleaseIBase60;
    raise;
  end;
end;

procedure TIBConnection.DoInternalDisconnect;
var
  H: cuint;
begin
  inherited DoInternalDisconnect;
  FServerDialect := 0;
  FODSMajorVersion := 0;
  FServerVersionString := '';
  H := FDatabaseHandle;
  FDatabaseHandle := 0;
  if H = 0 then
    Exit;
  try
    if FB.Detach(@FStatus, @H) <> 0 then
      if not ForcedClose then
        Check('Close', FStatus[1]);
  finally
    ReleaseIBase60;
  end;
end;

function TIBConnection.GetHandle: Pointer;
begin
  Result := Pointer(PtrUInt(FDatabaseHandle));
end;

function TIBConnection.GetConnectionCharSet: string;
begin
  Result := Trim(CharSet);
  if Result = '' then
    Result := 'UTF8';
end;

function TIBConnection.GetDialect: Integer;
begin
  Result := FDialect;
  if Result < 0 then
    Result := FServerDialect;
  if Result = 0 then
    Result := DEFDIALECT;
end;

function TIBConnection.IsDialectStored: Boolean;
begin
  Result := FDialect >= 0;
end;

function TIBConnection.GetODSMajorVersion: Integer;
begin
  CheckConnected;
  Result := FODSMajorVersion;
end;

function TIBConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
var
  Buf: array[0..1023] of Char;
  P: Integer;
  Parts: TArray<string>;
begin
  Result := '';
  case InfoType of
    citServerType:
      begin
        Result := 'Firebird';
        if Connected and (FServerVersionString = '') then
          Result := 'Interbase';
      end;
    citServerVersion:
      begin
        { 'WI-V5.0.1.1469 Firebird 5.0': 050001 }
        P := Pos('-', FServerVersionString) + 2;
        if P > 2 then
          Parts := Copy(FServerVersionString, P, 20).Split(['.', ' ']);
        if Length(Parts) >= 3 then
          Result := Format('%.2d%.2d%.2d', [StrToIntDef(Parts[0], 0), StrToIntDef(Parts[1], 0),
            StrToIntDef(Parts[2], 0)]);
      end;
    citServerVersionString: Result := FServerVersionString;
    citClientVersion:
      begin
        InitialiseIBase60;
        try
          if Assigned(FB.ClientVersion) then
          begin
            FB.ClientVersion(@Buf[0]);
            Result := StrPas(@Buf[0]);
          end;
        finally
          ReleaseIBase60;
        end;
      end;
    citClientName: Result := TIBConnectionDef.LoadedLibraryName;
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

procedure TIBConnection.CreateDB;
var
  S: string;
  DB, Trans: cuint;
begin
  CheckDisConnected;
  S := 'CREATE DATABASE ' + QuotedStr(FullName);
  if UserName <> '' then
    S := S + ' USER ' + QuotedStr(UserName);
  if Password <> '' then
    S := S + ' PASSWORD ' + QuotedStr(Password);
  if Params.Values['PAGE_SIZE'] <> '' then
    S := S + ' PAGE_SIZE ' + Params.Values['PAGE_SIZE'];
  S := S + ' DEFAULT CHARACTER SET ' + GetConnectionCharSet;
  InitialiseIBase60;
  try
    DB := 0;
    Trans := 0;
    Check('CreateDB', FB.Immediate(@FStatus, @DB, @Trans, Length(S), PChar(S), Dialect, nil));
    Check('CreateDB', FB.Detach(@FStatus, @DB));
  finally
    ReleaseIBase60;
  end;
end;

procedure TIBConnection.DropDB;
begin
  CheckDisConnected;
  InitialiseIBase60;
  try
    Attach;
    try
      Check('DropDB', FB.DropDatabase(@FStatus, @FDatabaseHandle));
    finally
      FDatabaseHandle := 0;
    end;
  finally
    ReleaseIBase60;
  end;
end;

{ --- transactions --- }

function TIBConnection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TIBTrans.Create;
end;

function TIBConnection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
  if Trans <> nil then
    Result := Pointer(PtrUInt(TIBTrans(Trans).Trans));
end;

{ 'isc_tpb_read_committed', 'nowait', 'lock_read=ORDERS', 'lock_timeout=5' }
procedure TIBConnection.TransactionWords(const AParams: string; out Block: RawByteString);
var
  L: TStringList;
  I, K, N, V: Integer;
  S, Value, Version: string;
begin
  Version := #3;
  Block := '';
  L := TStringList.Create;
  try
    L.CommaText := AParams;
    for I := 0 to L.Count - 1 do
    begin
      S := LowerCase(Trim(L[I]));
      Value := '';
      N := Pos('=', S);
      if N > 0 then
      begin
        Value := Trim(Copy(Trim(L[I]), N + 1, MaxInt));
        S := Trim(Copy(S, 1, N - 1));
      end;
      if S = '' then
        Continue;
      if Copy(S, 1, 8) = 'isc_tpb_' then
        Delete(S, 1, 8);
      if S = 'version1' then
        Version := #1;
      if Copy(S, 1, 7) = 'version' then
        Continue;
      N := 0;
      for K := Low(TransactionWord) to High(TransactionWord) do
        if TransactionWord[K] = S then
          N := K;
      if N = 0 then
      begin
        if FCheckTransactionParams then
          DatabaseErrorFmt(SErrTransactionWord, [L[I]], Self);
        Continue;
      end;
      Block := Block + Chr(N);
      if (S = 'lock_read') or (S = 'lock_write') then
        Block := Block + Chr(Length(Value)) + Value
      else if S = 'lock_timeout' then
      begin
        V := StrToInt(Value);
        Block := Block + #4 + Chr(V and $FF) + Chr(V shr 8 and $FF) + Chr(V shr 16 and $FF) + Chr(V shr 24 and
          $FF);
      end;
    end;
  finally
    L.Free;
  end;
  Block := Version + Block;
end;

function TIBConnection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
var
  Teb: TTeb;
  Block: RawByteString;
begin
  TransactionWords(AParams, Block);
  Teb.DB := @FDatabaseHandle;
  Teb.Length := Length(Block);
  Teb.Block := PChar(Block);
  TIBTrans(Trans).Trans := 0;
  Check('StartTransaction', FB.StartMultiple(@FStatus, @TIBTrans(Trans).Trans, 1, @Teb));
  Result := True;
end;

function TIBConnection.Commit(Trans: TSQLHandle): Boolean;
begin
  if (FB.Commit(@FStatus, @TIBTrans(Trans).Trans) <> 0) and not ForcedClose then
    Check('Commit', FStatus[1]);
  Result := True;
end;

function TIBConnection.RollBack(Trans: TSQLHandle): Boolean;
begin
  if (FB.Rollback(@FStatus, @TIBTrans(Trans).Trans) <> 0) and not ForcedClose then
    Check('Rollback', FStatus[1]);
  Result := True;
end;

procedure TIBConnection.CommitRetaining(Trans: TSQLHandle);
begin
  Check('CommitRetaining', FB.CommitRetaining(@FStatus, @TIBTrans(Trans).Trans));
end;

procedure TIBConnection.RollBackRetaining(Trans: TSQLHandle);
begin
  Check('RollBackRetaining', FB.RollbackRetaining(@FStatus, @TIBTrans(Trans).Trans));
end;

{ --- statements --- }

function TIBConnection.StrToStatementType(S: string): TStatementType;
begin
  S := LowerCase(S);
  if S = 'with' then
    Result := stSelect
  else
    Result := inherited StrToStatementType(S);
end;

function TIBConnection.AllocateCursorHandle: TSQLCursor;
begin
  Result := TIBCursor.Create;
end;

procedure TIBConnection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  Drop(Cursor);
  FreeAndNil(Cursor);
end;

procedure TIBConnection.Drop(Cursor: TSQLCursor);
var
  C: TIBCursor;
begin
  C := TIBCursor(Cursor);
  if C = nil then
    Exit;
  if (C.Statement <> 0) and (FDatabaseHandle <> 0) then
    FB.FreeStatement(@FStatus, @C.Statement, DSQL_drop);
  C.Statement := 0;
  C.IsOpen := False;
  FreeAndNil(C.Into);
  FreeAndNil(C.From);
end;

procedure TIBConnection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
  AParams: TParams);
var
  C: TIBCursor;
  Trans: cuint;
  I, N: Integer;
  Item: array[0..0] of Char;
  Answer: array[0..15] of Char;
begin
  C := TIBCursor(Cursor);
  Drop(C);
  C.Binding := nil;
  if (AParams <> nil) and (AParams.Count > 0) then
    Buf := AParams.ParseSQL(Buf, False, False, True, psInterbase, C.Binding);
  Trans := cuint(PtrUInt(ATransaction.Handle));
  Check('PrepareStatement', FB.Allocate(@FStatus, @FDatabaseHandle, @C.Statement));
  try
    C.Into := TVars.Create(20);
    Check('PrepareStatement', FB.Prepare(@FStatus, @Trans, @C.Statement, 0, PChar(Buf), Dialect, C.Into.DA));
    N := C.Into.DA^.SQLD;
    if N > C.Into.DA^.SQLN then
    begin
      FreeAndNil(C.Into);
      C.Into := TVars.Create(N);
      Check('PrepareStatement', FB.Describe(@FStatus, @C.Statement, 1, C.Into.DA));
    end;
    C.Into.Keep;
    for I := 0 to N - 1 do
      case C.Into.SQLType[I] of
        SQL_TEXT, SQL_VARYING: C.Into.SetRoom(I, SQL_VARYING, C.Into.SQLLen[I]);
        SQL_DOUBLE, SQL_FLOAT, SQL_D_FLOAT: C.Into.SetRoom(I, SQL_DOUBLE, 8);
        SQL_BLOB, SQL_ARRAY: C.Into.SetRoom(I, C.Into.SQLType[I], 8);
      else
        C.Into.SetRoom(I, SQL_VARYING, TextLength);
      end;
    if Length(C.Binding) > 0 then
    begin
      C.From := TVars.Create(Length(C.Binding));
      Check('PrepareStatement', FB.DescribeBind(@FStatus, @C.Statement, 1, C.From.DA));
      if C.From.DA^.SQLD > C.From.DA^.SQLN then
        DatabaseError(SErrParameters, Self);
      C.From.Keep;
    end;
    Item[0] := Chr(isc_info_sql_stmt_type);
    Check('PrepareStatement', FB.SQLInfo(@FStatus, @C.Statement, 1, @Item[0], SizeOf(Answer), @Answer[0]));
    C.Kind := Number(@Answer[3], Number(@Answer[1], 2));
  except
    Drop(C);
    raise;
  end;
  { INSERT ... RETURNING is a procedure that gives a row }
  C.Single := (C.Kind = stmt_exec_procedure) and (N > 0);
  C.FSelectable := (C.Kind in [stmt_select, stmt_select_for_upd]) or C.Single;
  C.FPrepared := True;
end;

procedure TIBConnection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  Drop(Cursor);
  Cursor.FPrepared := False;
end;

procedure TIBConnection.FreeFldBuffers(Cursor: TSQLCursor);
var
  C: TIBCursor;
begin
  C := TIBCursor(Cursor);
  if C = nil then
    Exit;
  if C.IsOpen and not C.Single and (FDatabaseHandle <> 0) then
    { (after its transaction's end it is closed already) }
    FB.FreeStatement(@FStatus, @C.Statement, DSQL_close);
  C.IsOpen := False;
  inherited FreeFldBuffers(Cursor);
end;

function TIBConnection.WriteBlob(Trans: cuint; const S: RawByteString): Int64;
const
  Piece = 32000;
var
  Blob: cuint;
  P, N: Integer;
begin
  Blob := 0;
  Result := 0;
  Check('SetParameters', FB.CreateBlob(@FStatus, @FDatabaseHandle, @Trans, @Blob, @Result, 0, nil));
  P := 0;
  while P < Length(S) do
  begin
    N := Length(S) - P;
    if N > Piece then
      N := Piece;
    Check('SetParameters', FB.PutSegment(@FStatus, @Blob, N, PChar(S) + P));
    Inc(P, N);
  end;
  Check('SetParameters', FB.CloseBlob(@FStatus, @Blob));
end;

procedure TIBConnection.SetParam(Cursor: TSQLCursor; Index: Integer; P: TParam);
var
  V: TVars;
  T, L: Integer;
  S: RawByteString;
begin
  V := TIBCursor(Cursor).From;
  T := V.SQLType[Index];
  if T = SQL_NULL then
  begin
    { ? IS NULL: only whether it is }
    V.SetRoom(Index, SQL_NULL, 0);
    V.Nulls[Index] := -Ord(P.IsNull);
    Exit;
  end;
  if P.IsNull then
  begin
    V.SetRoom(Index, SQL_VARYING, 1);
    V.Nulls[Index] := -1;
    Exit;
  end;
  V.Nulls[Index] := 0;
  if T = SQL_BLOB then
  begin
    V.SetRoom(Index, SQL_BLOB, 8);
    PInt64(@V.Room[Index][0])^ := WriteBlob(TIBCursor(Cursor).Trans, ParamToText(P));
    Exit;
  end;
  if (P.DataType = ftFloat) and (T <> SQL_TEXT) and (T <> SQL_VARYING) then
  begin
    V.SetRoom(Index, SQL_DOUBLE, 8);
    PDouble(@V.Room[Index][0])^ := P.AsFloat;
    Exit;
  end;
  if (P.DataType = ftBoolean) and ((T = SQL_BOOLEAN) or (T = SQL_BOOLEAN_INTERBASE)) then
    S := BoolToStr(P.AsBoolean, 'true', 'false')
  else if P.DataType in [ftDate, ftTime, ftDateTime, ftTimeStamp] then
    { as the column is: a date with a time isn't one }
    case T of
      SQL_TYPE_DATE: S := Copy(DateTimeToText(P.AsDateTime), 1, 10);
      SQL_TYPE_TIME, SQL_TIME_TZ, SQL_TIME_TZ_EX: S := TimeToText(Frac(P.AsDateTime));
      SQL_TIMESTAMP, SQL_TIMESTAMP_TZ, SQL_TIMESTAMP_TZ_EX: S := DateTimeToText(P.AsDateTime);
    else
      S := ParamToText(P);
    end
  else
    S := ParamToText(P);
  L := Length(S);
  if L > LongestText then
    DatabaseErrorFmt(SErrTooLong, [P.Name], Self);
  V.SetRoom(Index, SQL_VARYING, L);
  PWord(@V.Room[Index][0])^ := L;
  if L > 0 then
    Move(S[1], V.Room[Index][2], L);
end;

procedure TIBConnection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
var
  C: TIBCursor;
  I: Integer;
  InDA: PSQLDA;
begin
  C := TIBCursor(Cursor);
  FreeFldBuffers(C);
  C.Trans := cuint(PtrUInt(ATransaction.Handle));
  InDA := nil;
  if C.From <> nil then
  begin
    LogParams(AParams);
    for I := 0 to High(C.Binding) do
      SetParam(C, I, AParams[C.Binding[I]]);
    InDA := C.From.DA;
  end;
  if C.Single then
    Check('Execute', FB.Execute2(@FStatus, @C.Trans, @C.Statement, 1, InDA, C.Into.DA))
  else
    Check('Execute', FB.Execute(@FStatus, @C.Trans, @C.Statement, 1, InDA));
  C.IsOpen := C.FSelectable;
end;

function TIBConnection.Fetch(Cursor: TSQLCursor): Boolean;
var
  C: TIBCursor;
  Code: ISC_STATUS;
begin
  C := TIBCursor(Cursor);
  if C.Single then
  begin
    Result := C.IsOpen;
    C.IsOpen := False;
    Exit;
  end;
  Code := FB.Fetch(@FStatus, @C.Statement, 1, C.Into.DA);
  Result := Code = 0;
  { 100: there are no more }
  if (Code <> 0) and (Code <> 100) then
    Check('Fetch', Code);
end;

function TIBConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
var
  C: TIBCursor;
  Item: array[0..0] of Char;
  Buf: array[0..127] of Char;
  P, L: Integer;
begin
  Result := -1;
  C := TIBCursor(Cursor);
  if (C = nil) or (C.Statement = 0) then
    Exit;
  Item[0] := Chr(isc_info_sql_records);
  Check('RowsAffected', FB.SQLInfo(@FStatus, @C.Statement, 1, @Item[0], SizeOf(Buf), @Buf[0]));
  if Buf[0] <> Chr(isc_info_sql_records) then
    Exit;
  { how many were read, inserted, updated, deleted }
  P := 3;
  while (P < SizeOf(Buf) - 7) and (Buf[P] <> Chr(isc_info_end)) do
  begin
    L := Number(@Buf[P + 1], 2);
    if (Ord(Buf[P]) <> isc_info_req_select_count) or C.FSelectable then
    begin
      if Result < 0 then
        Result := 0;
      if (Ord(Buf[P]) <> isc_info_req_select_count) or (C.Kind in [stmt_select, stmt_select_for_upd]) then
        Result := Result + Number(@Buf[P + 3], L);
    end;
    Inc(P, L + 3);
  end;
end;

{ --- the fields --- }

procedure TIBConnection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  V: TVars;
  I, Size, Precision, Chars: Integer;
  T: TFieldType;
  Name: string;
begin
  V := TIBCursor(Cursor).Into;
  if V = nil then
    Exit;
  for I := 0 to High(V.SQLType) do
  begin
    Size := 0;
    Precision := 0;
    Chars := V.SQLSubType[I] and $FF;
    case V.SQLType[I] of
      SQL_TEXT, SQL_VARYING:
        begin
          Size := V.SQLLen[I];
          T := ftString;
          if V.SQLType[I] = SQL_TEXT then
            T := ftFixedChar;
          case Chars of
            CharSetOctets:
              begin
                T := ftVarBytes;
                if V.SQLType[I] = SQL_TEXT then
                  T := ftBytes;
              end;
            CharSetUnicodeFSS: Size := Size div 3;
            CharSetUTF8: Size := Size div 4;
          end;
        end;
      SQL_SHORT, SQL_LONG, SQL_INT64, SQL_INT128:
        begin
          Size := -V.SQLScale[I];
          case V.SQLType[I] of
            SQL_SHORT: T := ftSmallint;
            SQL_LONG: T := ftInteger;
            SQL_INT64: T := ftLargeint;
          else
            T := ftFMTBcd;
          end;
          if (Size > 0) and (T <> ftFMTBcd) then
          begin
            case T of
              ftSmallint: Precision := 4;
              ftInteger: Precision := 9;
            else
              Precision := 18;
            end;
            T := ftBCD;
            if Size > 4 then
              T := ftFMTBcd;
          end;
        end;
      SQL_DEC16, SQL_DEC34:
        begin
          T := ftFMTBcd;
          Size := 20;
        end;
      SQL_DOUBLE, SQL_FLOAT, SQL_D_FLOAT: T := ftFloat;
      SQL_TYPE_DATE: T := ftDate;
      SQL_TYPE_TIME, SQL_TIME_TZ, SQL_TIME_TZ_EX: T := ftTime;
      SQL_TIMESTAMP, SQL_TIMESTAMP_TZ, SQL_TIMESTAMP_TZ_EX: T := ftDateTime;
      SQL_BOOLEAN, SQL_BOOLEAN_INTERBASE: T := ftBoolean;
      SQL_BLOB:
        begin
          T := ftBlob;
          if V.SQLSubType[I] = 1 then
            T := ftMemo;
        end;
      SQL_ARRAY: T := ftBlob;
    else
      T := ftString;
      Size := TextLength;
    end;
    SetString(Name, PChar(@V.DA^.Vars[I].AliasName[0]), V.DA^.Vars[I].AliasLength);
    AddColumn(FieldDefs, Name, T, Size, Precision, False);
  end;
end;

{ '1-DEC-2026 6:00:00.5000', as the library writes a TIMESTAMP (a DATE is '2026-12-01'), as '2026-12-1 6:00:00.5000' }
function MonthByNumber(const S: string): string;
const
  Months = 'JANFEBMARAPRMAYJUNJULAUGSEPOCTNOVDEC';
var
  P, N, Year: Integer;
begin
  Result := S;
  P := Pos('-', S);
  if (P = 0) or (Copy(S, P + 4, 1) <> '-') then
    Exit;
  N := Pos(UpperCase(Copy(S, P + 1, 3)), Months);
  if N mod 3 <> 1 then
    Exit;
  Year := P + 5;
  while (Year <= Length(S)) and (S[Year] in ['0'..'9']) do
    Inc(Year);
  Result := Format('%s-%d-%s', [Copy(S, P + 5, Year - P - 5), N div 3 + 1, Copy(S, 1, P - 1)]) +
    Copy(S, Year, MaxInt);
end;

function TIBConnection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  V: TVars;
  N, L: Integer;
  P: PChar;
  S: string;
begin
  V := TIBCursor(Cursor).Into;
  N := FieldDef.FieldNo - 1;
  CreateBlob := False;
  Result := V.Nulls[N] >= 0;
  if not Result then
    Exit;
  P := PChar(@V.Room[N][0]);
  case V.SQLType[N] of
    SQL_BLOB: CreateBlob := True;
    SQL_ARRAY: Result := False;
    SQL_DOUBLE, SQL_FLOAT, SQL_D_FLOAT: PDouble(Buffer)^ := PDouble(P)^;
  else
    L := PWord(P)^;
    Inc(P, 2);
    { CHAR(n) comes filled up with spaces }
    if FieldDef.DataType = ftFixedChar then
      while (L > 0) and (P[L - 1] = ' ') do
        Dec(L);
    if FieldDef.DataType in [ftDateTime, ftTimeStamp] then
    begin
      SetString(S, P, L);
      S := MonthByNumber(S);
      Result := TextToField(PChar(S), Length(S), FieldDef, Buffer, CreateBlob);
    end
    else
      Result := TextToField(P, L, FieldDef, Buffer, CreateBlob);
  end;
end;

procedure TIBConnection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
  ATransaction: TSQLTransaction);
var
  C: TIBCursor;
  V: TVars;
  N, Size: Integer;
  Blob, Trans: cuint;
  Code: ISC_STATUS;
  Got: Word;
  Buf: TBytes;
  P: PChar;
begin
  C := TIBCursor(Cursor);
  V := C.Into;
  N := FieldDef.FieldNo - 1;
  P := PChar(@V.Room[N][0]);
  if V.SQLType[N] <> SQL_BLOB then
  begin
    { a long VARCHAR as a memo }
    BytesToBlob(P + 2, PWord(P)^, ABlobBuf);
    Exit;
  end;
  Trans := cuint(PtrUInt(ATransaction.Handle));
  Blob := 0;
  Check('LoadBlobIntoBuffer', FB.OpenBlob(@FStatus, @FDatabaseHandle, @Trans, @Blob, PInt64(P), 0, nil));
  Size := 0;
  SetLength(Buf, 65536);
  repeat
    if Length(Buf) - Size < 32768 then
      SetLength(Buf, Length(Buf) * 2);
    Got := 0;
    Code := FB.GetSegment(@FStatus, @Blob, @Got, 32767, PChar(@Buf[Size]));
    if (Code <> 0) and (FStatus[1] <> isc_segment) then
    begin
      if FStatus[1] <> isc_segstr_eof then
        Check('LoadBlobIntoBuffer', Code);
      Break;
    end;
    Inc(Size, Got);
  until False;
  FB.CloseBlob(@FStatus, @Blob);
  BytesToBlob(@Buf[0], Size, ABlobBuf);
end;

{ --- the database about itself --- }

function TIBConnection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := Format('SELECT gen_id(%s, %d) FROM RDB$DATABASE', [SequenceName, IncrementBy]);
end;

function TIBConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
var
  Where: string;
begin
  Where := QuotedStr(DatabaseName) + ' AS catalog_name, '''' AS schema_name, ';
  case SchemaType of
    stTables, stSysTables:
      begin
        Result := 'SELECT rdb$relation_id AS recno, ' + Where + 'rdb$relation_name AS table_name, ' +
          '0 AS table_type FROM rdb$relations WHERE coalesce(rdb$system_flag, 0)';
        if SchemaType = stTables then
          Result := Result + '=0'
        else
          Result := Result + '>0';
        Result := Result + ' ORDER BY rdb$relation_name';
      end;
    stProcedures:
      Result := 'SELECT rdb$procedure_id AS recno, ' + Where + 'rdb$procedure_name AS procedure_name, ' +
        '0 AS procedure_type, rdb$procedure_inputs AS in_params, rdb$procedure_outputs AS out_params ' +
        'FROM rdb$procedures WHERE coalesce(rdb$system_flag, 0)=0';
    stColumns:
      Result := 'SELECT rdb$field_id AS recno, ' + Where + 'rdb$relation_name AS table_name, ' +
        'r.rdb$field_name AS column_name, rdb$field_position+1 AS column_position, 0 AS column_type, ' +
        'rdb$field_type AS column_datatype, rdb$type_name AS column_typename, ' +
        'rdb$field_sub_type AS column_subtype, rdb$field_precision AS column_precision, ' +
        '-rdb$field_scale AS column_scale, rdb$field_length AS column_length, ' +
        'CASE r.rdb$null_flag WHEN 1 THEN 0 ELSE 1 END AS column_nullable FROM rdb$relation_fields r ' +
        'JOIN rdb$fields f ON r.rdb$field_source=f.rdb$field_name LEFT JOIN rdb$types t ' +
        'ON f.rdb$field_type=t.rdb$type AND t.rdb$field_name=''RDB$FIELD_TYPE'' WHERE rdb$relation_name=' +
        QuotedStr(UpperCase(SchemaObjectName)) + ' ORDER BY rdb$field_position';
    stSequences:
      Result := 'SELECT rdb$generator_id AS recno, ' + QuotedStr(DatabaseName) + ' AS sequence_catalog, ' +
        ''''' AS sequence_schema, rdb$generator_name AS sequence_name FROM rdb$generators ' +
        'WHERE coalesce(rdb$system_flag, 0)=0 ORDER BY rdb$generator_name';
  else
    DatabaseError(SMetadataUnavailable);
  end;
end;

procedure TIBConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  Q: TCustomSQLQuery;
  D: TIndexDef;
  Name: string;
begin
  if Transaction = nil then
    Exit;
  if Copy(TableName, 1, 1) = '"' then
    TableName := AnsiDequotedStr(TableName, '"')
  else
    TableName := UpperCase(TableName);
  Q := CreateCustomQuery(nil);
  try
    Q.Database := Self;
    Q.Transaction := Transaction;
    Q.ParseSQL := False;
    Q.UsePrimaryKeyAsKey := False;
    Q.SQL.Text := 'SELECT i.rdb$index_name, s.rdb$field_name, i.rdb$unique_flag, c.rdb$constraint_type, ' +
      'i.rdb$index_type FROM rdb$indices i JOIN rdb$index_segments s ON s.rdb$index_name=i.rdb$index_name ' +
      'LEFT JOIN rdb$relation_constraints c ON c.rdb$index_name=i.rdb$index_name WHERE i.rdb$relation_name=' +
      QuotedStr(TableName) + ' ORDER BY i.rdb$index_name, s.rdb$field_position';
    Q.Open;
    D := nil;
    while not Q.EOF do
    begin
      Name := Trim(Q.Fields[0].AsString);
      if (D <> nil) and (D.Name = Name) then
        D.Fields := D.Fields + ';' + Trim(Q.Fields[1].AsString)
      else
      begin
        D := IndexDefs.AddIndexDef;
        D.Name := Name;
        D.Fields := Trim(Q.Fields[1].AsString);
        if Trim(Q.Fields[3].AsString) = 'PRIMARY KEY' then
          D.Options := D.Options + [ixPrimary];
        if Q.Fields[2].AsInteger = 1 then
          D.Options := D.Options + [ixUnique];
        if Q.Fields[4].AsInteger = 1 then
          D.Options := D.Options + [ixDescending];
      end;
      Q.Next;
    end;
  finally
    Q.Free;
  end;
end;

{ --- the kind of connection --- }

class function TIBConnectionDef.TypeName: string;
begin
  Result := 'Firebird';
end;

class function TIBConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TIBConnection;
end;

class function TIBConnectionDef.Description: string;
begin
  Result := 'Connect to Firebird/Interbase directly via the client library';
end;

class function TIBConnectionDef.DefaultLibraryName: string;
begin
  Result := FB.DefaultName;
end;

class function TIBConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := @InitialiseIBase60;
end;

class function TIBConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := @ReleaseIBase60;
end;

class function TIBConnectionDef.LoadedLibraryName: string;
begin
  Result := FB.LoadedName;
end;

initialization
{$IFDEF WINDOWS}
  FB := TFBLibrary.Create('Firebird', ['fbclient.dll', 'gds32.dll'], ['Firebird\*', 'Firebird\*\bin']);
{$ELSE}
  FB := TFBLibrary.Create('Firebird', ['libfbclient.so.2', 'libfbclient.so', 'libgds.so'], []);
{$ENDIF}
  FB.OnLoad := FB.Loaded;
  FB.OnUnload := FB.Unloading;
  RegisterConnection(TIBConnectionDef);

finalization
  UnRegisterConnection(TIBConnectionDef);
  FreeAndNil(FB);
end.
