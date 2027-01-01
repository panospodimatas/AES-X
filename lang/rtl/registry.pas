unit Registry;
{ gxPascal's Registry: a program's settings. On Windows they are in Windows's registry. Elsewhere in a file of the
  program's own, as text like a .reg file's: ~/.config/gxpascal/PROGRAM.reg (XDG_CONFIG_HOME's, when it is set), on an
  Atari PROGRAM.REG beside it; read at the first use, written as a key is closed. From Delphi's and Free Pascal's
  documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils, Classes, IniFiles;

type
  HKEY = THandle;
  ERegistryException = class(Exception);

const
  {$IFDEF CPU64}
  HKEY_CLASSES_ROOT = HKEY($FFFFFFFF80000000);
  HKEY_CURRENT_USER = HKEY($FFFFFFFF80000001);
  HKEY_LOCAL_MACHINE = HKEY($FFFFFFFF80000002);
  HKEY_USERS = HKEY($FFFFFFFF80000003);
  HKEY_CURRENT_CONFIG = HKEY($FFFFFFFF80000005);
  {$ELSE}
  HKEY_CLASSES_ROOT = HKEY($80000000);
  HKEY_CURRENT_USER = HKEY($80000001);
  HKEY_LOCAL_MACHINE = HKEY($80000002);
  HKEY_USERS = HKEY($80000003);
  HKEY_CURRENT_CONFIG = HKEY($80000005);
  {$ENDIF}
  { Access }
  KEY_READ = $20019;
  KEY_WRITE = $20006;
  KEY_ALL_ACCESS = $F003F;
  KEY_WOW64_64KEY = $0100;
  KEY_WOW64_32KEY = $0200;

type
  TRegDataType = (rdUnknown, rdString, rdExpandString, rdBinary, rdInteger, rdMultiString, rdInt64);

  TRegDataInfo = record
    RegData: TRegDataType;
    DataSize: Integer;
  end;

  TRegKeyInfo = record
    NumSubKeys: Integer;
    MaxSubKeyLen: Integer;
    NumValues: Integer;
    MaxValueLen: Integer;
    MaxDataLen: Integer;
    FileTime: TDateTime;
  end;

  TRegistry = class(TObject)
  private
    FRootKey, FCurrentKey: HKEY;
    FCurrentPath: string;
    FAccess: LongWord;
    FNotLazy: Boolean;
    procedure SetRootKey(Value: HKEY);
    function GetLazyWrite: Boolean;
    procedure SetLazyWrite(Value: Boolean);
    function FullPath(const Key: string): string;
    procedure GetData(const Name: string; out Kind: TRegDataType; out Data: TBytes);
    procedure PutData(const Name: string; Kind: TRegDataType; const Data: TBytes);
    procedure GetFixed(const Name: string; out Value; Size: Integer);
    procedure PutFixed(const Name: string; const Value; Size: Integer);
  public
    constructor Create; overload;
    constructor Create(AAccess: LongWord); overload;
    destructor Destroy; override;
    procedure CloseKey;
    function CreateKey(const Key: string): Boolean;
    { with all there is in it }
    function DeleteKey(const Key: string): Boolean;
    function DeleteValue(const Name: string): Boolean;
    function GetDataAsString(const ValueName: string; PrefixType: Boolean = False): string;
    function GetDataInfo(const ValueName: string; var Value: TRegDataInfo): Boolean;
    function GetDataSize(const ValueName: string): Integer;
    function GetDataType(const ValueName: string): TRegDataType;
    function GetKeyInfo(var Value: TRegKeyInfo): Boolean;
    procedure GetKeyNames(Strings: TStrings);
    procedure GetValueNames(Strings: TStrings);
    function HasSubKeys: Boolean;
    function KeyExists(const Key: string): Boolean;
    procedure MoveKey(const OldName, NewName: string; Delete: Boolean);
    { Key from the current one, or '\...' from RootKey }
    function OpenKey(const Key: string; CanCreate: Boolean): Boolean;
    function OpenKeyReadOnly(const Key: string): Boolean;
    function ReadCurrency(const Name: string): Currency;
    function ReadBinaryData(const Name: string; var Buffer; BufSize: Integer): Integer;
    function ReadBool(const Name: string): Boolean;
    function ReadDate(const Name: string): TDateTime;
    function ReadDateTime(const Name: string): TDateTime;
    function ReadFloat(const Name: string): Double;
    function ReadInteger(const Name: string): Integer;
    function ReadInt64(const Name: string): Int64;
    { '' when there is none }
    function ReadString(const Name: string): string;
    procedure ReadStringList(const Name: string; AList: TStrings);
    function ReadTime(const Name: string): TDateTime;
    procedure RenameValue(const OldName, NewName: string);
    function ValueExists(const Name: string): Boolean;
    procedure WriteCurrency(const Name: string; Value: Currency);
    procedure WriteBinaryData(const Name: string; const Buffer; BufSize: Integer);
    procedure WriteBool(const Name: string; Value: Boolean);
    procedure WriteDate(const Name: string; Value: TDateTime);
    procedure WriteDateTime(const Name: string; Value: TDateTime);
    procedure WriteFloat(const Name: string; Value: Double);
    procedure WriteInteger(const Name: string; Value: Integer);
    procedure WriteInt64(const Name: string; Value: Int64);
    procedure WriteString(const Name, Value: string);
    procedure WriteExpandString(const Name, Value: string);
    procedure WriteStringList(const Name: string; List: TStrings);
    procedure WriteTime(const Name: string; Value: TDateTime);
    property CurrentKey: HKEY read FCurrentKey;
    property CurrentPath: string read FCurrentPath;
    { at first HKEY_CURRENT_USER }
    property RootKey: HKEY read FRootKey write SetRootKey;
    property Access: LongWord read FAccess write FAccess;
    { False: each key is on the disk once it is closed (elsewhere than on Windows always so) }
    property LazyWrite: Boolean read GetLazyWrite write SetLazyWrite;
  end;

  { an .ini file's calls on a key: a section is a key in it }
  TRegIniFile = class(TRegistry)
  private
    FFileName: string;
    function OpenSection(const Section: string; CanCreate: Boolean; out Old: HKEY; out OldPath: string): Boolean;
    procedure CloseSection(Old: HKEY; const OldPath: string);
  public
    constructor Create(const FileName: string); overload;
    constructor Create(const FileName: string; AAccess: LongWord); overload;
    function ReadString(const Section, Ident, Default: string): string; overload;
    function ReadInteger(const Section, Ident: string; Default: Integer): Integer; overload;
    function ReadBool(const Section, Ident: string; Default: Boolean): Boolean; overload;
    procedure WriteString(const Section, Ident, Value: string); overload;
    procedure WriteInteger(const Section, Ident: string; Value: Integer); overload;
    procedure WriteBool(const Section, Ident: string; Value: Boolean); overload;
    procedure ReadSection(const Section: string; Strings: TStrings);
    procedure ReadSections(Strings: TStrings);
    procedure ReadSectionValues(const Section: string; Strings: TStrings);
    procedure EraseSection(const Section: string);
    procedure DeleteKey(const Section, Ident: string); overload;
    property FileName: string read FFileName;
  end;

  { the same as a TCustomIniFile, for a program that takes either }
  TRegistryIniFile = class(TCustomIniFile)
  private
    FRegIniFile: TRegIniFile;
  protected
    procedure LoadFile; override;
  public
    constructor Create(const FileName: string); overload;
    constructor Create(const FileName: string; AAccess: LongWord); overload;
    destructor Destroy; override;
    function SectionExists(const Section: string): Boolean; override;
    function ValueExists(const Section, Ident: string): Boolean; override;
    function ReadString(const Section, Ident, Default: string): string; override;
    procedure WriteString(const Section, Ident, Value: string); override;
    function ReadInteger(const Section, Ident: string; Default: Integer): Integer; override;
    procedure WriteInteger(const Section, Ident: string; Value: Integer); override;
    function ReadBool(const Section, Ident: string; Default: Boolean): Boolean; override;
    procedure WriteBool(const Section, Ident: string; Value: Boolean); override;
    procedure ReadSection(const Section: string; Strings: TStrings); override;
    procedure ReadSections(Strings: TStrings); override;
    procedure ReadSectionValues(const Section: string; Strings: TStrings); override;
    procedure EraseSection(const Section: string); override;
    procedure DeleteKey(const Section, Ident: string); override;
    procedure UpdateFile; override;
    property RegIniFile: TRegIniFile read FRegIniFile;
  end;

implementation

{ The store: a key open is a handle; a value has its name ('' the key's own), its kind and its bytes -- texts in UTF-8,
  a list's each with a zero after it, numbers as this machine has them }

{$IFDEF WINDOWS}

{$I regwin.inc}

{$ELSE}

{$I regfile.inc}

{$ENDIF}

{ TRegistry }

constructor TRegistry.Create;
begin
  Create(KEY_ALL_ACCESS);
end;

constructor TRegistry.Create(AAccess: LongWord);
begin
  inherited Create;
  FAccess := AAccess;
  FRootKey := HKEY_CURRENT_USER;
end;

destructor TRegistry.Destroy;
begin
  CloseKey;
  inherited Destroy;
end;

procedure TRegistry.SetRootKey(Value: HKEY);
begin
  if Value = FRootKey then
    Exit;
  CloseKey;
  FRootKey := Value;
end;

function TRegistry.GetLazyWrite: Boolean;
begin
  Result := not FNotLazy;
end;

procedure TRegistry.SetLazyWrite(Value: Boolean);
begin
  FNotLazy := not Value;
end;

procedure TRegistry.CloseKey;
begin
  if FCurrentKey <> 0 then
    StoreClose(FCurrentKey, FNotLazy);
  FCurrentKey := 0;
  FCurrentPath := '';
end;

{ from RootKey }
function TRegistry.FullPath(const Key: string): string;
begin
  if Copy(Key, 1, 1) = '\' then
    Result := Copy(Key, 2, MaxInt)
  else if (FCurrentPath <> '') and (Key <> '') then
    Result := FCurrentPath + '\' + Key
  else
    Result := FCurrentPath + Key;
  while (Result <> '') and (Result[Length(Result)] = '\') do
    SetLength(Result, Length(Result) - 1);
end;

function TRegistry.OpenKey(const Key: string; CanCreate: Boolean): Boolean;
var
  Path: string;
  H: HKEY;
begin
  Path := FullPath(Key);
  H := StoreOpen(FRootKey, Path, CanCreate, FAccess);
  Result := H <> 0;
  if not Result then
    Exit;
  CloseKey;
  FCurrentKey := H;
  FCurrentPath := Path;
end;

function TRegistry.OpenKeyReadOnly(const Key: string): Boolean;
var
  Old: LongWord;
begin
  Old := FAccess;
  FAccess := KEY_READ or (FAccess and (KEY_WOW64_32KEY or KEY_WOW64_64KEY));
  try
    Result := OpenKey(Key, False);
  finally
    FAccess := Old;
  end;
end;

function TRegistry.CreateKey(const Key: string): Boolean;
var
  H: HKEY;
begin
  H := StoreOpen(FRootKey, FullPath(Key), True, FAccess);
  if H = 0 then
    raise ERegistryException.CreateFmt('Failed to create key %s', [Key]);
  StoreClose(H, FNotLazy);
  Result := True;
end;

function TRegistry.KeyExists(const Key: string): Boolean;
var
  H: HKEY;
begin
  H := StoreOpen(FRootKey, FullPath(Key), False, KEY_READ or (FAccess and (KEY_WOW64_32KEY or KEY_WOW64_64KEY)));
  Result := H <> 0;
  if Result then
    StoreClose(H, False);
end;

function TRegistry.DeleteKey(const Key: string): Boolean;
var
  Path: string;
begin
  Path := FullPath(Key);
  Result := (Path <> '') and StoreDelete(FRootKey, Path, FAccess);
end;

function TRegistry.HasSubKeys: Boolean;
var
  S: string;
begin
  Result := (FCurrentKey <> 0) and StoreKeyName(FCurrentKey, 0, S);
end;

procedure TRegistry.GetKeyNames(Strings: TStrings);
var
  S: string;
  I: Integer;
begin
  Strings.Clear;
  I := 0;
  while (FCurrentKey <> 0) and StoreKeyName(FCurrentKey, I, S) do
  begin
    Strings.Add(S);
    Inc(I);
  end;
end;

procedure TRegistry.GetValueNames(Strings: TStrings);
var
  S: string;
  I: Integer;
begin
  Strings.Clear;
  I := 0;
  while (FCurrentKey <> 0) and StoreValueName(FCurrentKey, I, S) do
  begin
    Strings.Add(S);
    Inc(I);
  end;
end;

function TRegistry.GetKeyInfo(var Value: TRegKeyInfo): Boolean;
var
  L: TStringList;
  I, N: Integer;
begin
  FillChar(Value, SizeOf(Value), 0);
  Result := FCurrentKey <> 0;
  if not Result then
    Exit;
  L := TStringList.Create;
  try
    GetKeyNames(L);
    Value.NumSubKeys := L.Count;
    for I := 0 to L.Count - 1 do
      if Length(L[I]) > Value.MaxSubKeyLen then
        Value.MaxSubKeyLen := Length(L[I]);
    GetValueNames(L);
    Value.NumValues := L.Count;
    for I := 0 to L.Count - 1 do
    begin
      if Length(L[I]) > Value.MaxValueLen then
        Value.MaxValueLen := Length(L[I]);
      N := GetDataSize(L[I]);
      if N > Value.MaxDataLen then
        Value.MaxDataLen := N;
    end;
  finally
    L.Free;
  end;
end;

function TRegistry.ValueExists(const Name: string): Boolean;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  Result := (FCurrentKey <> 0) and StoreGet(FCurrentKey, Name, Kind, Data);
end;

function TRegistry.DeleteValue(const Name: string): Boolean;
begin
  Result := (FCurrentKey <> 0) and StoreRemove(FCurrentKey, Name);
end;

procedure TRegistry.RenameValue(const OldName, NewName: string);
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  if (FCurrentKey = 0) or ValueExists(NewName) or not StoreGet(FCurrentKey, OldName, Kind, Data) then
    Exit;
  PutData(NewName, Kind, Data);
  DeleteValue(OldName);
end;

{ what is in a key, in another }
procedure CopyKey(Source, Dest: HKEY; Access: LongWord);
var
  I: Integer;
  S: string;
  Kind: TRegDataType;
  Data: TBytes;
  A, B: HKEY;
begin
  I := 0;
  while StoreValueName(Source, I, S) do
  begin
    if StoreGet(Source, S, Kind, Data) then
      StorePut(Dest, S, Kind, Data);
    Inc(I);
  end;
  I := 0;
  while StoreKeyName(Source, I, S) do
  begin
    A := StoreOpen(Source, S, False, KEY_READ);
    B := StoreOpen(Dest, S, True, Access);
    if (A <> 0) and (B <> 0) then
      CopyKey(A, B, Access);
    if A <> 0 then
      StoreClose(A, False);
    if B <> 0 then
      StoreClose(B, False);
    Inc(I);
  end;
end;

procedure TRegistry.MoveKey(const OldName, NewName: string; Delete: Boolean);
var
  A, B: HKEY;
begin
  if not KeyExists(OldName) or KeyExists(NewName) then
    Exit;
  A := StoreOpen(FRootKey, FullPath(OldName), False, KEY_READ);
  B := StoreOpen(FRootKey, FullPath(NewName), True, FAccess);
  if (A <> 0) and (B <> 0) then
    CopyKey(A, B, FAccess);
  if A <> 0 then
    StoreClose(A, False);
  if B <> 0 then
    StoreClose(B, False);
  if Delete and (A <> 0) and (B <> 0) then
    DeleteKey(OldName);
end;

{ ---- values }

procedure TRegistry.GetData(const Name: string; out Kind: TRegDataType; out Data: TBytes);
begin
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, Name, Kind, Data) then
    raise ERegistryException.CreateFmt('Failed to get data for ''%s''', [Name]);
end;

procedure TRegistry.PutData(const Name: string; Kind: TRegDataType; const Data: TBytes);
begin
  if (FCurrentKey = 0) or not StorePut(FCurrentKey, Name, Kind, Data) then
    raise ERegistryException.CreateFmt('Failed to set data for ''%s''', [Name]);
end;

procedure WrongType(const Name: string);
begin
  raise ERegistryException.CreateFmt('Invalid data type for ''%s''', [Name]);
end;

{ eight bytes: a Double, a Currency }
procedure TRegistry.GetFixed(const Name: string; out Value; Size: Integer);
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  GetData(Name, Kind, Data);
  if (Kind <> rdBinary) or (Length(Data) <> Size) then
    WrongType(Name);
  Move(Data[0], Value, Size);
end;

procedure TRegistry.PutFixed(const Name: string; const Value; Size: Integer);
var
  Data: TBytes;
begin
  SetLength(Data, Size);
  if Size > 0 then
    Move(Value, Data[0], Size);
  PutData(Name, rdBinary, Data);
end;

function TextOf(const Data: TBytes): string;
begin
  SetLength(Result, Length(Data));
  if Length(Data) > 0 then
    Move(Data[0], Result[1], Length(Data));
end;

function BytesOfText(const S: string): TBytes;
begin
  SetLength(Result, Length(S));
  if S <> '' then
    Move(S[1], Result[0], Length(S));
end;

function TRegistry.GetDataType(const ValueName: string): TRegDataType;
var
  Data: TBytes;
begin
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, ValueName, Result, Data) then
    Result := rdUnknown;
end;

{ a text's with the zero at its end; -1: no such value }
function TRegistry.GetDataSize(const ValueName: string): Integer;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  Result := -1;
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, ValueName, Kind, Data) then
    Exit;
  Result := Length(Data);
  if Kind in [rdString, rdExpandString, rdMultiString] then
    Inc(Result);
end;

function TRegistry.GetDataInfo(const ValueName: string; var Value: TRegDataInfo): Boolean;
begin
  Value.DataSize := GetDataSize(ValueName);
  Value.RegData := GetDataType(ValueName);
  Result := Value.DataSize >= 0;
  if not Result then
    Value.DataSize := 0;
end;

{ as RegEdit shows it }
function TRegistry.GetDataAsString(const ValueName: string; PrefixType: Boolean = False): string;
var
  Kind: TRegDataType;
  Data: TBytes;
  I: Integer;
  L: LongWord;
  Q: QWord;
begin
  Result := '';
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, ValueName, Kind, Data) then
    Exit;
  case Kind of
    rdString: Result := TextOf(Data);
    rdExpandString:
      begin
        Result := TextOf(Data);
        if PrefixType then
          Result := 'exp:' + Result;
      end;
    rdMultiString:
      begin
        Result := StringReplace(TextOf(Data), #0, ' ', [rfReplaceAll]);
        if PrefixType then
          Result := 'multi:' + Result;
      end;
    rdInteger:
      begin
        Move(Data[0], L, 4);
        if PrefixType then
          Result := 'dword:' + LowerCase(IntToHex(L, 8))
        else
          Result := IntToStr(Integer(L));
      end;
    rdInt64:
      begin
        Move(Data[0], Q, 8);
        Result := IntToStr(Int64(Q));
        if PrefixType then
          Result := 'qword:' + LowerCase(IntToHex(Int64(Q), 16));
      end;
  else
    for I := 0 to High(Data) do
    begin
      if I > 0 then
        Result := Result + ',';
      Result := Result + LowerCase(IntToHex(Data[I], 2));
    end;
    if PrefixType then
      Result := 'hex:' + Result;
  end;
end;

function TRegistry.ReadString(const Name: string): string;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  Result := '';
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, Name, Kind, Data) then
    Exit;
  if not (Kind in [rdString, rdExpandString]) then
    WrongType(Name);
  Result := TextOf(Data);
end;

procedure TRegistry.WriteString(const Name, Value: string);
begin
  PutData(Name, rdString, BytesOfText(Value));
end;

procedure TRegistry.WriteExpandString(const Name, Value: string);
begin
  PutData(Name, rdExpandString, BytesOfText(Value));
end;

procedure TRegistry.ReadStringList(const Name: string; AList: TStrings);
var
  Kind: TRegDataType;
  Data: TBytes;
  S: string;
  P: Integer;
begin
  AList.Clear;
  if (FCurrentKey = 0) or not StoreGet(FCurrentKey, Name, Kind, Data) then
    Exit;
  if Kind <> rdMultiString then
    WrongType(Name);
  S := TextOf(Data);
  while S <> '' do
  begin
    P := Pos(#0, S);
    if P = 0 then
      P := Length(S) + 1;
    AList.Add(Copy(S, 1, P - 1));
    Delete(S, 1, P);
  end;
end;

procedure TRegistry.WriteStringList(const Name: string; List: TStrings);
var
  I: Integer;
  S: string;
begin
  S := '';
  for I := 0 to List.Count - 1 do
    { (an empty one would end the list) }
    if List[I] <> '' then
      S := S + List[I] + #0;
  PutData(Name, rdMultiString, BytesOfText(S));
end;

function TRegistry.ReadInteger(const Name: string): Integer;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  GetData(Name, Kind, Data);
  if (Kind <> rdInteger) or (Length(Data) <> 4) then
    WrongType(Name);
  Move(Data[0], Result, 4);
end;

procedure TRegistry.WriteInteger(const Name: string; Value: Integer);
var
  Data: TBytes;
begin
  SetLength(Data, 4);
  Move(Value, Data[0], 4);
  PutData(Name, rdInteger, Data);
end;

function TRegistry.ReadInt64(const Name: string): Int64;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  GetData(Name, Kind, Data);
  if (Kind <> rdInt64) or (Length(Data) <> 8) then
    WrongType(Name);
  Move(Data[0], Result, 8);
end;

procedure TRegistry.WriteInt64(const Name: string; Value: Int64);
var
  Data: TBytes;
begin
  SetLength(Data, 8);
  Move(Value, Data[0], 8);
  PutData(Name, rdInt64, Data);
end;

function TRegistry.ReadBool(const Name: string): Boolean;
begin
  Result := ReadInteger(Name) <> 0;
end;

procedure TRegistry.WriteBool(const Name: string; Value: Boolean);
begin
  WriteInteger(Name, Ord(Value));
end;

function TRegistry.ReadFloat(const Name: string): Double;
begin
  GetFixed(Name, Result, SizeOf(Double));
end;

procedure TRegistry.WriteFloat(const Name: string; Value: Double);
begin
  PutFixed(Name, Value, SizeOf(Double));
end;

{ (Delphi's Currency: ten-thousandths, eight bytes) }
function TRegistry.ReadCurrency(const Name: string): Currency;
var
  N: Int64;
begin
  GetFixed(Name, N, SizeOf(N));
  Result := N / 10000;
end;

procedure TRegistry.WriteCurrency(const Name: string; Value: Currency);
var
  N: Int64;
begin
  N := Round(Value * 10000);
  PutFixed(Name, N, SizeOf(N));
end;

function TRegistry.ReadDateTime(const Name: string): TDateTime;
var
  D: Double;
begin
  GetFixed(Name, D, SizeOf(Double));
  Result := D;
end;

procedure TRegistry.WriteDateTime(const Name: string; Value: TDateTime);
var
  D: Double;
begin
  D := Value;
  PutFixed(Name, D, SizeOf(Double));
end;

function TRegistry.ReadDate(const Name: string): TDateTime;
begin
  Result := Int(ReadDateTime(Name));
end;

procedure TRegistry.WriteDate(const Name: string; Value: TDateTime);
begin
  WriteDateTime(Name, Value);
end;

function TRegistry.ReadTime(const Name: string): TDateTime;
begin
  Result := Frac(ReadDateTime(Name));
end;

procedure TRegistry.WriteTime(const Name: string; Value: TDateTime);
begin
  WriteDateTime(Name, Value);
end;

function TRegistry.ReadBinaryData(const Name: string; var Buffer; BufSize: Integer): Integer;
var
  Kind: TRegDataType;
  Data: TBytes;
begin
  GetData(Name, Kind, Data);
  if (Kind <> rdBinary) and (Kind <> rdUnknown) then
    WrongType(Name);
  Result := Length(Data);
  if Result > BufSize then
    raise ERegistryException.CreateFmt('Failed to get data for ''%s''', [Name]);
  if Result > 0 then
    Move(Data[0], Buffer, Result);
end;

procedure TRegistry.WriteBinaryData(const Name: string; const Buffer; BufSize: Integer);
begin
  PutFixed(Name, Buffer, BufSize);
end;

{ TRegIniFile }

constructor TRegIniFile.Create(const FileName: string);
begin
  Create(FileName, KEY_ALL_ACCESS);
end;

constructor TRegIniFile.Create(const FileName: string; AAccess: LongWord);
begin
  inherited Create(AAccess);
  FFileName := FileName;
  if FileName <> '' then
    OpenKey(FileName, AAccess and $2 <> 0);
end;

{ the section's key in place of the file's, till CloseSection }
function TRegIniFile.OpenSection(const Section: string; CanCreate: Boolean; out Old: HKEY; out OldPath: string): Boolean;
var
  Path: string;
  H: HKEY;
begin
  Old := FCurrentKey;
  OldPath := FCurrentPath;
  Path := FullPath(Section);
  if CanCreate then
    H := StoreOpen(FRootKey, Path, True, FAccess)
  else
    H := StoreOpen(FRootKey, Path, False, KEY_READ);
  Result := H <> 0;
  if Result then
  begin
    FCurrentKey := H;
    FCurrentPath := Path;
  end;
end;

procedure TRegIniFile.CloseSection(Old: HKEY; const OldPath: string);
begin
  StoreClose(FCurrentKey, FNotLazy);
  FCurrentKey := Old;
  FCurrentPath := OldPath;
end;

function TRegIniFile.ReadString(const Section, Ident, Default: string): string;
var
  Old: HKEY;
  Path: string;
begin
  Result := Default;
  if not OpenSection(Section, False, Old, Path) then
    Exit;
  try
    if ValueExists(Ident) then
      Result := GetDataAsString(Ident);
  finally
    CloseSection(Old, Path);
  end;
end;

procedure TRegIniFile.WriteString(const Section, Ident, Value: string);
var
  Old: HKEY;
  Path: string;
begin
  if not OpenSection(Section, True, Old, Path) then
    raise ERegistryException.CreateFmt('Failed to create key %s', [Section]);
  try
    inherited WriteString(Ident, Value);
  finally
    CloseSection(Old, Path);
  end;
end;

function TRegIniFile.ReadInteger(const Section, Ident: string; Default: Integer): Integer;
begin
  Result := StrToIntDef(ReadString(Section, Ident, ''), Default);
end;

procedure TRegIniFile.WriteInteger(const Section, Ident: string; Value: Integer);
begin
  WriteString(Section, Ident, IntToStr(Value));
end;

function TRegIniFile.ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
begin
  Result := ReadInteger(Section, Ident, Ord(Default)) <> 0;
end;

procedure TRegIniFile.WriteBool(const Section, Ident: string; Value: Boolean);
begin
  WriteInteger(Section, Ident, Ord(Value));
end;

procedure TRegIniFile.ReadSection(const Section: string; Strings: TStrings);
var
  Old: HKEY;
  Path: string;
begin
  Strings.Clear;
  if not OpenSection(Section, False, Old, Path) then
    Exit;
  try
    GetValueNames(Strings);
  finally
    CloseSection(Old, Path);
  end;
end;

procedure TRegIniFile.ReadSections(Strings: TStrings);
begin
  GetKeyNames(Strings);
end;

procedure TRegIniFile.ReadSectionValues(const Section: string; Strings: TStrings);
var
  L: TStringList;
  I: Integer;
begin
  Strings.Clear;
  L := TStringList.Create;
  try
    ReadSection(Section, L);
    for I := 0 to L.Count - 1 do
      Strings.Add(L[I] + '=' + ReadString(Section, L[I], ''));
  finally
    L.Free;
  end;
end;

procedure TRegIniFile.EraseSection(const Section: string);
begin
  inherited DeleteKey(Section);
end;

procedure TRegIniFile.DeleteKey(const Section, Ident: string);
var
  Old: HKEY;
  Path: string;
begin
  if not KeyExists(Section) or not OpenSection(Section, True, Old, Path) then
    Exit;
  try
    DeleteValue(Ident);
  finally
    CloseSection(Old, Path);
  end;
end;

{ TRegistryIniFile }

procedure TRegistryIniFile.LoadFile;
begin
end;

constructor TRegistryIniFile.Create(const FileName: string);
begin
  Create(FileName, KEY_ALL_ACCESS);
end;

constructor TRegistryIniFile.Create(const FileName: string; AAccess: LongWord);
begin
  inherited Create(FileName);
  FRegIniFile := TRegIniFile.Create(FileName, AAccess);
end;

destructor TRegistryIniFile.Destroy;
begin
  FRegIniFile.Free;
  inherited Destroy;
end;

function TRegistryIniFile.SectionExists(const Section: string): Boolean;
begin
  Result := FRegIniFile.KeyExists(Section);
end;

function TRegistryIniFile.ValueExists(const Section, Ident: string): Boolean;
var
  L: TStringList;
begin
  L := TStringList.Create;
  try
    FRegIniFile.ReadSection(Section, L);
    Result := L.IndexOf(Ident) >= 0;
  finally
    L.Free;
  end;
end;

function TRegistryIniFile.ReadString(const Section, Ident, Default: string): string;
begin
  Result := FRegIniFile.ReadString(Section, Ident, Default);
end;

procedure TRegistryIniFile.WriteString(const Section, Ident, Value: string);
begin
  FRegIniFile.WriteString(Section, Ident, Value);
end;

function TRegistryIniFile.ReadInteger(const Section, Ident: string; Default: Integer): Integer;
begin
  Result := FRegIniFile.ReadInteger(Section, Ident, Default);
end;

procedure TRegistryIniFile.WriteInteger(const Section, Ident: string; Value: Integer);
begin
  FRegIniFile.WriteInteger(Section, Ident, Value);
end;

function TRegistryIniFile.ReadBool(const Section, Ident: string; Default: Boolean): Boolean;
begin
  Result := FRegIniFile.ReadBool(Section, Ident, Default);
end;

procedure TRegistryIniFile.WriteBool(const Section, Ident: string; Value: Boolean);
begin
  FRegIniFile.WriteBool(Section, Ident, Value);
end;

procedure TRegistryIniFile.ReadSection(const Section: string; Strings: TStrings);
begin
  FRegIniFile.ReadSection(Section, Strings);
end;

procedure TRegistryIniFile.ReadSections(Strings: TStrings);
begin
  FRegIniFile.ReadSections(Strings);
end;

procedure TRegistryIniFile.ReadSectionValues(const Section: string; Strings: TStrings);
begin
  FRegIniFile.ReadSectionValues(Section, Strings);
end;

procedure TRegistryIniFile.EraseSection(const Section: string);
begin
  FRegIniFile.EraseSection(Section);
end;

procedure TRegistryIniFile.DeleteKey(const Section, Ident: string);
begin
  FRegIniFile.DeleteKey(Section, Ident);
end;

procedure TRegistryIniFile.UpdateFile;
begin
  { (it is there already) }
end;

{$IFNDEF WINDOWS}
finalization
  StoreDone;
{$ENDIF}

end.
