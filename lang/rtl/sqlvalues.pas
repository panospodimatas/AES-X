unit SQLValues;
{ gxPascal's own: what SQLDB's connections to database servers have in common. Each of them uses the client
  library of its database, which is loaded when the connection is opened (TClientLibrary), and gets most
  values as texts (TextToField). }

{$MODE DELPHI}
{$H+}

interface

uses
  Classes, SysUtils, DB, BufDataset;

type
  { A database's client library. Load and Release count: the first loads it, the last lets it go }
  TClientLibrary = class
  private
    FHandle: Pointer;
    FCount: Integer;
    FWhat, FLoadedName: string;
    FNames, FFolders: array of string;
    FLock: TRTLCriticalSection;
    FOnLoad, FOnUnload: TNotifyEvent;
    function Open(const AName: string): Boolean;
    procedure OpenInstalled;
  public
    { AWhat: the database's name, for messages. ANames: the files that it can be. AFolders: where it is on
      Windows when it is installed but not on the PATH, such as 'MariaDB*\lib' in Program Files, or
      '%ORACLE_HOME%\bin' }
    constructor Create(const AWhat: string; const ANames, AFolders: array of string);
    destructor Destroy; override;
    { How many use it now. AName: this file and no other }
    function Load(const AName: string = ''): Integer;
    procedure Release;
    { A function of the library's. Without Needed nil when it has none of that name }
    function Find(const AName: string; Needed: Boolean = True): Pointer;
    function DefaultName: string;
    property LoadedName: string read FLoadedName;
    { Right after it has been loaded: the time to Find }
    property OnLoad: TNotifyEvent read FOnLoad write FOnLoad;
    property OnUnload: TNotifyEvent read FOnUnload write FOnUnload;
  end;

{ A value that the server gave as a text ('2026-12-31 23:59:59', '-1.5') as the field's. False: it can't be
  one. CreateBlob: it is a blob, LoadBlobIntoBuffer's to read }
function TextToField(P: PChar; L: Integer; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
  Boolean;
procedure BytesToBlob(P: Pointer; L: Integer; ABlobBuf: PBufBlobField);

function TextToDate(const S: string): TDateTime;
function TextToTime(const S: string): TDateTime;
function TextToDateTime(const S: string): TDateTime;

{ The shortest text that gives V again }
function FloatToText(V: Double): string;
{ 'yyyy-mm-dd hh:nn:ss', with thousandths only when there are some }
function DateTimeToText(V: TDateTime): string;
{ Hours over 23, and times before 0, as they are; over a year it is a date and a time: only the time }
function TimeToText(V: TDateTime): string;
function BytesToHex(const S: string): string;
{ A parameter's value as a server reads it, without quotes; bytes as they are }
function ParamToText(Param: TParam): string;
{ S with Values where ParseSQL (psSimulated) put Mark and a parameter's number, from 1 }
function WithValues(const S, Mark: string; const Values: array of string): string;

{ The field definition for a column. What is too long for a string is a memo }
procedure AddColumn(FieldDefs: TFieldDefs; const AName: string; T: TFieldType; Size, Precision: Integer;
  Required: Boolean);

implementation

uses
  DBConst, FmtBCD, DateUtils;

const
  SCannotLoad = 'Can''t load the client library of %s ("%s"). Please check your installation.';
  SOtherLibrary = 'The client library of %s is loaded already, from "%s"';
  SNoFunction = 'The client library of %s ("%s") has no %s';
  { more characters than this are a memo }
  LongestString = 8192;

function np_dl_open(const Name: AnsiString): Pointer; external;
function np_dl_sym(Lib: Pointer; const Name: AnsiString): Pointer; external;
function np_dl_close(Lib: Pointer): LongInt; external;

{ --- the library --- }

constructor TClientLibrary.Create(const AWhat: string; const ANames, AFolders: array of string);
var
  I: Integer;
begin
  inherited Create;
  FWhat := AWhat;
  SetLength(FNames, Length(ANames));
  for I := 0 to High(ANames) do
    FNames[I] := ANames[I];
  SetLength(FFolders, Length(AFolders));
  for I := 0 to High(AFolders) do
    FFolders[I] := AFolders[I];
  InitCriticalSection(FLock);
end;

destructor TClientLibrary.Destroy;
begin
  if FHandle <> nil then
    np_dl_close(FHandle);
  DoneCriticalSection(FLock);
  inherited Destroy;
end;

function TClientLibrary.DefaultName: string;
begin
  Result := FNames[0];
end;

function TClientLibrary.Open(const AName: string): Boolean;
begin
  FHandle := np_dl_open(AName);
  Result := FHandle <> nil;
  if Result then
    FLoadedName := AName;
end;

{ The newest one that is installed in Program Files }
procedure TClientLibrary.OpenInstalled;
{$IFDEF WINDOWS}
var
  I, P: Integer;

  { Base's folders that fit Rest, whose parts can have a * each; the last ones first }
  procedure Look(const Base, Rest: string);
  var
    P, K, N: Integer;
    Part: string;
    Found: TStringList;
    S: TSearchRec;
  begin
    if Rest = '' then
    begin
      for N := 0 to High(FNames) do
        if (FHandle = nil) and FileExists(Base + '\' + FNames[N]) then
          Open(Base + '\' + FNames[N]);
      Exit;
    end;
    P := Pos('\', Rest + '\');
    Part := Copy(Rest, 1, P - 1);
    if Pos('*', Part) = 0 then
    begin
      Look(Base + '\' + Part, Copy(Rest, P + 1, MaxInt));
      Exit;
    end;
    Found := TStringList.Create;
    try
      if FindFirst(Base + '\' + Part, faDirectory, S) = 0 then
        repeat
          if (S.Attr and faDirectory <> 0) and (S.Name <> '.') and (S.Name <> '..') then
            Found.Add(S.Name);
        until FindNext(S) <> 0;
      FindClose(S);
      Found.Sort;
      for K := Found.Count - 1 downto 0 do
        if FHandle = nil then
          Look(Base + '\' + Found[K], Copy(Rest, P + 1, MaxInt));
    finally
      Found.Free;
    end;
  end;

begin
  for I := 0 to High(FFolders) do
    if (FHandle = nil) and (Copy(FFolders[I], 1, 1) = '%') then
    begin
      P := Pos('%\', FFolders[I]);
      if GetEnvironmentVariable(Copy(FFolders[I], 2, P - 2)) <> '' then
        Look(GetEnvironmentVariable(Copy(FFolders[I], 2, P - 2)), Copy(FFolders[I], P + 2, MaxInt));
    end
    else if FHandle = nil then
      Look(GetEnvironmentVariable('ProgramFiles'), FFolders[I]);
end;
{$ELSE}
begin
end;
{$ENDIF}

function TClientLibrary.Load(const AName: string): Integer;
var
  I: Integer;
  Wanted: string;
begin
  EnterCriticalSection(FLock);
  try
    if FCount = 0 then
    begin
      if AName <> '' then
        Open(AName)
      else
      begin
        for I := 0 to High(FNames) do
          if FHandle = nil then
            Open(FNames[I]);
        if FHandle = nil then
          OpenInstalled;
      end;
      if FHandle = nil then
      begin
        Wanted := AName;
        if Wanted = '' then
          Wanted := FNames[0];
        raise EInOutError.CreateFmt(SCannotLoad, [FWhat, Wanted]);
      end;
      try
        if Assigned(FOnLoad) then
          FOnLoad(Self);
      except
        np_dl_close(FHandle);
        FHandle := nil;
        raise;
      end;
    end
    else if (AName <> '') and (AName <> FLoadedName) then
      raise EInOutError.CreateFmt(SOtherLibrary, [FWhat, FLoadedName]);
    Inc(FCount);
    Result := FCount;
  finally
    LeaveCriticalSection(FLock);
  end;
end;

procedure TClientLibrary.Release;
begin
  EnterCriticalSection(FLock);
  try
    if FCount > 0 then
      Dec(FCount);
    if (FCount = 0) and (FHandle <> nil) then
    begin
      if Assigned(FOnUnload) then
        FOnUnload(Self);
      np_dl_close(FHandle);
      FHandle := nil;
      FLoadedName := '';
    end;
  finally
    LeaveCriticalSection(FLock);
  end;
end;

function TClientLibrary.Find(const AName: string; Needed: Boolean): Pointer;
begin
  Result := np_dl_sym(FHandle, AName);
  if (Result = nil) and Needed then
    raise EInOutError.CreateFmt(SNoFunction, [FWhat, FLoadedName, AName]);
end;

{ --- texts of dates and numbers --- }

{ The numbers in S from P on, up to N of them, between what isn't a digit; how many there were }
function ReadNumbers(const S: string; P: Integer; out V: array of Integer): Integer;
var
  I: Integer;
begin
  for I := 0 to High(V) do
    V[I] := 0;
  Result := 0;
  while (P <= Length(S)) and (Result <= High(V)) do
  begin
    if not (S[P] in ['0'..'9']) then
      Break;
    while (P <= Length(S)) and (S[P] in ['0'..'9']) do
    begin
      if V[Result] < 100000000 then
        V[Result] := V[Result] * 10 + Ord(S[P]) - Ord('0');
      Inc(P);
    end;
    Inc(Result);
    Inc(P);
  end;
end;

function TextToDate(const S: string): TDateTime;
var
  V: array[0..2] of Integer;
begin
  { (MySQL's 0000-00-00 is none) }
  if (ReadNumbers(S, 1, V) < 3) or not TryEncodeDate(V[0], V[1], V[2], Result) then
    Result := 0;
end;

function TextToTime(const S: string): TDateTime;
var
  V: array[0..2] of Integer;
  P, Scale, Frac: Integer;
  Minus: Boolean;
begin
  Minus := (S <> '') and (S[1] = '-');
  P := 1;
  if Minus then
    P := 2;
  ReadNumbers(S, P, V);
  Frac := 0;
  P := Pos('.', S);
  if P > 0 then
  begin
    Scale := 100;
    while (P < Length(S)) and (S[P + 1] in ['0'..'9']) do
    begin
      Inc(P);
      Frac := Frac + (Ord(S[P]) - Ord('0')) * Scale;
      Scale := Scale div 10;
    end;
  end;
  Result := ((V[0] * 60.0 + V[1]) * 60000.0 + V[2] * 1000.0 + Frac) / 86400000.0;
  if Minus then
    Result := -Result;
end;

function TextToDateTime(const S: string): TDateTime;
var
  P: Integer;
begin
  P := Pos(' ', S);
  if P = 0 then
    P := Pos('T', S);
  if P > 0 then
    Result := ComposeDateTime(TextToDate(Copy(S, 1, P - 1)), TextToTime(Copy(S, P + 1, MaxInt)))
  else
    Result := TextToDate(S);
end;

function FloatToText(V: Double): string;
var
  F: TFormatSettings;
  Back: Double;
  Code: Integer;
begin
  F := FormatSettings;
  F.DecimalSeparator := '.';
  F.ThousandSeparator := #0;
  Result := FloatToStrF(V, ffGeneral, 15, 0, F);
  Val(Result, Back, Code);
  if (Code = 0) and (Back = V) then
    Exit;
  Result := FloatToStrF(V, ffGeneral, 17, 0, F);
end;

function DateTimeToText(V: TDateTime): string;
begin
  Result := FormatDateTime('yyyy"-"mm"-"dd hh":"nn":"ss', V);
  if MilliSecondOf(V) <> 0 then
    Result := Result + FormatDateTime('"."zzz', V);
end;

function TimeToText(V: TDateTime): string;
var
  N: Int64;
begin
  if Abs(V) > 366 then
    V := Abs(Frac(V));
  N := Round(Abs(V) * 86400000.0);
  Result := Format('%.2d:%.2d:%.2d', [N div 3600000, N div 60000 mod 60, N div 1000 mod 60]);
  if N mod 1000 <> 0 then
    Result := Result + Format('.%.3d', [N mod 1000]);
  if (V < 0) and (N > 0) then
    Result := '-' + Result;
end;

function BytesToHex(const S: string): string;
const
  Digits: array[0..15] of Char = '0123456789ABCDEF';
var
  I: Integer;
begin
  SetLength(Result, Length(S) * 2);
  for I := 1 to Length(S) do
  begin
    Result[I * 2 - 1] := Digits[Ord(S[I]) shr 4];
    Result[I * 2] := Digits[Ord(S[I]) and 15];
  end;
end;

function ParamToText(Param: TParam): string;
var
  F: TFormatSettings;
begin
  case Param.DataType of
    ftBoolean: Result := IntToStr(Ord(Param.AsBoolean));
    ftDate: Result := Copy(DateTimeToText(Param.AsDateTime), 1, 10);
    ftDateTime, ftTimeStamp: Result := DateTimeToText(Param.AsDateTime);
    ftTime: Result := TimeToText(Param.AsDateTime);
    ftFloat: Result := FloatToText(Param.AsFloat);
    ftCurrency, ftBCD:
      begin
        F := FormatSettings;
        F.DecimalSeparator := '.';
        Result := CurrToStr(Param.AsCurrency, F);
      end;
    ftFMTBcd: Result := StringReplace(Param.AsString, FormatSettings.DecimalSeparator, '.', []);
    ftString, ftFixedChar, ftMemo, ftWideString, ftFixedWideChar, ftWideMemo: Result := Param.AsUTF8String;
  else
    Result := Param.AsString;
  end;
end;

function WithValues(const S, Mark: string; const Values: array of string): string;
var
  B: TStringBuilder;
  I, Start, N, L: Integer;
begin
  B := TStringBuilder.Create;
  try
    I := 1;
    Start := 1;
    L := Length(Mark);
    while I <= Length(S) do
    begin
      if (S[I] <> Mark[1]) or (Copy(S, I, L) <> Mark) then
      begin
        Inc(I);
        Continue;
      end;
      B.Append(Copy(S, Start, I - Start));
      Inc(I, L);
      N := 0;
      while (I <= Length(S)) and (S[I] in ['0'..'9']) do
      begin
        N := N * 10 + Ord(S[I]) - Ord('0');
        Inc(I);
      end;
      B.Append(Values[N - 1]);
      Start := I;
    end;
    B.Append(Copy(S, Start, MaxInt));
    Result := B.ToString;
  finally
    B.Free;
  end;
end;

{ --- values --- }

procedure BytesToBlob(P: Pointer; L: Integer; ABlobBuf: PBufBlobField);
var
  B: PBlobBuffer;
begin
  B := ABlobBuf^.BlobBuffer;
  ReallocMem(B^.Buffer, L);
  if L > 0 then
    Move(P^, B^.Buffer^, L);
  B^.Size := L;
end;

{ Not more than Most bytes, and none of half a character }
procedure TextToString(P: PChar; L, Most: Integer; Buffer: PChar);
begin
  if L > Most then
  begin
    L := Most;
    while (L > 0) and (Ord(P[L]) and $C0 = $80) do
      Dec(L);
  end;
  if L > 0 then
    Move(P^, Buffer^, L);
  Buffer[L] := #0;
end;

function TextToField(P: PChar; L: Integer; FieldDef: TFieldDef; Buffer: Pointer; out CreateBlob: Boolean):
  Boolean;
var
  S: string;
  W: UTF8String;
  N: Int64;
  D: Double;
  B: TBCD;
  C: Currency;
  F: TFormatSettings;
  Code, I: Integer;
  Wide: PWord;
  U: TBytes;
begin
  Result := True;
  CreateBlob := False;
  case FieldDef.DataType of
    ftMemo, ftWideMemo, ftBlob, ftGraphic:
      begin
        CreateBlob := True;
        Exit;
      end;
    ftString, ftFixedChar, ftGuid:
      begin
        TextToString(P, L, FieldDef.Size * FieldDef.CharSize, Buffer);
        Exit;
      end;
    ftBytes, ftVarBytes:
      begin
        if L > FieldDef.Size then
          L := FieldDef.Size;
        if FieldDef.DataType = ftVarBytes then
        begin
          PWord(Buffer)^ := L;
          Inc(PByte(Buffer), 2);
        end;
        if L > 0 then
          Move(P^, Buffer^, L);
        Exit;
      end;
  end;
  SetString(S, P, L);
  case FieldDef.DataType of
    ftWideString, ftFixedWideChar:
      begin
        W := S;
        U := TEncoding.Unicode.GetBytes(W);
        I := Length(U) div 2;
        if I > FieldDef.Size then
          I := FieldDef.Size;
        if I > 0 then
          Move(U[0], Buffer^, I * 2);
        Wide := PWord(Buffer);
        Wide[I] := 0;
      end;
    ftInteger, ftAutoInc, ftSmallint, ftWord, ftLargeint:
      begin
        Val(S, N, Code);
        if Code <> 0 then
        begin
          { '12.0', or more than an Int64 holds }
          Val(S, D, Code);
          N := 0;
          if (Code = 0) and (Abs(D) < 9.2E18) then
            N := Trunc(D);
        end;
        case FieldDef.DataType of
          ftSmallint: PSmallInt(Buffer)^ := N;
          ftWord: PWord(Buffer)^ := N;
          ftLargeint: PInt64(Buffer)^ := N;
        else
          PInteger(Buffer)^ := N;
        end;
      end;
    ftBoolean:
      PWordBool(Buffer)^ := (S <> '') and (S[1] in ['1'..'9', 't', 'T', 'y', 'Y', #1]);
    ftFloat:
      begin
        Val(S, D, Code);
        if Code <> 0 then
          D := StrToFloatDef(S, 0);
        PDouble(Buffer)^ := D;
      end;
    ftCurrency, ftBCD:
      begin
        Val(S, D, Code);
        C := D;
        if FieldDef.DataType = ftBCD then
          PCurrency(Buffer)^ := C
        else
          PDouble(Buffer)^ := D;
      end;
    ftFMTBcd:
      begin
        F := FormatSettings;
        F.DecimalSeparator := '.';
        if not TryStrToBCD(S, B, F) then
          B := IntegerToBCD(0);
        PBCD(Buffer)^ := B;
      end;
    ftDate: PDateTime(Buffer)^ := TextToDate(S);
    ftTime: PDateTime(Buffer)^ := TextToTime(S);
    ftDateTime, ftTimeStamp: PDateTime(Buffer)^ := TextToDateTime(S);
  else
    Result := False;
  end;
end;

procedure AddColumn(FieldDefs: TFieldDefs; const AName: string; T: TFieldType; Size, Precision: Integer;
  Required: Boolean);
var
  Name: string;
  I: Integer;
begin
  case T of
    ftString, ftFixedChar, ftBytes, ftVarBytes, ftWideString, ftFixedWideChar, ftGuid:
      begin
        if Size <= 0 then
          Size := 1;
        if Size > LongestString then
        begin
          if T in [ftBytes, ftVarBytes] then
            T := ftBlob
          else if T in [ftWideString, ftFixedWideChar] then
            T := ftWideMemo
          else
            T := ftMemo;
          Size := 0;
        end;
      end;
    ftBCD, ftFMTBcd: ;
  else
    Size := 0;
  end;
  { 'select 1, 1' has two columns of one name }
  Name := AName;
  if Name = '' then
    Name := 'Column' + IntToStr(FieldDefs.Count + 1);
  I := 1;
  while FieldDefs.IndexOf(Name) >= 0 do
  begin
    Name := AName + '_' + IntToStr(I);
    Inc(I);
  end;
  FieldDefs.Add(Name, T, Size, Precision, Required, False, FieldDefs.Count + 1, CP_UTF8);
end;

end.
