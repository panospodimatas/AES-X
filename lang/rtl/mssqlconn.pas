unit MSSQLConn;
{ gxPascal's own: SQLDB's connection to Microsoft SQL Server and to Sybase, by Free Pascal's names.

  The client library is FreeTDS's DB-Library (sybdb.dll or dblib.dll, libsybdb.so), which is loaded when a
  connection opens: it can be beside the program or on the PATH. HostName is the server, 'server:1433' or
  'server\instance'; without a UserName the Windows account is used. Params can have Port, AutoCommit=true,
  TextSize and ApplicationName.

  Statements go to the server with their parameters written into them, and a result is read at once: that
  library has no more than one at a time. Texts are UTF-8. }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, CTypes, DB, BufDataset, SQLDB;

type
  EMSSQLDatabaseError = class(ESQLDatabaseError)
  public
    property DBErrorCode: Integer read ErrorCode;
  end;

  TMSSQLConnection = class(TSQLConnection)
  private
    FLogin, FProc: Pointer;
    FVersion, FVersionString, FServerUser: string;
    function AutoCommit: Boolean;
    procedure Check(Failed: Boolean);
    procedure Send(const ASQL: string; Cursor: TSQLCursor);
    procedure Run(const ASQL: string);
    function Ask(const ASQL: string): TSQLCursor;
    procedure RunDirect(const ASQL: string);
  protected
    function IsSybase: Boolean; virtual;
    procedure DoInternalConnect; override;
    procedure DoInternalDisconnect; override;
    function GetHandle: Pointer; override;
    function GetAsSQLText(Param: TParam): string; overload; override;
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
    function RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean; override;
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
    procedure CreateDB; override;
    procedure DropDB; override;
  published
    property Password;
    property Transaction;
    property UserName;
    property CharSet;
    property HostName;
    property Connected;
    property Role;
    property DatabaseName;
    property KeepConnection;
    property LoginPrompt;
    property Params;
    property OnLogin;
  end;

  TSybaseConnection = class(TMSSQLConnection)
  protected
    function IsSybase: Boolean; override;
  end;

  TMSSQLConnectionDef = class(TConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
    class function DefaultLibraryName: string; override;
    class function LoadFunction: TLibraryLoadFunction; override;
    class function UnLoadFunction: TLibraryUnLoadFunction; override;
    class function LoadedLibraryName: string; override;
  end;

  TSybaseConnectionDef = class(TMSSQLConnectionDef)
    class function TypeName: string; override;
    class function ConnectionClass: TSQLConnectionClass; override;
    class function Description: string; override;
  end;

var
  { '': the names it usually has }
  DBLibLibraryName: string = '';

{ The client library; how many use it }
function InitialiseDBLib(const LibraryName: string = ''): Integer;
procedure ReleaseDBLib;

implementation

uses
  SQLValues, DBConst;

const
  SErrServer = 'Error %d : %s';
  SErrConnect = 'SQL Server connection failed';

  DBVERSION_100 = 2;
  DBVERSION_73 = 7;
  DBVERSION_74 = 8;
  DBSETUSER = 2;
  DBSETPWD = 3;
  DBSETAPP = 5;
  DBSETCHARSET = 10;
  DBSETDBNAME = 14;

  FAIL = 0;
  SUCCEED = 1;
  NO_MORE_ROWS = -2;
  REG_ROW = -1;
  INT_CANCEL = 2;

  SYBIMAGE = 34;
  SYBTEXT = 35;
  SYBUNIQUE = 36;
  SYBVARBINARY = 37;
  SYBINTN = 38;
  SYBVARCHAR = 39;
  SYBMSDATE = 40;
  SYBMSTIME = 41;
  SYBMSDATETIME2 = 42;
  SYBMSDATETIMEOFFSET = 43;
  SYBBINARY = 45;
  SYBCHAR = 47;
  SYBINT1 = 48;
  SYBBIT = 50;
  SYBINT2 = 52;
  SYBINT4 = 56;
  SYBDATETIME4 = 58;
  SYBREAL = 59;
  SYBMONEY = 60;
  SYBDATETIME = 61;
  SYBFLT8 = 62;
  SYBVARIANT = 98;
  SYBNTEXT = 99;
  SYBDECIMAL = 106;
  SYBNUMERIC = 108;
  SYBFLTN = 109;
  SYBMONEYN = 110;
  SYBDATETIMN = 111;
  SYBMONEY4 = 122;
  SYBINT8 = 127;
  SYBMSXML = 241;

  { days from 1899-12-30 to 1900-01-01 }
  Day1900 = 2;

type
  TTypeInfo = record
    Precision, Scale: cint;
  end;
  PTypeInfo = ^TTypeInfo;

  { dbtablecolinfo's }
  TColumnInfo = record
    SizeOfStruct: cint;
    Name, ActualName, TableName: array[0..513] of Char;
    Kind: SmallInt;
    UserType, MaxLength: cint;
    Precision, Scale: Byte;
    VarLength: cint;
    Null, CaseSensitive, Updatable: Byte;
    Identity: cint;
    { (room for what a newer library may put there) }
    More: array[0..255] of Byte;
  end;

  { a time in 100 ns, and days from 1900-01-01 }
  TDateTimeAll = record
    Time: QWord;
    Date: cint;
    Offset: SmallInt;
    Info: Word;
  end;
  PDateTimeAll = ^TDateTimeAll;

  TErrorHandler = function(Proc: Pointer; Severity, Error, OSError: cint; Text, OSText: PChar): cint; cdecl;
  TMessageHandler = function(Proc: Pointer; Number: cint; State, Severity: cint; Text, Server, Name: PChar;
    Line: Word): cint; cdecl;

  TInit = function: cint; cdecl;
  TExit = procedure; cdecl;
  TSetErrors = function(H: TErrorHandler): Pointer; cdecl;
  TSetMessages = function(H: TMessageHandler): Pointer; cdecl;
  TNewLogin = function: Pointer; cdecl;
  TSetLogin = function(Login: Pointer; Value: PChar; Which: cint): cint; cdecl;
  TSetVersion = function(Login: Pointer; Version: Byte): cint; cdecl;
  TSetTime = function(Seconds: cint): cint; cdecl;
  TOpen = function(Login: Pointer; Server: PChar): Pointer; cdecl;
  TDo = procedure(P: Pointer); cdecl;
  TCommand = function(Proc: Pointer; S: PChar): cint; cdecl;
  TStep = function(Proc: Pointer): cint; cdecl;
  TIsTrue = function(Proc: Pointer): Byte; cdecl;
  TColumnNumber = function(Proc: Pointer; Column: cint): cint; cdecl;
  TColumnText = function(Proc: Pointer; Column: cint): PChar; cdecl;
  TColumnKind = function(Proc: Pointer; Column: cint): PTypeInfo; cdecl;
  TColumnAll = function(Proc: Pointer; Column: cint; Info: Pointer): cint; cdecl;
  TConvert = function(Proc: Pointer; FromType: cint; From: Pointer; FromLen: cint; ToType: cint; Into: Pointer;
    IntoLen: cint): cint; cdecl;

  TDBLibrary = class(TClientLibrary)
    Init: TInit;
    Exit_: TExit;
    SetErrors: TSetErrors;
    SetMessages: TSetMessages;
    NewLogin: TNewLogin;
    SetLogin: TSetLogin;
    SetVersion: TSetVersion;
    SetLoginTime: TSetTime;
    OpenIt: TOpen;
    CloseIt, FreeLogin: TDo;
    Command, Use: TCommand;
    SQLExec, Results, NextRow, Cancel, NumCols, Count: TStep;
    IsCount: TIsTrue;
    ColType, ColLen, DatLen: TColumnNumber;
    ColName, Data: TColumnText;
    ColTypeInfo: TColumnKind;
    ColumnInfo: TColumnAll;
    Convert: TConvert;
    procedure Loaded(Sender: TObject);
    procedure Unloading(Sender: TObject);
  end;

  TColumn = record
    Name: string;
    Kind, Size, Precision, Scale: Integer;
    Identity, NotNull: Boolean;
  end;

  TCell = record
    { as TextToField reads it }
    Value: RawByteString;
    HasValue: Boolean;
  end;

  TDBLibCursor = class(TSQLCursor)
    { with ReplaceString and its number for each parameter }
    SQL, ReplaceString: string;
    Binding: TParamBinding;
    Changed: TRowsCount;
    Columns: array of TColumn;
    Rows: array of array of TCell;
    RowCount, Row: Integer;
  end;

threadvar
  { what the library and the server said last }
  ErrorNumber, MessageNumber: Integer;

var
  TDS: TDBLibrary;
  { the texts, by thread: a thread variable that is a string would stay behind }
  Said: TThreadList;

type
  TSaid = class
    Thread: TThreadID;
    Error, Message: string;
  end;

{ This thread's }
function Mine: TSaid;
var
  L: TList;
  I: Integer;
begin
  L := Said.LockList;
  try
    for I := 0 to L.Count - 1 do
      if TSaid(L[I]).Thread = GetCurrentThreadId then
        Exit(TSaid(L[I]));
    Result := TSaid.Create;
    Result.Thread := GetCurrentThreadId;
    L.Add(Result);
  finally
    Said.UnlockList;
  end;
end;

procedure Forget;
var
  S: TSaid;
begin
  S := Mine;
  S.Error := '';
  S.Message := '';
  ErrorNumber := 0;
  MessageNumber := 0;
end;

function OnError(Proc: Pointer; Severity, Error, OSError: cint; Text, OSText: PChar): cint; cdecl;
var
  S: TSaid;
begin
  S := Mine;
  { 20018: 'check messages from the SQL Server' }
  if (Error <> 20018) and (ErrorNumber = 0) then
  begin
    ErrorNumber := Error;
    S.Error := StrPas(Text);
  end;
  Result := INT_CANCEL;
end;

function OnMessage(Proc: Pointer; Number: cint; State, Severity: cint; Text, Server, Name: PChar; Line: Word):
  cint; cdecl;
var
  S: TSaid;
begin
  Result := 0;
  { up to 10 it only tells something: 'Changed database context to ...' }
  if Severity <= 10 then
    Exit;
  S := Mine;
  if MessageNumber = 0 then
    MessageNumber := Number
  else
    S.Message := S.Message + LineEnding;
  S.Message := S.Message + StrPas(Text);
end;

procedure TDBLibrary.Loaded(Sender: TObject);
begin
  Init := Find('dbinit');
  Exit_ := Find('dbexit');
  SetErrors := Find('dberrhandle');
  SetMessages := Find('dbmsghandle');
  NewLogin := Find('dblogin');
  SetLogin := Find('dbsetlname');
  SetVersion := Find('dbsetlversion');
  SetLoginTime := Find('dbsetlogintime');
  OpenIt := Find('dbopen', False);
  if not Assigned(OpenIt) then
    { dbopen can be a macro's name alone }
    OpenIt := Find('tdsdbopen');
  CloseIt := Find('dbclose');
  FreeLogin := Find('dbloginfree');
  Command := Find('dbcmd');
  Use := Find('dbuse');
  SQLExec := Find('dbsqlexec');
  Results := Find('dbresults');
  NextRow := Find('dbnextrow');
  Cancel := Find('dbcancel');
  NumCols := Find('dbnumcols');
  Count := Find('dbcount');
  IsCount := Find('dbiscount', False);
  ColType := Find('dbcoltype');
  ColLen := Find('dbcollen');
  DatLen := Find('dbdatlen');
  ColName := Find('dbcolname');
  Data := Find('dbdata');
  ColTypeInfo := Find('dbcoltypeinfo');
  ColumnInfo := Find('dbtablecolinfo', False);
  Convert := Find('dbconvert');
  Init();
  SetErrors(@OnError);
  SetMessages(@OnMessage);
end;

procedure TDBLibrary.Unloading(Sender: TObject);
begin
  Exit_();
end;

function InitialiseDBLib(const LibraryName: string): Integer;
begin
  Result := TDS.Load(LibraryName);
end;

procedure ReleaseDBLib;
begin
  TDS.Release;
end;

{ --- the connection --- }

constructor TMSSQLConnection.Create(AOwner: TComponent);
begin
  inherited Create(AOwner);
  FConnOptions := [sqSupportEmptyDatabaseName, sqEscapeRepeat, sqImplicitTransaction, sqLastInsertID,
    sqSequences];
  FieldNameQuoteChars := DoubleQuotes;
end;

function TMSSQLConnection.IsSybase: Boolean;
begin
  Result := False;
end;

function TSybaseConnection.IsSybase: Boolean;
begin
  Result := True;
end;

function TMSSQLConnection.AutoCommit: Boolean;
begin
  Result := StrToBoolDef(Params.Values['AutoCommit'], False);
end;

{ Raises what the server said since Forget, or the library when it was Failed }
procedure TMSSQLConnection.Check(Failed: Boolean);
var
  S: TSaid;
  Msg: string;
  Code: Integer;
begin
  S := Mine;
  Code := MessageNumber;
  Msg := S.Message;
  if Code = 0 then
  begin
    Code := ErrorNumber;
    Msg := S.Error;
    if (Code = 0) and not Failed then
      Exit;
    if Msg = '' then
      Msg := SErrConnect;
  end;
  Forget;
  { what is left of it would be in the way of the next one, a ROLLBACK perhaps }
  if FProc <> nil then
    TDS.Cancel(FProc);
  raise EMSSQLDatabaseError.CreateFmt(SErrServer, [Code, Msg], Self, Code, '');
end;

procedure TMSSQLConnection.DoInternalConnect;
var
  Server: string;
  C: TSQLCursor;
  WithName: Boolean;

  procedure Put(const Value: string; Which: Integer);
  begin
    if Value <> '' then
      TDS.SetLogin(FLogin, PChar(Value), Which);
  end;

begin
  inherited DoInternalConnect;
  InitialiseDBLib(DBLibLibraryName);
  try
    Forget;
    FLogin := TDS.NewLogin();
    if IsSybase then
      TDS.SetVersion(FLogin, DBVERSION_100)
    else if TDS.SetVersion(FLogin, DBVERSION_74) <> SUCCEED then
      TDS.SetVersion(FLogin, DBVERSION_73);
    Put(UserName, DBSETUSER);
    Put(Password, DBSETPWD);
    Put(Params.Values['ApplicationName'], DBSETAPP);
    Put(GetConnectionCharSet, DBSETCHARSET);
    WithName := (DatabaseName <> '') and (TDS.SetLogin(FLogin, PChar(DatabaseName), DBSETDBNAME) = SUCCEED);
    TDS.SetLoginTime(StrToIntDef(Params.Values['LoginTimeout'], 10));
    Server := HostName;
    if Server = '' then
      Server := 'localhost';
    if Params.Values['Port'] <> '' then
      Server := Server + ':' + Params.Values['Port'];
    Forget;
    FProc := TDS.OpenIt(FLogin, PChar(Server));
    if FProc = nil then
      Check(True);
    Forget;
    Run('SET QUOTED_IDENTIFIER ON');
    if not IsSybase then
      { as other clients have it; what the server wants for XML and for computed columns with an index }
      Run('SET ANSI_NULLS ON SET ANSI_PADDING ON SET ANSI_WARNINGS ON SET ANSI_NULL_DFLT_ON ON ' +
        'SET CONCAT_NULL_YIELDS_NULL ON SET ARITHABORT ON');
    Run('SET TEXTSIZE ' + IntToStr(StrToIntDef(Params.Values['TextSize'], MaxInt)));
    if (DatabaseName <> '') and not WithName then
    begin
      Forget;
      Check(TDS.Use(FProc, PChar(DatabaseName)) <> SUCCEED);
    end;
    if IsSybase then
      C := Ask('SELECT CAST(@@version_number AS VARCHAR(30)), @@version, user_name()')
    else
      C := Ask('SELECT CAST(SERVERPROPERTY(''ProductVersion'') AS VARCHAR(30)), @@version, user_name()');
    try
      if Fetch(C) then
      begin
        FVersion := TDBLibCursor(C).Rows[0][0].Value;
        FVersionString := TDBLibCursor(C).Rows[0][1].Value;
        FServerUser := TDBLibCursor(C).Rows[0][2].Value;
      end;
    finally
      C.Free;
    end;
  except
    if FProc <> nil then
      TDS.CloseIt(FProc);
    if FLogin <> nil then
      TDS.FreeLogin(FLogin);
    FProc := nil;
    FLogin := nil;
    ReleaseDBLib;
    raise;
  end;
end;

procedure TMSSQLConnection.DoInternalDisconnect;
begin
  inherited DoInternalDisconnect;
  if FProc = nil then
    Exit;
  TDS.CloseIt(FProc);
  TDS.FreeLogin(FLogin);
  FProc := nil;
  FLogin := nil;
  FVersion := '';
  FVersionString := '';
  ReleaseDBLib;
end;

function TMSSQLConnection.GetHandle: Pointer;
begin
  Result := FProc;
end;

function TMSSQLConnection.GetConnectionCharSet: string;
begin
  Result := CharSet;
  if Result = '' then
    Result := 'UTF-8';
end;

function TMSSQLConnection.GetConnectionInfo(InfoType: TConnInfoType): string;
var
  Parts: TArray<string>;
begin
  Result := '';
  case InfoType of
    citServerType:
      begin
        Result := 'Microsoft SQL Server';
        if IsSybase then
          Result := 'ASE';
      end;
    citServerVersion:
      begin
        { '16.0.1000.6': 160000 }
        Parts := FVersion.Split(['.']);
        if Length(Parts) >= 2 then
          Result := Format('%.2d%.2d%.2d', [StrToIntDef(Parts[0], 0), StrToIntDef(Parts[1], 0), 0]);
      end;
    citServerVersionString: Result := FVersionString;
    citClientName: Result := TMSSQLConnectionDef.LoadedLibraryName;
    citClientVersion: Result := '';
  else
    Result := inherited GetConnectionInfo(InfoType);
  end;
end;

{ --- sending and reading --- }

{ A value of the row that the library is at, as a text; bytes and texts as they are }
function CellText(Proc: Pointer; Column, Kind: Integer; P: PChar; L: Integer): RawByteString;
var
  Buf: array[0..255] of Char;
  N: Integer;
  V: Int64;
  D: TDateTime;
  A: PDateTimeAll;
  G: TGUID;
begin
  case Kind of
    SYBINT1: Result := IntToStr(PByte(P)^);
    SYBINT2: Result := IntToStr(PSmallInt(P)^);
    SYBINT4: Result := IntToStr(PInteger(P)^);
    SYBINT8: Result := IntToStr(PInt64(P)^);
    SYBINTN:
      case L of
        1: Result := IntToStr(PByte(P)^);
        2: Result := IntToStr(PSmallInt(P)^);
        4: Result := IntToStr(PInteger(P)^);
      else
        Result := IntToStr(PInt64(P)^);
      end;
    SYBBIT: Result := IntToStr(Ord(PByte(P)^ <> 0));
    SYBREAL: Result := FloatToText(PSingle(P)^);
    SYBFLT8: Result := FloatToText(PDouble(P)^);
    SYBFLTN:
      if L = 4 then
        Result := FloatToText(PSingle(P)^)
      else
        Result := FloatToText(PDouble(P)^);
    SYBMONEY, SYBMONEY4, SYBMONEYN:
      begin
        { ten-thousandths; of the eight bytes the high four come first }
        if L = 4 then
          V := PInteger(P)^
        else
          V := Int64(PInteger(P)^) shl 32 or PCardinal(P + 4)^;
        Result := Format('%d.%.4d', [Abs(V div 10000), Abs(V mod 10000)]);
        if V < 0 then
          Result := '-' + Result;
      end;
    SYBDATETIME, SYBDATETIME4, SYBDATETIMN:
      begin
        if L = 4 then
          D := Day1900 + PWord(P)^ + PWord(P + 2)^ / 1440
        else
          { the time in 1/300 s }
          D := ComposeDateTime(Day1900 + PInteger(P)^, Round(PCardinal(P + 4)^ * 10 / 3) / 86400000);
        Result := DateTimeToText(D);
      end;
    SYBMSDATE, SYBMSTIME, SYBMSDATETIME2, SYBMSDATETIMEOFFSET:
      begin
        A := PDateTimeAll(P);
        if Kind = SYBMSTIME then
          Exit(TimeToText(A^.Time / 864000000000.0));
        if Kind = SYBMSDATE then
          Exit(Copy(DateTimeToText(Day1900 + A^.Date), 1, 10));
        D := ComposeDateTime(Day1900 + A^.Date, Int(A^.Time / 10000) / 86400000);
        if Kind = SYBMSDATETIMEOFFSET then
          { comes as UTC's }
          D := D + A^.Offset / 1440;
        Result := DateTimeToText(D);
      end;
    SYBUNIQUE:
      begin
        Move(P^, G, 16);
        Result := GUIDToString(G);
      end;
    SYBDECIMAL, SYBNUMERIC:
      begin
        N := TDS.Convert(Proc, Kind, P, L, SYBCHAR, @Buf[0], SizeOf(Buf));
        if N < 0 then
          N := 0;
        SetString(Result, PChar(@Buf[0]), N);
      end;
    SYBVARIANT:
      begin
        N := TDS.Convert(Proc, Kind, P, L, SYBCHAR, @Buf[0], SizeOf(Buf));
        if N >= 0 then
          SetString(Result, PChar(@Buf[0]), N)
        else
          SetString(Result, P, L);
      end;
  else
    SetString(Result, P, L);
  end;
end;

{ Runs it and reads all that comes back; the first result with columns is Cursor's }
procedure TMSSQLConnection.Send(const ASQL: string; Cursor: TSQLCursor);
var
  C: TDBLibCursor;
  Code, I, N, L, Status: Integer;
  Keep: Boolean;
  P: PChar;
  Info: TColumnInfo;
  T: PTypeInfo;
begin
  C := TDBLibCursor(Cursor);
  Forget;
  Check(TDS.Command(FProc, PChar(ASQL)) <> SUCCEED);
  Check(TDS.SQLExec(FProc) <> SUCCEED);
  if C <> nil then
    C.Changed := -1;
  repeat
    Code := TDS.Results(FProc);
    if Code <> SUCCEED then
      Break;
    N := TDS.NumCols(FProc);
    Keep := (C <> nil) and (N > 0) and (Length(C.Columns) = 0);
    if Keep then
    begin
      SetLength(C.Columns, N);
      for I := 0 to N - 1 do
      begin
        C.Columns[I].Name := StrPas(TDS.ColName(FProc, I + 1));
        C.Columns[I].Kind := TDS.ColType(FProc, I + 1);
        C.Columns[I].Size := TDS.ColLen(FProc, I + 1);
        T := TDS.ColTypeInfo(FProc, I + 1);
        if T <> nil then
        begin
          C.Columns[I].Precision := T^.Precision;
          C.Columns[I].Scale := T^.Scale;
        end;
        if Assigned(TDS.ColumnInfo) then
        begin
          FillChar(Info, SizeOf(Info), 0);
          Info.SizeOfStruct := SizeOf(Info) - SizeOf(Info.More);
          if TDS.ColumnInfo(FProc, I + 1, @Info) = SUCCEED then
          begin
            C.Columns[I].Identity := Info.Identity <> 0;
            C.Columns[I].NotNull := Info.Null = 0;
          end;
        end;
      end;
    end;
    repeat
      Status := TDS.NextRow(FProc);
      if (Status = NO_MORE_ROWS) or (Status = FAIL) then
        Break;
      { (another number is a COMPUTE's row) }
      if (Status <> REG_ROW) or not Keep then
        Continue;
      if C.RowCount = Length(C.Rows) then
        SetLength(C.Rows, C.RowCount * 2 + 16);
      SetLength(C.Rows[C.RowCount], N);
      for I := 0 to N - 1 do
      begin
        P := TDS.Data(FProc, I + 1);
        L := TDS.DatLen(FProc, I + 1);
        { an empty text has a place, a null none }
        C.Rows[C.RowCount][I].HasValue := P <> nil;
        if P <> nil then
          C.Rows[C.RowCount][I].Value := CellText(FProc, I + 1, C.Columns[I].Kind, P, L);
      end;
      Inc(C.RowCount);
    until False;
    if (C <> nil) and (not Assigned(TDS.IsCount) or (TDS.IsCount(FProc) <> 0)) then
      C.Changed := TDS.Count(FProc);
  until False;
  Check(Code = FAIL);
end;

procedure TMSSQLConnection.Run(const ASQL: string);
begin
  Send(ASQL, nil);
end;

{ The rows of a question of this unit's }
function TMSSQLConnection.Ask(const ASQL: string): TSQLCursor;
begin
  Result := AllocateCursorHandle;
  try
    TDBLibCursor(Result).Row := -1;
    Send(ASQL, Result);
  except
    Result.Free;
    raise;
  end;
end;

{ From the login's own database }
procedure TMSSQLConnection.RunDirect(const ASQL: string);
var
  Name: string;
begin
  CheckDisConnected;
  Name := DatabaseName;
  DatabaseName := '';
  try
    Open;
    Run(ASQL);
  finally
    Close;
    DatabaseName := Name;
  end;
end;

procedure TMSSQLConnection.CreateDB;
begin
  RunDirect('CREATE DATABASE "' + DatabaseName + '"');
end;

procedure TMSSQLConnection.DropDB;
begin
  RunDirect('DROP DATABASE "' + DatabaseName + '"');
end;

{ --- transactions --- }

function TMSSQLConnection.AllocateTransactionHandle: TSQLHandle;
begin
  Result := TSQLHandle.Create;
end;

function TMSSQLConnection.GetTransactionHandle(Trans: TSQLHandle): Pointer;
begin
  Result := nil;
end;

{ AParams: 'isolation level snapshot' }
function TMSSQLConnection.StartDBTransaction(Trans: TSQLHandle; AParams: string): Boolean;
begin
  Result := not AutoCommit;
  if not Result then
    Exit;
  AParams := Trim(StringReplace(AParams, '"', '', [rfReplaceAll]));
  if SameText(Copy(AParams, 1, 15), 'isolation level') then
    Run('SET TRANSACTION ' + AParams);
  Run('BEGIN TRANSACTION');
end;

function TMSSQLConnection.Commit(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    Run('COMMIT');
  Result := True;
end;

function TMSSQLConnection.RollBack(Trans: TSQLHandle): Boolean;
begin
  if not ForcedClose then
    { an error can have done it }
    Run('IF @@TRANCOUNT>0 ROLLBACK');
  Result := True;
end;

procedure TMSSQLConnection.CommitRetaining(Trans: TSQLHandle);
begin
  Commit(Trans);
  Run('BEGIN TRANSACTION');
end;

procedure TMSSQLConnection.RollBackRetaining(Trans: TSQLHandle);
begin
  RollBack(Trans);
  Run('BEGIN TRANSACTION');
end;

{ --- statements --- }

function TMSSQLConnection.StrToStatementType(S: string): TStatementType;
begin
  S := LowerCase(S);
  if (S = 'exec') or (S = 'execute') then
    Result := stExecProcedure
  else if S = 'with' then
    Result := stSelect
  else
    Result := inherited StrToStatementType(S);
end;

{ A parameter as it is written into a statement }
function TMSSQLConnection.GetAsSQLText(Param: TParam): string;
begin
  if (Param = nil) or Param.IsNull then
    Exit('Null');
  case Param.DataType of
    ftString, ftFixedChar, ftMemo, ftWideString, ftFixedWideChar, ftWideMemo, ftGuid, ftUnknown:
      begin
        Result := QuotedStr(ParamToText(Param));
        if not IsSybase then
          Result := 'N' + Result;
      end;
    { these two don't depend on the login's language }
    ftDate: Result := '''' + FormatDateTime('yyyymmdd', Param.AsDateTime) + '''';
    ftDateTime, ftTimeStamp: Result := '''' + StringReplace(DateTimeToText(Param.AsDateTime), ' ', 'T', []) + '''';
    ftTime: Result := '''' + TimeToText(Param.AsDateTime) + '''';
    ftBlob, ftBytes, ftVarBytes, ftGraphic: Result := '0x' + BytesToHex(Param.AsString);
  else
    Result := ParamToText(Param);
  end;
end;

function TMSSQLConnection.AllocateCursorHandle: TSQLCursor;
begin
  Result := TDBLibCursor.Create;
end;

procedure TMSSQLConnection.DeAllocateCursorHandle(var Cursor: TSQLCursor);
begin
  FreeAndNil(Cursor);
end;

procedure TMSSQLConnection.PrepareStatement(Cursor: TSQLCursor; ATransaction: TSQLTransaction; Buf: string;
  AParams: TParams);
var
  C: TDBLibCursor;
begin
  C := TDBLibCursor(Cursor);
  C.Binding := nil;
  C.ReplaceString := '';
  C.SQL := Buf;
  if (AParams <> nil) and (AParams.Count > 0) then
    C.SQL := AParams.ParseSQL(Buf, False, False, True, psSimulated, C.Binding, C.ReplaceString);
  C.FPrepared := True;
end;

procedure TMSSQLConnection.UnPrepareStatement(Cursor: TSQLCursor);
begin
  FreeFldBuffers(Cursor);
  Cursor.FPrepared := False;
end;

procedure TMSSQLConnection.FreeFldBuffers(Cursor: TSQLCursor);
var
  C: TDBLibCursor;
begin
  C := TDBLibCursor(Cursor);
  if C <> nil then
  begin
    C.Columns := nil;
    C.Rows := nil;
    C.RowCount := 0;
  end;
  inherited FreeFldBuffers(Cursor);
end;

procedure TMSSQLConnection.Execute(Cursor: TSQLCursor; ATransaction: TSQLTransaction; AParams: TParams);
var
  C: TDBLibCursor;
  S: string;
  Values: array of string;
  N: Integer;
begin
  C := TDBLibCursor(Cursor);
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
  C.Row := -1;
  Send(S, C);
  C.FSelectable := Length(C.Columns) > 0;
end;

function TMSSQLConnection.RowsAffected(Cursor: TSQLCursor): TRowsCount;
begin
  Result := -1;
  if Cursor <> nil then
    Result := TDBLibCursor(Cursor).Changed;
end;

function TMSSQLConnection.RefreshLastInsertID(Query: TCustomSQLQuery; Field: TField): Boolean;
var
  C: TSQLCursor;
begin
  C := Ask('SELECT CAST(@@IDENTITY AS BIGINT)');
  try
    Result := (TDBLibCursor(C).RowCount > 0) and TDBLibCursor(C).Rows[0][0].HasValue;
    if Result then
      Field.AsLargeInt := StrToInt64(TDBLibCursor(C).Rows[0][0].Value);
  finally
    C.Free;
  end;
end;

{ --- the fields --- }

procedure TMSSQLConnection.AddFieldDefs(Cursor: TSQLCursor; FieldDefs: TFieldDefs);
var
  C: TDBLibCursor;
  I, Size: Integer;
  T: TFieldType;
begin
  C := TDBLibCursor(Cursor);
  for I := 0 to High(C.Columns) do
  begin
    Size := C.Columns[I].Size;
    case C.Columns[I].Kind of
      SYBCHAR: T := ftFixedChar;
      SYBVARCHAR: T := ftString;
      SYBINT1: T := ftWord;
      SYBINT2: T := ftSmallint;
      SYBINT4: T := ftInteger;
      SYBINT8: T := ftLargeint;
      SYBINTN:
        case Size of
          1: T := ftWord;
          2: T := ftSmallint;
          4: T := ftInteger;
        else
          T := ftLargeint;
        end;
      SYBREAL, SYBFLT8, SYBFLTN: T := ftFloat;
      SYBMONEY, SYBMONEY4, SYBMONEYN: T := ftCurrency;
      SYBMSDATE: T := ftDate;
      SYBMSTIME: T := ftTime;
      SYBDATETIME, SYBDATETIME4, SYBDATETIMN, SYBMSDATETIME2, SYBMSDATETIMEOFFSET: T := ftDateTime;
      SYBTEXT, SYBNTEXT, SYBMSXML: T := ftMemo;
      SYBDECIMAL, SYBNUMERIC:
        begin
          T := ftFMTBcd;
          Size := C.Columns[I].Scale;
          if (Size < 5) and (C.Columns[I].Precision - Size < 15) then
            T := ftBCD;
        end;
      SYBBIT: T := ftBoolean;
      SYBBINARY: T := ftBytes;
      SYBVARBINARY: T := ftVarBytes;
      SYBUNIQUE:
        begin
          T := ftGuid;
          Size := 38;
        end;
      SYBVARIANT:
        begin
          T := ftString;
          Size := 255;
        end;
    else
      T := ftBlob;
    end;
    if C.Columns[I].Identity and (T = ftInteger) then
      T := ftAutoInc;
    AddColumn(FieldDefs, C.Columns[I].Name, T, Size, C.Columns[I].Precision, C.Columns[I].NotNull and not
      C.Columns[I].Identity);
  end;
end;

function TMSSQLConnection.Fetch(Cursor: TSQLCursor): Boolean;
var
  C: TDBLibCursor;
begin
  C := TDBLibCursor(Cursor);
  { what was read isn't read again }
  if C.Row >= 0 then
    C.Rows[C.Row] := nil;
  Result := C.Row + 1 < C.RowCount;
  if Result then
    Inc(C.Row);
end;

function TMSSQLConnection.LoadField(Cursor: TSQLCursor; FieldDef: TFieldDef; Buffer: Pointer;
  out CreateBlob: Boolean): Boolean;
var
  C: TDBLibCursor;
  S: RawByteString;
begin
  C := TDBLibCursor(Cursor);
  CreateBlob := False;
  Result := C.Rows[C.Row][FieldDef.FieldNo - 1].HasValue;
  if not Result then
    Exit;
  S := C.Rows[C.Row][FieldDef.FieldNo - 1].Value;
  { CHAR(n) comes filled up with spaces }
  if FieldDef.DataType = ftFixedChar then
    S := TrimRight(S);
  Result := TextToField(PChar(S), Length(S), FieldDef, Buffer, CreateBlob);
end;

procedure TMSSQLConnection.LoadBlobIntoBuffer(FieldDef: TFieldDef; ABlobBuf: PBufBlobField;
  Cursor: TSQLCursor; ATransaction: TSQLTransaction);
var
  C: TDBLibCursor;
  S: RawByteString;
begin
  C := TDBLibCursor(Cursor);
  S := C.Rows[C.Row][FieldDef.FieldNo - 1].Value;
  BytesToBlob(PChar(S), Length(S), ABlobBuf);
end;

{ --- the database about itself --- }

procedure TMSSQLConnection.UpdateIndexDefs(IndexDefs: TIndexDefs; TableName: string);
var
  C: TSQLCursor;
  R: TDBLibCursor;
  D: TIndexDef;
  I: Integer;
begin
  if IsSybase then
    Exit;
  C := Ask('SELECT i.name, c.name, i.is_primary_key, i.is_unique, k.is_descending_key FROM sys.indexes i ' +
    'JOIN sys.index_columns k ON k.object_id=i.object_id AND k.index_id=i.index_id ' +
    'JOIN sys.columns c ON c.object_id=i.object_id AND c.column_id=k.column_id ' +
    'WHERE i.type>0 AND k.is_included_column=0 AND i.object_id=OBJECT_ID(N' + QuotedStr(TableName) +
    ') ORDER BY i.index_id, k.key_ordinal');
  try
    R := TDBLibCursor(C);
    D := nil;
    for I := 0 to R.RowCount - 1 do
    begin
      if (D <> nil) and (D.Name = R.Rows[I][0].Value) then
      begin
        D.Fields := D.Fields + ';' + R.Rows[I][1].Value;
        Continue;
      end;
      D := IndexDefs.AddIndexDef;
      D.Name := R.Rows[I][0].Value;
      D.Fields := R.Rows[I][1].Value;
      if R.Rows[I][2].Value = '1' then
        D.Options := D.Options + [ixPrimary];
      if R.Rows[I][3].Value = '1' then
        D.Options := D.Options + [ixUnique];
      if R.Rows[I][4].Value = '1' then
        D.Options := D.Options + [ixDescending];
    end;
  finally
    C.Free;
  end;
end;

function TMSSQLConnection.GetSchemaInfoSQL(SchemaType: TSchemaType; SchemaObjectName, SchemaPattern: string):
  string;
const
  Names = 'SELECT id AS recno, db_name() AS catalog_name, user_name(uid) AS schema_name, name AS ';
begin
  case SchemaType of
    stTables: Result := Names + 'table_name, 0 AS table_type FROM sysobjects WHERE type=''U'' ORDER BY name';
    stSysTables: Result := Names + 'table_name, 4 AS table_type FROM sysobjects WHERE type=''S'' ORDER BY name';
    stProcedures:
      Result := Names + 'procedure_name, 0 AS procedure_type FROM sysobjects WHERE type IN (''P'',''FN'',' +
        '''TF'') ORDER BY name';
    stColumns:
      Result := 'SELECT c.colid AS recno, db_name() AS catalog_name, user_name(o.uid) AS schema_name, ' +
        'o.name AS table_name, c.name AS column_name, c.colid AS column_position, 0 AS column_type, ' +
        't.type AS column_datatype, t.name AS column_typename, 0 AS column_subtype, ' +
        'c.prec AS column_precision, c.scale AS column_scale, c.length AS column_length, ' +
        'CASE WHEN c.status&8=8 THEN 1 ELSE 0 END AS column_nullable FROM syscolumns c ' +
        'JOIN sysobjects o ON c.id=o.id JOIN systypes t ON c.xusertype=t.xusertype ' +
        'WHERE c.id=object_id(''' + StringReplace(SchemaObjectName, '''', '''''', [rfReplaceAll]) +
        ''') ORDER BY c.colid';
  else
    Result := inherited GetSchemaInfoSQL(SchemaType, SchemaObjectName, SchemaPattern);
  end;
end;

function TMSSQLConnection.GetNextValueSQL(const SequenceName: string; IncrementBy: Integer): string;
begin
  Result := 'SELECT NEXT VALUE FOR ' + SequenceName;
end;

{ --- the kinds of connection --- }

class function TMSSQLConnectionDef.TypeName: string;
begin
  Result := 'MSSQLServer';
end;

class function TMSSQLConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TMSSQLConnection;
end;

class function TMSSQLConnectionDef.Description: string;
begin
  Result := 'Connect to MS SQL Server via Microsoft client library or via FreeTDS db-lib';
end;

class function TMSSQLConnectionDef.DefaultLibraryName: string;
begin
  Result := TDS.DefaultName;
end;

class function TMSSQLConnectionDef.LoadFunction: TLibraryLoadFunction;
begin
  Result := @InitialiseDBLib;
end;

class function TMSSQLConnectionDef.UnLoadFunction: TLibraryUnLoadFunction;
begin
  Result := @ReleaseDBLib;
end;

class function TMSSQLConnectionDef.LoadedLibraryName: string;
begin
  Result := TDS.LoadedName;
end;

class function TSybaseConnectionDef.TypeName: string;
begin
  Result := 'Sybase';
end;

class function TSybaseConnectionDef.ConnectionClass: TSQLConnectionClass;
begin
  Result := TSybaseConnection;
end;

class function TSybaseConnectionDef.Description: string;
begin
  Result := 'Connect to Sybase SQL Server via db-lib';
end;

procedure FreeSaid;
var
  L: TList;
  I: Integer;
begin
  L := Said.LockList;
  for I := 0 to L.Count - 1 do
    TSaid(L[I]).Free;
  Said.UnlockList;
  FreeAndNil(Said);
end;

initialization
  Said := TThreadList.Create;
{$IFDEF WINDOWS}
  TDS := TDBLibrary.Create('Microsoft SQL Server', ['dblib.dll', 'sybdb.dll', 'libsybdb-5.dll'], ['FreeTDS*',
    'FreeTDS*\bin']);
{$ELSE}
  TDS := TDBLibrary.Create('Microsoft SQL Server', ['libsybdb.so.5', 'libsybdb.so'], []);
{$ENDIF}
  TDS.OnLoad := TDS.Loaded;
  TDS.OnUnload := TDS.Unloading;
  RegisterConnection(TMSSQLConnectionDef);
  RegisterConnection(TSybaseConnectionDef);

finalization
  UnRegisterConnection(TMSSQLConnectionDef);
  UnRegisterConnection(TSybaseConnectionDef);
  FreeAndNil(TDS);
  FreeSaid;
end.
