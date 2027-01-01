unit OracleConnection;
{ gxPascal's own: SQLDB's connection to Oracle, by Free Pascal's names.

  The client library is Oracle's OCI (oci.dll, libclntsh.so), of a full client or of the Instant Client. It is
  loaded when a connection opens: it can be on the PATH, in ORACLE_HOME, or beside the program. DatabaseName
  is the service; with a HostName (and a Port) no tnsnames.ora is needed.

  Numbers, dates and intervals come as texts, in formats that this unit sets for the session; texts are
  UTF-8. Parameters are the server's own, also a PL/SQL block's results (ParamType ptOutput). }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, CTypes, DB, BufDataset, SQLDB;

type
  EOraDatabaseError = class(ESQLDatabaseError)
  public
    property ORAErrorCode: Integer read ErrorCode;
  end;

  TOracleConnection = class(TSQLConnection)
  private
    FEnv, FError, FService: Pointer;
    FPrefetchRowCount: Integer;
    procedure Check(Code: cint);
    procedure Run(const ASQL: string);
    procedure BindParam(Cursor: TSQLCursor; Index: Integer; P: TParam);
    procedure TakeResults(Cursor: TSQLCursor; AParams: TParams);
    procedure DefineColumns(Cursor: TSQLCursor);
    procedure Drop(Cursor: TSQLCursor);
  protected
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    function GetHandle: Pointer; override;
    function GetConnectionCharSet: string; override;
    function AllocateCursorHandle: TSQLCursor; override;
    procedure DeAllocateCursorHandle(var Cursor: TSQLCursor); override;
    function AllocateTransactionHandle: TSQLHandle; override;
    function GetTransactionHandle(Trans: TSQLHandle): Pointer; override;
    function StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean; override;
    function Commit(Trans: TSQLHandle): Boolean; override;
    function RollBack(Trans: TSQLHandle): Boolean; override;
    procedure CommitRetaining(Trans: TSQLHandle); override;
    procedure RollBackRetaining(Trans: TSQLHandle); override;
    function StrToStatementType(S: string): TStatementType; override;
    procedure PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
      AParams: TParams); override;
    procedure UnPrepareStatement(Cursor: TSQLCursor); override;
    procedure FreeFldBuffers(Cursor: TSQLCursor); override;
    procedure Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams); override;
    function RowsAffected(Cursor: TSQLCursor): TRowsCount; override;
    procedure AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs); override;
    function Fetch(Cursor: TSQLCursor): Boolean; override;
    function LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
      Boolean; override;
    procedure LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField; Cursor: TSQLCursor;
      ATransaction: TSQLTransaction); override;
    procedure UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string); override;
    function GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string): string;
      override;
    function GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string; override;
  public
    constructor Create(AOwner: TComponent); override;
    function GetConnectionInfo(InfoType: TConnInfoType): string; override;
  published
    property DatabaseName;
    property KeepConnection;
    property LoginPrompt;
    property Params;
    property OnLogin;
    property Port stored False;
    { How many rows the library asks the server for at once }
    property PrefetchRowCount: Integer read FPrefetchRowCount write FPrefetchRowCount default 100;
  end;

  TOracleConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

{ The client library; how many use it }
function InitialiseOCI(const LibraryName: string = ''): Integer;
procedure ReleaseOCI;

implementation

uses
  SQLValues, FmtBCD, DBConst;

const
  OCI_SUCCESS = 0;
  OCI_SUCCESS_WITH_INFO = 1;
  OCI_NO_DATA = 100;
  OCI_NEED_DATA = 99;
  OCI_ERROR = -1;
  OCI_INVALID_HANDLE = -2;

  OCI_THREADED = 1;
  OCI_OBJECT = 2;
  OCI_NTV_SYNTAX = 1;
  OCI_FETCH_NEXT = 2;
  OCI_ONE_PIECE = 0;
  UTF8 = 873;

  OCI_HTYPE_ENV = 1;
  OCI_HTYPE_ERROR = 2;
  OCI_HTYPE_SVCCTX = 3;
  OCI_HTYPE_STMT = 4;
  OCI_HTYPE_DEFINE = 6;
  OCI_DTYPE_LOB = 50;
  OCI_DTYPE_PARAM = 53;
  OCI_DTYPE_TIMESTAMP = 68;

  OCI_ATTR_DATA_SIZE = 1;
  OCI_ATTR_DATA_TYPE = 2;
  OCI_ATTR_NAME = 4;
  OCI_ATTR_PRECISION = 5;
  OCI_ATTR_SCALE = 6;
  OCI_ATTR_IS_NULL = 7;
  OCI_ATTR_ROW_COUNT = 9;
  OCI_ATTR_PREFETCH_ROWS = 11;
  OCI_ATTR_PARAM_COUNT = 18;
  OCI_ATTR_STMT_TYPE = 24;
  OCI_ATTR_CHARSET_FORM = 32;
  OCI_ATTR_CHAR_SIZE = 286;
  OCI_STMT_SELECT = 1;

  SQLT_CHR = 1;
  SQLT_NUM = 2;
  SQLT_INT = 3;
  SQLT_FLT = 4;
  SQLT_STR = 5;
  SQLT_LNG = 8;
  SQLT_DAT = 12;
  SQLT_BIN = 23;
  SQLT_LBI = 24;
  SQLT_AFC = 96;
  SQLT_IBFLOAT = 100;
  SQLT_IBDOUBLE = 101;
  SQLT_RDD = 104;
  SQLT_CLOB = 112;
  SQLT_BLOB = 113;
  SQLT_BFILE = 114;
  SQLT_ODT = 156;
  SQLT_TIMESTAMP = 180;
  SQLT_TIMESTAMP_TZ = 181;
  SQLT_INTERVAL_YM = 182;
  SQLT_INTERVAL_DS = 183;
  SQLT_TIMESTAMP_X = 187;
  SQLT_TIMESTAMP_LTZ = 231;
  SQLT_BOL = 252;

  { more bytes than this go as a LONG, which a CLOB or a BLOB takes as well }
  LongestChars = 4000;
  LongestRaw = 2000;
  LongestResult = 32767;
  { what there is room for of a LONG }
  LongRoom = 1048576;
  TextRoom = 200;

type
  TOraDate = record
    Year: SmallInt;
    Month, Day, Hour, Minute, Second: Byte;
  end;
  POraDate = ^TOraDate;

  TEnvCreate = function(Env: PPointer; Mode: cuint; Ctx, AllocProc, ReallocProc, FreeProc: Pointer;
    Extra: PtrUInt; User: PPointer; CharSet, NCharSet: Word): cint; cdecl;
  TAlloc = function(Parent: Pointer; H: PPointer; Kind: cuint; Extra: PtrUInt; User: PPointer): cint; cdecl;
  TFree = function(H: Pointer; Kind: cuint): cint; cdecl;
  TErrorGet = function(H: Pointer; Nr: cuint; State: PChar; Code: pcint; Buf: PChar; Size, Kind: cuint): cint;
    cdecl;
  TLogon = function(Env, Err: Pointer; Service: PPointer; User: PChar; UserLen: cuint; Password: PChar;
    PasswordLen: cuint; Name: PChar; NameLen: cuint): cint; cdecl;
  TOnService = function(Service, Err: Pointer): cint; cdecl;
  TTrans = function(Service, Err: Pointer; Flags: cuint): cint; cdecl;
  TPrepare = function(Stmt, Err: Pointer; S: PChar; Len, Language, Mode: cuint): cint; cdecl;
  TExecute = function(Service, Stmt, Err: Pointer; Count, Start: cuint; SnapIn, SnapOut: Pointer; Mode: cuint):
    cint; cdecl;
  TFetch = function(Stmt, Err: Pointer; Rows: cuint; Orientation: Word; Mode: cuint): cint; cdecl;
  TAttrGet = function(H: Pointer; Kind: cuint; Value: Pointer; Size: pcuint; Attr: cuint; Err: Pointer): cint;
    cdecl;
  TAttrSet = function(H: Pointer; Kind: cuint; Value: Pointer; Size, Attr: cuint; Err: Pointer): cint; cdecl;
  TParamGet = function(H: Pointer; Kind: cuint; Err: Pointer; P: PPointer; Pos: cuint): cint; cdecl;
  TDefine = function(Stmt: Pointer; Def: PPointer; Err: Pointer; Pos: cuint; Value: Pointer; Size: cint;
    Kind: Word; Ind, Len, Code: Pointer; Mode: cuint): cint; cdecl;
  TBind = function(Stmt: Pointer; Bind: PPointer; Err: Pointer; Name: PChar; NameLen: cint; Value: Pointer;
    Size: cint; Kind: Word; Ind, Len, Code: Pointer; MaxLen: cuint; CurLen: Pointer; Mode: cuint): cint; cdecl;
  TLobLength = function(Service, Err, Lob: Pointer; Len: pcuint): cint; cdecl;
  TLobRead = function(Service, Err, Lob: Pointer; Amount: pcuint; Offset: cuint; Buf: Pointer; Size: cuint;
    Ctx, Proc: Pointer; CharSet: Word; Form: Byte): cint; cdecl;
  TLobFile = function(Service, Err, Lob: Pointer; Mode: Byte): cint; cdecl;
  TLobFileClose = function(Service, Err, Lob: Pointer): cint; cdecl;
  TMakeTime = function(Env, Err, Time: Pointer; Year: SmallInt; Month, Day, Hour, Minute, Second: Byte;
    Nanoseconds: cuint; Zone: PChar; ZoneLen: PtrUInt): cint; cdecl;
  TServerVersion = function(H, Err: Pointer; Buf: PChar; Size: cuint; Kind: Byte): cint; cdecl;
  TClientVersion = procedure(Major, Minor, Update, Patch, Port: pcint); cdecl;

  TOCILibrary = class(TClientLibrary)
    EnvCreate: TEnvCreate;
    HandleAlloc, DescriptorAlloc: TAlloc;
    HandleFree, DescriptorFree: TFree;
    ErrorGet: TErrorGet;
    Logon: TLogon;
    Logoff: TOnService;
    Commit, Rollback: TTrans;
    Prepare: TPrepare;
    Execute: TExecute;
    Fetch: TFetch;
    AttrGet: TAttrGet;
    AttrSet: TAttrSet;
    ParamGet: TParamGet;
    Define: TDefine;
    Bind: TBind;
    LobLength: TLobLength;
    LobRead: TLobRead;
    FileOpen: TLobFile;
    FileClose: TLobFileClose;
    MakeTime: TMakeTime;
    ServerVersion: TServerVersion;
    ClientVersion: TClientVersion;
    procedure Loaded(Sender: TObject);
  end;

  { a column, or a parameter: where its value is }
  TPlace = class
    Name: string;
    { as the server has it }
    Kind, Size, Chars, Precision, Scale: Integer;
    NotNull: Boolean;
    { as it is got or given }
    As_: Integer;
    Room: TBytes;
    { a LOB's locator, or a timestamp }
    Descriptor: Pointer;
    DescriptorKind: Integer;
    Form: Byte;
    Null: SmallInt;
    Len: Word;
    Handle: Pointer;
    destructor Destroy; override;
  end;

  TOracleCursor = class(TSQLCursor)
    Stmt: Pointer;
    Binding: TParamBinding;
    { which parameter each bound one is, from 0 }
    Names: array of Integer;
    Columns, Bound: array of TPlace;
  end;

var
  OCI: TOCILibrary;

procedure TOCILibrary.Loaded(Sender: TObject);
begin
  EnvCreate := Find('OCIEnvNlsCreate');
  HandleAlloc := Find('OCIHandleAlloc');
  DescriptorAlloc := Find('OCIDescriptorAlloc');
  HandleFree := Find('OCIHandleFree');
  DescriptorFree := Find('OCIDescriptorFree');
  ErrorGet := Find('OCIErrorGet');
  Logon := Find('OCILogon');
  Logoff := Find('OCILogoff');
  Commit := Find('OCITransCommit');
  Rollback := Find('OCITransRollback');
  Prepare := Find('OCIStmtPrepare');
  Execute := Find('OCIStmtExecute');
  Fetch := Find('OCIStmtFetch');
  AttrGet := Find('OCIAttrGet');
  AttrSet := Find('OCIAttrSet');
  ParamGet := Find('OCIParamGet');
  Define := Find('OCIDefineByPos');
  Bind := Find('OCIBindByName');
  LobLength := Find('OCILobGetLength');
  LobRead := Find('OCILobRead');
  FileOpen := Find('OCILobFileOpen');
  FileClose := Find('OCILobFileClose');
  MakeTime := Find('OCIDateTimeConstruct');
  ServerVersion := Find('OCIServerVersion');
  ClientVersion := Find('OCIClientVersion', False);
end;

function InitialiseOCI(const LibraryName: string): Integer;
begin
  Result := OCI.Load(LibraryName);
end;

procedure ReleaseOCI;
begin
  OCI.Release;
end;

destructor TPlace.Destroy;
begin
  if Descriptor <> nil then
    OCI.DescriptorFree(Descriptor, DescriptorKind);
  inherited Destroy;
end;

{ --- the connection --- }

constructor TOracleConnection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnOptions := [sqSupportParams, sqSupportEmptyDatabaseName, sqEscapeRepeat, sqSequences];
  FieldNameQuoteChars := DoubleQuotes;
  FPrefetchRowCount := 100;
end;

{ Raises the library's error }
procedure TOracleConnection.Check(Code: cint);
var
  Number: cint;
  Buf: array[0..3071] of Char;
begin
  if (Code = OCI_SUCCESS) or (Code = OCI_SUCCESS_WITH_INFO) then
    Exit;
  Number := 0;
  Buf[0] := #0;
  if Code = OCI_ERROR then
    OCI.ErrorGet(FError, 1, nil, @Number, @Buf[0], SizeOf(Buf), OCI_HTYPE_ERROR);
  raise EOraDatabaseError.CreateFmt('ORA-%.5d: %s', [Number, Trim(StrPas(@Buf[0]))], Self, Number, '');
end;

procedure TOracleConnection.DoInternalConnect;
var
  Name: string;
begin
  inherited DoInternalConnect;
  InitialiseOCI;
  try
    if OCI.EnvCreate(@FEnv, OCI_THREADED or OCI_OBJECT, nil, nil, nil, nil, 0, nil, UTF8, UTF8) <> OCI_SUCCESS
      then
      DatabaseError('OCIEnvNlsCreate failed', Self);
    Check(OCI.HandleAlloc(FEnv, @FError, OCI_HTYPE_ERROR, 0, nil));
    Name := DatabaseName;
    if HostName <> '' then
    begin
      Name := '//' + HostName;
      if Port <> 0 then
        Name := Name + ':' + IntToStr(Port);
      Name := Name + '/' + DatabaseName;
    end;
    Check(OCI.Logon(FEnv, FError, @FService, PChar(UserName), Length(UserName), PChar(Password),
      Length(Password), PChar(Name), Length(Name)));
    { as TextToField reads them }
    Run('ALTER SESSION SET NLS_NUMERIC_CHARACTERS=''.,'' NLS_DATE_FORMAT=''YYYY-MM-DD HH24:MI:SS'' ' +
      'NLS_TIMESTAMP_FORMAT=''YYYY-MM-DD HH24:MI:SS.FF3'' ' +
      'NLS_TIMESTAMP_TZ_FORMAT=''YYYY-MM-DD HH24:MI:SS.FF3 TZR''');
  except
    if FService <> nil then
      OCI.Logoff(FService, FError);
    if FEnv <> nil then
      { and what was made from it }
      OCI.HandleFree(FEnv, OCI_HTYPE_ENV);
    FService := nil;
    FError := nil;
    FEnv := nil;
    ReleaseOCI;
    raise;
  end;
end;

procedure TOracleConnection.DoInternalDisconnect;
begin
  inherited DoInternalDisconnect;
  if FService = nil then
    Exit;
  OCI.Logoff(FService, FError);
  OCI.HandleFree(FEnv, OCI_HTYPE_ENV);
  FService := nil;
  FError := nil;
  FEnv := nil;
  ReleaseOCI;
end;

function TOracleConnection.GetHandle: Pointer;
begin
  Result := FService;
end;

function TOracleConnection.GetConnectionCharSet: string;
begin
  Result := 'utf8';
end;

function TOracleConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
var
  Buf: array[0..1023] of Char;
  V: array[0..4] of cint;
  S: string;
  P: Integer;
begin
  Result := '';
  case InfoType of
    citServerType: Result := 'Oracle';
    citServerVersion, citServerVersionString:
      if Connected then
      begin
        Check(OCI.ServerVersion(FService, FError, @Buf[0], SizeOf(Buf), OCI_HTYPE_SVCCTX));
        Result := StrPas(@Buf[0]);
        if InfoType = citServerVersionString then
          Exit;
        { 'Oracle Database 21c ... Release 21.0.0.0.0 - Production' }
        P := Pos('Release ', Result);
        S := Copy(Result, P + 8, 20);
        Result := Format('%.2d0000', [StrToIntDef(Copy(S, 1, Pos('.', S) - 1), 0)]);
      end;
    citClientVersion:
      begin
        InitialiseOCI;
        try
          if Assigned(OCI.ClientVersion) then
          begin
            OCI.ClientVersion(@V[0], @V[1], @V[2], @V[3], @V[4]);
            Result := Format('%.2d%.2d%.2d', [V[0], V[1], V[2]]);
          end;
        finally
          ReleaseOCI;
        end;
      end;
    citClientName: Result := TOracleConnectionDef.LoadedLibraryName;
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

{ A statement of this unit's, without parameters or rows }
procedure TOracleConnection.Run(const ASQL: string);
var
  Stmt: Pointer;
begin
  Check(OCI.HandleAlloc(FEnv, @Stmt, OCI_HTYPE_STMT, 0, nil));
  try
    Check(OCI.Prepare(Stmt, FError, PChar(ASQL), Length(ASQL), OCI_NTV_SYNTAX, 0));
    Check(OCI.Execute(FService, Stmt, FError, 1, 0, nil, nil, 0));
  finally
    OCI.HandleFree(Stmt, OCI_HTYPE_STMT);
  end;
end;

{ --- transactions: one that begins by itself with the first change --- }

function TOracleConnection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TSQLHandle.Create;
end;

function TOracleConnection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
end;

{ AParams: 'read only', 'isolation level serializable' }
function TOracleConnection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  AParams := Trim(StringReplace(AParams, '"', '', [rfReplaceAll]));
  if AParams <> '' then
    Run('SET TRANSACTION ' + AParams);
  Result := True;
end;

function TOracleConnection.Commit(Trans: TSQLHandle): Boolean;
var
  Code: cint;
begin
  Code := OCI.Commit(FService, FError, 0);
  if not ForcedClose then
    Check(Code);
  Result := True;
end;

function TOracleConnection.RollBack(Trans: TSQLHandle): Boolean;
var
  Code: cint;
begin
  Code := OCI.Rollback(FService, FError, 0);
  if not ForcedClose then
    Check(Code);
  Result := True;
end;

procedure TOracleConnection.CommitRetaining(Trans: TSQLHandle);
begin
  Commit(Trans);
end;

procedure TOracleConnection.RollBackRetaining(Trans: TSQLHandle);
begin
  RollBack(Trans);
end;

{ --- statements --- }

function TOracleConnection.StrToStatementType(S: string): TStatementType;
begin
  S := LowerCase(S);
  if S = 'with' then
    Result := stSelect
  else if (S = 'begin') or (S = 'declare') or (S = 'call') then
    Result := stExecProcedure
  else
    Result := inherited StrToStatementType(S);
end;

function TOracleConnection.AllocateCursorHandle: TSQLCursor;
begin
  Result := TOracleCursor.Create;
end;

procedure TOracleConnection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  Drop(Cursor);
  FreeAndNil(Cursor);
end;

procedure TOracleConnection.Drop(Cursor: TSQLCursor);
var
  C: TOracleCursor;
  I: Integer;
begin
  C := TOracleCursor(Cursor);
  if C = nil then
    Exit;
  for I := 0 to High(C.Columns) do
    C.Columns[I].Free;
  C.Columns := nil;
  for I := 0 to High(C.Bound) do
    C.Bound[I].Free;
  C.Bound := nil;
  if C.Stmt <> nil then
    OCI.HandleFree(C.Stmt, OCI_HTYPE_STMT);
  C.Stmt := nil;
end;

procedure TOracleConnection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
  AParams: TParams);
var
  C: TOracleCursor;
  Mark: string;
  Names: array of string;
  I: Integer;
  Kind: Word;
begin
  C := TOracleCursor(Cursor);
  Drop(C);
  C.Binding := nil;
  if (AParams <> nil) and (AParams.Count > 0) then
  begin
    { each parameter as :P1, :P2 ..., also where it is there twice }
    Buf := AParams.ParseSQL(Buf, False, False, True, psSimulated, C.Binding, Mark);
    SetLength(Names, AParams.Count);
    for I := 0 to AParams.Count - 1 do
      Names[I] := ':P' + IntToStr(I + 1);
    Buf := WithValues(Buf, Mark, Names);
  end;
  { PL/SQL doesn't like #13 }
  Buf := StringReplace(Buf, #13#10, #10, [rfReplaceAll]);
  Check(OCI.HandleAlloc(FEnv, @C.Stmt, OCI_HTYPE_STMT, 0, nil));
  try
    Check(OCI.Prepare(C.Stmt, FError, PChar(Buf), Length(Buf), OCI_NTV_SYNTAX, 0));
    Kind := 0;
    Check(OCI.AttrGet(C.Stmt, OCI_HTYPE_STMT, @Kind, nil, OCI_ATTR_STMT_TYPE, FError));
  except
    Drop(C);
    raise;
  end;
  C.FSelectable := Kind = OCI_STMT_SELECT;
  C.FPrepared := True;
end;

procedure TOracleConnection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  Drop(Cursor);
  Cursor.FPrepared := False;
end;

procedure TOracleConnection.FreeFldBuffers(Cursor: TSQLCursor);
var
  C: TOracleCursor;
begin
  C := TOracleCursor(Cursor);
  if (C <> nil) and (C.Stmt <> nil) and C.FSelectable and (Length(C.Columns) > 0) then
    { no rows: that closes it }
    OCI.Fetch(C.Stmt, FError, 0, OCI_FETCH_NEXT, 0);
  inherited FreeFldBuffers(Cursor);
end;

{ '0 23:59:58.125', for an INTERVAL DAY TO SECOND }
function TimeToInterval(V: TDateTime): string;
begin
  Result := IntToStr(Abs(Trunc(V))) + ' ' + TimeToText(Abs(Frac(V)));
  if V < 0 then
    Result := '-' + Result;
end;

procedure TOracleConnection.BindParam(Cursor: TSQLCursor; Index: Integer; P: TParam);
var
  C: TOracleCursor;
  B: TPlace;
  S: RawByteString;
  Name: string;
  D: POraDate;
  Y, M, Day, H, N, Sec, MS: Word;
  Value: Pointer;
  Out_: Boolean;
  Size: Integer;
begin
  C := TOracleCursor(Cursor);
  B := TPlace.Create;
  C.Bound[Index] := B;
  Out_ := P.ParamType in [ptOutput, ptInputOutput, ptResult];
  S := '';
  B.As_ := SQLT_CHR;
  B.Null := -Ord(P.IsNull);
  if not P.IsNull then
    case P.DataType of
      ftBoolean: S := IntToStr(Ord(P.AsBoolean));
      ftTime: S := TimeToInterval(P.AsDateTime);
      ftInteger, ftSmallint, ftWord, ftAutoInc:
        if not Out_ then
        begin
          B.As_ := SQLT_INT;
          SetLength(B.Room, 4);
          PInteger(@B.Room[0])^ := P.AsInteger;
        end
        else
          S := IntToStr(P.AsInteger);
      ftFloat:
        if not Out_ then
        begin
          B.As_ := SQLT_FLT;
          SetLength(B.Room, 8);
          PDouble(@B.Room[0])^ := P.AsFloat;
        end
        else
          S := FloatToText(P.AsFloat);
      ftDate, ftDateTime, ftTimeStamp:
        begin
          DecodeDate(P.AsDateTime, Y, M, Day);
          DecodeTime(P.AsDateTime, H, N, Sec, MS);
          if Out_ then
            S := DateTimeToText(P.AsDateTime)
          else if MS = 0 then
          begin
            B.As_ := SQLT_ODT;
            SetLength(B.Room, SizeOf(TOraDate));
            D := POraDate(@B.Room[0]);
            D^.Year := Y;
            D^.Month := M;
            D^.Day := Day;
            D^.Hour := H;
            D^.Minute := N;
            D^.Second := Sec;
          end
          else
          begin
            B.As_ := SQLT_TIMESTAMP_X;
            B.DescriptorKind := OCI_DTYPE_TIMESTAMP;
            Check(OCI.DescriptorAlloc(FEnv, @B.Descriptor, OCI_DTYPE_TIMESTAMP, 0, nil));
            Check(OCI.MakeTime(FEnv, FError, B.Descriptor, Y, M, Day, H, N, Sec, MS * 1000000, nil, 0));
          end;
        end;
      ftBlob, ftBytes, ftVarBytes, ftGraphic:
        begin
          S := P.AsString;
          B.As_ := SQLT_BIN;
          if Length(S) > LongestRaw then
            B.As_ := SQLT_LBI;
        end;
    else
      S := ParamToText(P);
      if (Length(S) > LongestChars) and not Out_ then
        B.As_ := SQLT_LNG;
    end;
  if B.As_ in [SQLT_CHR, SQLT_LNG, SQLT_BIN, SQLT_LBI] then
  begin
    Size := Length(S);
    if Out_ then
    begin
      Size := LongestResult;
      { the length that comes back is 16 bits }
      if Length(S) > Size then
        SetLength(S, Size);
    end;
    SetLength(B.Room, Size + 1);
    if S <> '' then
      Move(S[1], B.Room[0], Length(S));
    B.Len := Length(S);
  end
  else
    Size := Length(B.Room);
  Value := @B.Room[0];
  if B.Descriptor <> nil then
  begin
    Value := @B.Descriptor;
    Size := SizeOf(Pointer);
  end;
  Name := ':P' + IntToStr(C.Names[Index] + 1);
  if Out_ then
    Check(OCI.Bind(C.Stmt, @B.Handle, FError, PChar(Name), Length(Name), Value, Size, B.As_, @B.Null, @B.Len,
      nil, 0, nil, 0))
  else
    Check(OCI.Bind(C.Stmt, @B.Handle, FError, PChar(Name), Length(Name), Value, Size, B.As_, @B.Null, nil,
      nil, 0, nil, 0));
end;

{ What a PL/SQL block put into its parameters }
procedure TOracleConnection.TakeResults(Cursor: TSQLCursor; AParams: TParams);
var
  C: TOracleCursor;
  B: TPlace;
  P: TParam;
  I, Code: Integer;
  S: string;
  V: Double;
  F: TFormatSettings;
  T: TFieldType;
begin
  C := TOracleCursor(Cursor);
  for I := 0 to High(C.Bound) do
  begin
    P := AParams[C.Names[I]];
    if not (P.ParamType in [ptOutput, ptInputOutput, ptResult]) then
      Continue;
    B := C.Bound[I];
    T := P.DataType;
    if B.Null < 0 then
    begin
      P.Clear;
      P.DataType := T;
      Continue;
    end;
    SetString(S, PChar(@B.Room[0]), B.Len);
    case T of
      ftInteger, ftSmallint, ftWord, ftAutoInc, ftLargeint, ftBoolean, ftFloat, ftCurrency, ftBCD:
        begin
          Val(S, V, Code);
          case T of
            ftLargeint: P.AsLargeInt := StrToInt64Def(S, Trunc(V));
            ftBoolean: P.AsBoolean := V <> 0;
            ftFloat: P.AsFloat := V;
            ftCurrency: P.AsCurrency := V;
            ftBCD: P.AsBCD := V;
          else
            P.AsInteger := Trunc(V);
          end;
        end;
      ftFMTBcd:
        begin
          F := FormatSettings;
          F.DecimalSeparator := '.';
          P.AsFMTBCD := StrToBCD(S, F);
        end;
      ftDate: P.AsDate := TextToDate(S);
      ftDateTime, ftTimeStamp: P.AsDateTime := TextToDateTime(S);
      ftTime: P.AsTime := TextToTime(Copy(S, Pos(' ', S) + 1, MaxInt));
      ftBlob, ftBytes, ftVarBytes: P.AsBlob := BytesOf(S);
    else
      P.AsString := S;
    end;
    P.DataType := T;
  end;
end;

procedure TOracleConnection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
var
  C: TOracleCursor;
  I, K, N: Integer;
  Known: Boolean;
  Count, Rows: cuint;
begin
  C := TOracleCursor(Cursor);
  for I := 0 to High(C.Bound) do
    C.Bound[I].Free;
  C.Bound := nil;
  C.Names := nil;
  for I := 0 to High(C.Binding) do
  begin
    Known := False;
    for K := 0 to High(C.Names) do
      if C.Names[K] = C.Binding[I] then
        Known := True;
    if Known then
      Continue;
    N := Length(C.Names);
    SetLength(C.Names, N + 1);
    SetLength(C.Bound, N + 1);
    C.Names[N] := C.Binding[I];
    BindParam(C, N, AParams[C.Binding[I]]);
  end;
  LogParams(AParams);
  Count := 1;
  if C.FSelectable then
  begin
    Count := 0;
    Rows := FPrefetchRowCount;
    Check(OCI.AttrSet(C.Stmt, OCI_HTYPE_STMT, @Rows, 0, OCI_ATTR_PREFETCH_ROWS, FError));
  end;
  Check(OCI.Execute(FService, C.Stmt, FError, Count, 0, nil, nil, 0));
  if not C.FSelectable then
    TakeResults(C, AParams)
  else if Length(C.Columns) = 0 then
    DefineColumns(C);
end;

function TOracleConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
var
  N: cuint;
begin
  Result := -1;
  if (Cursor = nil) or (TOracleCursor(Cursor).Stmt = nil) then
    Exit;
  N := 0;
  Check(OCI.AttrGet(TOracleCursor(Cursor).Stmt, OCI_HTYPE_STMT, @N, nil, OCI_ATTR_ROW_COUNT, FError));
  Result := N;
end;

{ --- the fields --- }

{ Asks what the columns are and says where their values go }
procedure TOracleConnection.DefineColumns(Cursor: TSQLCursor);
var
  C: TOracleCursor;
  Count, L: cuint;
  I, Size: Integer;
  P, Value: Pointer;
  B: TPlace;
  Kind, W: Word;
  Precision: SmallInt;
  Scale: ShortInt;
  Flag: Byte;
  Name: PChar;

  procedure Get(Into: Pointer; Attr: Integer; Len: pcuint = nil);
  begin
    Check(OCI.AttrGet(P, OCI_DTYPE_PARAM, Into, Len, Attr, FError));
  end;

begin
  C := TOracleCursor(Cursor);
  Count := 0;
  Check(OCI.AttrGet(C.Stmt, OCI_HTYPE_STMT, @Count, nil, OCI_ATTR_PARAM_COUNT, FError));
  SetLength(C.Columns, Count);
  for I := 0 to Integer(Count) - 1 do
  begin
    B := TPlace.Create;
    C.Columns[I] := B;
    Check(OCI.ParamGet(C.Stmt, OCI_HTYPE_STMT, FError, @P, I + 1));
    Kind := 0;
    Get(@Kind, OCI_ATTR_DATA_TYPE);
    B.Kind := Kind;
    W := 0;
    Get(@W, OCI_ATTR_DATA_SIZE);
    B.Size := W;
    Name := nil;
    L := 0;
    Get(@Name, OCI_ATTR_NAME, @L);
    SetString(B.Name, Name, L);
    Flag := 1;
    Get(@Flag, OCI_ATTR_IS_NULL);
    B.NotNull := Flag = 0;
    case Kind of
      SQLT_NUM:
        begin
          Precision := 0;
          Scale := 0;
          Get(@Precision, OCI_ATTR_PRECISION);
          Get(@Scale, OCI_ATTR_SCALE);
          B.Precision := Precision;
          B.Scale := Scale;
        end;
      SQLT_CHR, SQLT_AFC:
        begin
          Get(@W, OCI_ATTR_CHAR_SIZE);
          B.Chars := W;
          if B.Chars = 0 then
            B.Chars := B.Size;
          Get(@B.Form, OCI_ATTR_CHARSET_FORM);
        end;
      SQLT_CLOB: Get(@B.Form, OCI_ATTR_CHARSET_FORM);
    end;
    { how it comes: most as a text }
    B.As_ := SQLT_CHR;
    Size := TextRoom;
    case Kind of
      SQLT_CHR, SQLT_AFC: Size := B.Chars * 4;
      SQLT_NUM:
        if (B.Scale = -127) and (B.Precision <> 0) then
          B.As_ := SQLT_FLT;
      SQLT_IBFLOAT, SQLT_IBDOUBLE: B.As_ := SQLT_FLT;
      SQLT_BIN:
        begin
          B.As_ := SQLT_BIN;
          Size := B.Size;
        end;
      SQLT_LNG, SQLT_LBI:
        begin
          B.As_ := Kind;
          Size := LongRoom;
        end;
      SQLT_CLOB, SQLT_BLOB, SQLT_BFILE:
        begin
          B.As_ := Kind;
          B.DescriptorKind := OCI_DTYPE_LOB;
          if Kind = SQLT_BFILE then
            Inc(B.DescriptorKind, 6); { OCI_DTYPE_FILE }
          Check(OCI.DescriptorAlloc(FEnv, @B.Descriptor, B.DescriptorKind, 0, nil));
          Size := 0;
        end;
    end;
    if B.As_ = SQLT_FLT then
      Size := 8;
    SetLength(B.Room, Size + 1);
    Value := @B.Room[0];
    if B.Descriptor <> nil then
    begin
      Value := @B.Descriptor;
      Size := SizeOf(Pointer);
    end;
    { (a LONG's length doesn't fit 16 bits: see LoadBlobIntoBuffer) }
    if B.As_ in [SQLT_LNG, SQLT_LBI] then
      Check(OCI.Define(C.Stmt, @B.Handle, FError, I + 1, Value, Size, SQLT_STR, @B.Null, nil, nil, 0))
    else
      Check(OCI.Define(C.Stmt, @B.Handle, FError, I + 1, Value, Size, B.As_, @B.Null, @B.Len, nil, 0));
    if B.Form = 2 then
      Check(OCI.AttrSet(B.Handle, OCI_HTYPE_DEFINE, @B.Form, 0, OCI_ATTR_CHARSET_FORM, FError));
    OCI.DescriptorFree(P, OCI_DTYPE_PARAM);
  end;
end;

procedure TOracleConnection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  C: TOracleCursor;
  B: TPlace;
  I, Size: Integer;
  T: TFieldType;
begin
  C := TOracleCursor(Cursor);
  for I := 0 to High(C.Columns) do
  begin
    B := C.Columns[I];
    Size := 0;
    case B.Kind of
      SQLT_CHR, SQLT_AFC:
        begin
          T := ftString;
          if B.Kind = SQLT_AFC then
            T := ftFixedChar;
          Size := B.Chars;
        end;
      SQLT_NUM:
        if B.As_ = SQLT_FLT then
          T := ftFloat
        else if (B.Precision = 0) or (B.Scale < 0) then
        begin
          { NUMBER alone can be any }
          T := ftFMTBcd;
          Size := 20;
        end
        else if B.Scale > 0 then
        begin
          T := ftFMTBcd;
          Size := B.Scale;
          if (Size < 5) and (B.Precision - Size < 15) then
            T := ftBCD;
        end
        else if B.Precision < 5 then
          T := ftSmallint
        else if B.Precision < 10 then
          T := ftInteger
        else if B.Precision < 19 then
          T := ftLargeint
        else
          T := ftFMTBcd;
      SQLT_IBFLOAT, SQLT_IBDOUBLE: T := ftFloat;
      SQLT_DAT, SQLT_TIMESTAMP, SQLT_TIMESTAMP_TZ, SQLT_TIMESTAMP_LTZ: T := ftDateTime;
      SQLT_INTERVAL_DS: T := ftTime;
      SQLT_BIN:
        begin
          T := ftVarBytes;
          Size := B.Size;
        end;
      SQLT_LNG, SQLT_CLOB: T := ftMemo;
      SQLT_LBI, SQLT_BLOB, SQLT_BFILE: T := ftBlob;
      SQLT_BOL: T := ftBoolean;
    else
      T := ftString;
      Size := TextRoom;
    end;
    AddColumn(FieldDefs, B.Name, T, Size, B.Precision, B.NotNull);
  end;
end;

function TOracleConnection.Fetch(Cursor: TSQLCursor): Boolean;
var
  Code: cint;
begin
  Code := OCI.Fetch(TOracleCursor(Cursor).Stmt, FError, 1, OCI_FETCH_NEXT, 0);
  Result := Code <> OCI_NO_DATA;
  if Result then
    Check(Code);
end;

function TOracleConnection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  B: TPlace;
  P: PChar;
  L: Integer;
  S: string;
  D: TDateTime;
begin
  B := TOracleCursor(Cursor).Columns[FieldDef.FieldNo - 1];
  CreateBlob := False;
  Result := B.Null <> -1;
  if not Result then
    Exit;
  P := PChar(@B.Room[0]);
  L := B.Len;
  if B.As_ = SQLT_FLT then
  begin
    PDouble(Buffer)^ := PDouble(P)^;
    Exit;
  end;
  if B.Kind = SQLT_INTERVAL_DS then
  begin
    { '+00 10:11:12.123456' }
    SetString(S, P, L);
    D := Abs(StrToIntDef(Copy(S, 1, Pos(' ', S) - 1), 0)) + TextToTime(Copy(S, Pos(' ', S) + 1, MaxInt));
    if S[1] = '-' then
      D := -D;
    PDateTime(Buffer)^ := D;
    Exit;
  end;
  if FieldDef.DataType = ftFixedChar then
    while (L > 0) and (P[L - 1] = ' ') do
      Dec(L);
  if B.Kind = SQLT_NUM then
  begin
    { '.5', '-.5' }
    SetString(S, P, L);
    if Copy(S, 1, 1) = '.' then
      S := '0' + S
    else if Copy(S, 1, 2) = '-.' then
      S := '-0' + Copy(S, 2, MaxInt);
    Exit(TextToField(PChar(S), Length(S), FieldDef, Buffer, CreateBlob));
  end;
  Result := TextToField(P, L, FieldDef, Buffer, CreateBlob);
end;

procedure TOracleConnection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField;
  Cursor: TSQLCursor; ATransaction: TSQLTransaction);
const
  Piece = 65536;
var
  B: TPlace;
  Len, Amount: cuint;
  Code: cint;
  Buf: TBytes;
  Size, I: Integer;
  S: RawByteString;
  P: PChar;
begin
  B := TOracleCursor(Cursor).Columns[FieldDef.FieldNo - 1];
  P := PChar(@B.Room[0]);
  if B.Descriptor = nil then
  begin
    if B.Kind = SQLT_LBI then
    begin
      { a LONG RAW comes in hexadecimal }
      SetLength(S, StrLen(P) div 2);
      for I := 1 to Length(S) do
        S[I] := Chr(StrToInt('$' + P[I * 2 - 2] + P[I * 2 - 1]));
      BytesToBlob(PChar(S), Length(S), ABlobBuf);
    end
    else if B.Kind = SQLT_LNG then
      BytesToBlob(P, StrLen(P), ABlobBuf)
    else
      BytesToBlob(P, B.Len, ABlobBuf);
    Exit;
  end;
  if B.Kind = SQLT_BFILE then
    Check(OCI.FileOpen(FService, FError, B.Descriptor, 1));
  { in characters, of a CLOB }
  Len := 0;
  Check(OCI.LobLength(FService, FError, B.Descriptor, @Len));
  Size := 0;
  SetLength(Buf, Piece);
  if Len > 0 then
  begin
    { 0: all of it, in pieces }
    Amount := 0;
    repeat
      if Length(Buf) - Size < Piece then
        SetLength(Buf, Length(Buf) * 2);
      Code := OCI.LobRead(FService, FError, B.Descriptor, @Amount, 1, @Buf[Size], Piece, nil, nil, UTF8, B.Form);
      if Code <> OCI_NEED_DATA then
        Check(Code);
      { (bytes, when it comes in pieces) }
      Inc(Size, Amount);
    until Code <> OCI_NEED_DATA;
  end;
  if B.Kind = SQLT_BFILE then
    OCI.FileClose(FService, FError, B.Descriptor);
  BytesToBlob(@Buf[0], Size, ABlobBuf);
end;

{ --- the database about itself --- }

function TOracleConnection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := 'SELECT ' + SequenceName + '.NEXTVAL FROM DUAL';
end;

function TOracleConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
const
  Where = 'SYS_CONTEXT(''USERENV'',''DB_NAME'') AS catalog_name, SYS_CONTEXT(''USERENV'',''CURRENT_SCHEMA'') ' +
    'AS schema_name, ';
begin
  case SchemaType of
    stTables:
      Result := 'SELECT ROWNUM AS recno, ' + Where + 'table_name, 0 AS table_type FROM ' +
        '(SELECT table_name FROM user_tables UNION ALL SELECT view_name FROM user_views ORDER BY 1)';
    stSysTables:
      Result := 'SELECT ROWNUM AS recno, ' + Where + 'table_name, 4 AS table_type FROM ' +
        '(SELECT table_name FROM dictionary ORDER BY table_name)';
    stProcedures:
      Result := 'SELECT ROWNUM AS recno, ' + Where + 'CASE WHEN procedure_name IS NULL THEN object_name ' +
        'ELSE object_name || ''.'' || procedure_name END AS procedure_name, 0 AS procedure_type ' +
        'FROM user_procedures WHERE object_type IN (''PROCEDURE'',''FUNCTION'') OR procedure_name IS NOT NULL';
    stColumns:
      Result := 'SELECT column_id AS recno, ' + Where + 'table_name, column_name, column_id AS column_position, ' +
        '0 AS column_type, data_type AS column_datatype, data_type AS column_typename, 0 AS column_subtype, ' +
        'data_precision AS column_precision, data_scale AS column_scale, data_length AS column_length, ' +
        'CASE nullable WHEN ''Y'' THEN 1 ELSE 0 END AS column_nullable FROM user_tab_columns ' +
        'WHERE table_name=' + QuotedStr(UpperCase(SchemaObjectName)) + ' ORDER BY column_id';
    stSequences:
      Result := 'SELECT ROWNUM AS recno, ' + Where + 'sequence_name FROM user_sequences';
  else
    DatabaseError(SMetadataUnavailable);
  end;
end;

procedure TOracleConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  Q: TCustomSQLQuery;
  D: TIndexDef;
  Name, Owner: string;
  P: Integer;

  function AsStored(const S: string): string;
  begin
    if Copy(S, 1, 1) = '"' then
      Result := QuotedStr(AnsiDequotedStr(S, '"'))
    else
      Result := QuotedStr(UpperCase(S));
  end;

begin
  if Transaction = nil then
    Exit;
  Owner := 'SYS_CONTEXT(''USERENV'',''CURRENT_SCHEMA'')';
  P := Pos('.', TableName);
  if P > 0 then
  begin
    Owner := AsStored(Copy(TableName, 1, P - 1));
    Delete(TableName, 1, P);
  end;
  Q := CreateCustomQuery(nil);
  try
    Q.Database := Self;
    Q.Transaction := Transaction;
    Q.ParseSQL := False;
    Q.UsePrimaryKeyAsKey := False;
    Q.SQL.Text := 'SELECT i.index_name, c.column_name, i.uniqueness, k.constraint_type, c.descend ' +
      'FROM all_indexes i JOIN all_ind_columns c ON c.index_owner=i.owner AND c.index_name=i.index_name ' +
      'LEFT JOIN all_constraints k ON k.owner=i.table_owner AND k.index_name=i.index_name ' +
      'AND k.constraint_type=''P'' WHERE i.table_owner=' + Owner + ' AND i.table_name=' + AsStored(TableName) +
      ' ORDER BY i.index_name, c.column_position';
    Q.Open;
    D := nil;
    while not Q.EOF do
    begin
      Name := Q.Fields[0].AsString;
      if (D <> nil) and (D.Name = Name) then
        D.Fields := D.Fields + ';' + Q.Fields[1].AsString
      else
      begin
        D := IndexDefs.AddIndexDef;
        D.Name := Name;
        D.Fields := Q.Fields[1].AsString;
        if Q.Fields[3].AsString = 'P' then
          D.Options := D.Options + [ixPrimary];
        if Q.Fields[2].AsString = 'UNIQUE' then
          D.Options := D.Options + [ixUnique];
        if Q.Fields[4].AsString = 'DESC' then
          D.Options := D.Options + [ixDescending];
      end;
      Q.Next;
    end;
  finally
    Q.Free;
  end;
end;

{ --- the kind of connection --- }

class function TOracleConnectionDef.TypeName: string;
begin
  Result := 'Oracle';
end;

class function TOracleConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TOracleConnection;
end;

class function TOracleConnectionDef.Description: string;
begin
  Result := 'Connect to an Oracle database directly via the client library';
end;

class function TOracleConnectionDef.DefaultLibraryName: string;
begin
  Result := OCI.DefaultName;
end;

class function TOracleConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := @InitialiseOCI;
end;

class function TOracleConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := @ReleaseOCI;
end;

class function TOracleConnectionDef.LoadedLibraryName: string;
begin
  Result := OCI.LoadedName;
end;

initialization
{$IFDEF WINDOWS}
  OCI := TOCILibrary.Create('Oracle', ['oci.dll'], ['%ORACLE_HOME%\bin', '%ORACLE_HOME%\.']);
{$ELSE}
  OCI := TOCILibrary.Create('Oracle', ['libclntsh.so', 'libclntsh.so.23.1', 'libclntsh.so.21.1',
    'libclntsh.so.19.1', 'libclntsh.so.12.1', 'libclntsh.so.11.1'], []);
{$ENDIF}
  OCI.OnLoad := OCI.Loaded;
  RegisterConnection(TOracleConnectionDef);

finalization
  UnRegisterConnection(TOracleConnectionDef);
  FreeAndNil(OCI);
end.
