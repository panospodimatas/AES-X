unit SysUtils;
{ gxPascal's SysUtils: exceptions for errors, strings and numbers, dates and times, files.
  Numbers and dates follow the system's locale (FormatSettings), as Delphi's do.
  Written from Delphi's and Free Pascal's documentation. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

const
{$IFDEF WINDOWS}
  PathDelim = '\';
  PathSep = ';';
  DriveDelim = ':';
  LineEnding = #13#10;
{$ELSE}
  PathDelim = '/';
  PathSep = ':';
  DriveDelim = '';
  LineEnding = #10;
{$ENDIF}
  sLineBreak = LineEnding;
  HoursPerDay = 24;
  MinsPerHour = 60;
  SecsPerMin = 60;
  MSecsPerSec = 1000;
  MinsPerDay = HoursPerDay * MinsPerHour;
  SecsPerDay = MinsPerDay * SecsPerMin;
  MSecsPerDay = SecsPerDay * MSecsPerSec;
  { TFileStream's modes }
  fmOpenRead = $0000;
  fmOpenWrite = $0001;
  fmOpenReadWrite = $0002;
  fmShareDenyNone = $0040;
  fmCreate = $FF00;

type
  TDateTime = type Double;
  PDateTime = ^TDateTime;
  TDate = type TDateTime;
  TTime = type TDateTime;
  TSysCharSet = set of Char;
  { memory as bytes or words (a pointer goes beyond the array's own end) }
  TByteArray = array[0..32767] of Byte;
  PByteArray = ^TByteArray;
  TWordArray = array[0..16383] of Word;
  PWordArray = ^TWordArray;
  TReplaceFlag = (rfReplaceAll, rfIgnoreCase);
  TReplaceFlags = set of TReplaceFlag;
  TFloatFormat = (ffGeneral, ffExponent, ffFixed, ffNumber, ffCurrency);
  TProcedure = procedure;
  TBytes = array of Byte;

  TFormatSettings = record
    DecimalSeparator: Char;
    ThousandSeparator: Char;
    CurrencyString: string;
    ShortDateFormat: string;
    LongTimeFormat: string;
    { (after the run time's fields) StrToDate's and StrToTime's }
    DateSeparator: Char;
    TimeSeparator: Char;
    TwoDigitYearCenturyWindow: Word;
    CurrencyFormat, NegCurrFormat, CurrencyDecimals: Byte;
    ListSeparator: Char;
    LongDateFormat, ShortTimeFormat, TimeAMString, TimePMString: string;
  end;

  EConvertError = class(Exception);
  EInOutError = class(Exception)
  public
    ErrorCode: Integer;
  end;
  EIntError = class(Exception);
  EDivByZero = class(EIntError);
  ERangeError = class(EIntError);
  EIntOverflow = class(EIntError);
  EMathError = class(Exception);
  EZeroDivide = class(EMathError);
  EOverflow = class(EMathError);
  EInvalidOp = class(EMathError);
  EOutOfMemory = class(Exception);
  EInvalidPointer = class(Exception);
  EInvalidCast = class(Exception);
  EAccessViolation = class(Exception);
  EAbstractError = class(Exception);
  EIntfCastError = class(Exception);
  EAssertionFailed = class(Exception);
  EOSError = class(Exception)
  public
    ErrorCode: Integer;
  end;
  EArgumentException = class(Exception);
  EArgumentOutOfRangeException = class(EArgumentException);
  EArgumentNilException = class(EArgumentException);
  ENotSupportedException = class(Exception);
  ENotImplemented = class(Exception);
  ENoConstructException = class(Exception);
  EInvalidOpException = class(Exception);
  EOperationCancelled = class(Exception);
  EPathTooLongException = class(EInOutError);
  EDirectoryNotFoundException = class(EInOutError);
  EFileNotFoundException = class(EInOutError);
  EEncodingError = class(Exception);
  { Classes' (Classes names them too) }
  EListError = class(Exception);
  EStringListError = class(EListError);
  EStreamError = class(Exception);
  EFOpenError = class(EStreamError);
  EFCreateError = class(EStreamError);
  EReadError = class(EStreamError);
  EWriteError = class(EStreamError);

var
  FormatSettings: TFormatSettings;
  { Free Pascal's name for it }
  DefaultFormatSettings: TFormatSettings absolute FormatSettings;
  DecimalSeparator: Char;
  ThousandSeparator: Char;

{ Strings }
function Format(const Fmt: string; const Args: array of const): string; overload; external name 'np_format';
function IntToStr(Value: Integer): string; overload;
function IntToStr(Value: Int64): string; overload;
function IntToStr(Value: QWord): string; overload;
function UIntToStr(Value: QWord): string;
function IntToHex(Value: Int64; Digits: Integer): string;
function StrToInt(const S: string): Integer;
function StrToInt64(const S: string): Int64;
function StrToIntDef(const S: string; Default: Integer): Integer;
function StrToInt64Def(const S: string; Default: Int64): Int64;
function TryStrToInt(const S: string; out Value: Integer): Boolean;
function TryStrToInt64(const S: string; out Value: Int64): Boolean;
function FloatToStr(Value: Double): string; overload;
function FloatToStrF(Value: Double; Format: TFloatFormat; Precision, Digits: Integer): string; overload;
function FormatFloat(const Fmt: string; Value: Double): string; overload;
function StrToFloat(const S: string): Double; overload;
function StrToFloatDef(const S: string; const Default: Double): Double; overload;
function TryStrToFloat(const S: string; out Value: Double): Boolean; overload;
function BoolToStr(B: Boolean; UseBoolStrs: Boolean = False): string; overload;
function BoolToStr(B: Boolean; const TrueS, FalseS: string): string; overload;
function StrToBool(const S: string): Boolean;
function StrToBoolDef(const S: string; Default: Boolean): Boolean;
function Trim(const S: string): string;
function TrimLeft(const S: string): string;
function TrimRight(const S: string): string;
function UpperCase(const S: string): string;
function LowerCase(const S: string): string;
function AnsiUpperCase(const S: string): string;
function AnsiLowerCase(const S: string): string;
function CompareStr(const S1, S2: string): Integer;
function CompareText(const S1, S2: string): Integer;
function SameText(const S1, S2: string): Boolean;
function AnsiCompareStr(const S1, S2: string): Integer;
function AnsiCompareText(const S1, S2: string): Integer;
function AnsiSameText(const S1, S2: string): Boolean;
function QuotedStr(const S: string): string;
function AnsiQuotedStr(const S: string; Quote: Char): string;
{ What is between the quotes, two of them as one; S itself when it has none around it }
function AnsiDequotedStr(const S: string; AQuote: Char): string;
function StringReplace(const S, OldPattern, NewPattern: string; Flags: TReplaceFlags): string;
function LastDelimiter(const Delimiters, S: string): Integer;
function IsDelimiter(const Delimiters, S: string; Index: Integer): Boolean;
function AdjustLineBreaks(const S: string): string;
function WrapText(const Line: string; MaxCol: Integer): string;
function IsValidIdent(const Ident: string): Boolean;
function CharInSet(C: Char; const CharSet: TSysCharSet): Boolean;
function StrPas(P: PChar): string;
function StrLen(P: PChar): SizeInt;
function StrEnd(P: PChar): PChar;
function StrMove(Dest, Source: PChar; Count: SizeInt): PChar;
function StrCopy(Dest, Source: PChar): PChar;
function StrECopy(Dest, Source: PChar): PChar;
function StrLCopy(Dest, Source: PChar; MaxLen: SizeInt): PChar;
function StrCat(Dest, Source: PChar): PChar;
function StrLCat(Dest, Source: PChar; MaxLen: SizeInt): PChar;
function StrComp(Str1, Str2: PChar): SizeInt;
function StrIComp(Str1, Str2: PChar): SizeInt;
{ (AnsiCompareStr's and AnsiCompareText's order) }
function AnsiStrComp(S1, S2: PChar): Integer;
function AnsiStrIComp(S1, S2: PChar): Integer;
function AnsiStrLComp(S1, S2: PChar; MaxLen: Cardinal): Integer;
function AnsiStrLIComp(S1, S2: PChar; MaxLen: Cardinal): Integer;
{ Size bytes, all 0 }
function AllocMem(Size: SizeUInt): Pointer;
function StrLComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
function StrLIComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
function StrScan(P: PChar; C: Char): PChar;
function StrRScan(P: PChar; C: Char): PChar;
function StrPos(Str1, Str2: PChar): PChar;
function StrUpper(P: PChar): PChar;
function StrLower(P: PChar): PChar;
function StrAlloc(Size: SizeInt): PChar;
function StrNew(P: PChar): PChar;
function StrPCopy(Dest: PChar; const Source: string): PChar;
function StrPLCopy(Dest: PChar; const Source: string; MaxLen: SizeInt): PChar;
procedure StrDispose(P: PChar);

{ Dates and times: days since 30 December 1899 }
function Now: TDateTime;
{ the minutes to add to the local time for UTC (New York's winter: 300) }
function GetLocalTimeOffset: Integer; external name 'np_utcoffset';
function Date: TDateTime;
function Time: TDateTime;
function EncodeDate(Year, Month, Day: Word): TDateTime;
function EncodeTime(Hour, Min, Sec, MSec: Word): TDateTime;
procedure DecodeDate(const DateTime: TDateTime; out Year, Month, Day: Word);
procedure DecodeTime(const DateTime: TDateTime; out Hour, Min, Sec, MSec: Word);
function DayOfWeek(const DateTime: TDateTime): Integer;
function IsLeapYear(Year: Word): Boolean;
function IncMonth(const DateTime: TDateTime; NumberOfMonths: Integer = 1): TDateTime;
function DateToStr(const DateTime: TDateTime): string; overload;
function TimeToStr(const DateTime: TDateTime): string; overload;
function DateTimeToStr(const DateTime: TDateTime): string; overload;
function FormatDateTime(const Fmt: string; DateTime: TDateTime): string; overload;
function GetTickCount64: QWord;

{ The resources in the program: $R x.res, $R x.rc (their types: Types' RT_RCDATA ...); a name or a type may be a number,
  PChar(5).  On every system; on Windows another module's too.  Instance: HInstance, 0 the same }
function FindResource(Instance: THandle; ResName, ResType: PChar): THandle; cdecl; external name 'np_res_find';
function LoadResource(Instance, Resource: THandle): THandle; cdecl; external name 'np_res_load';
function SizeofResource(Instance, Resource: THandle): LongWord; cdecl; external name 'np_res_size';
function LockResource(ResData: THandle): Pointer; cdecl; external name 'np_res_lock';
function UnlockResource(ResData: THandle): Boolean;
function FreeResource(ResData: THandle): Boolean;
{ a text of its string tables, '' none }
function LoadStr(Ident: Integer): string;
function FmtLoadStr(Ident: Integer; const Args: array of const): string;

{ Files and folders }
function FileExists(const FileName: string): Boolean;
function DirectoryExists(const Directory: string): Boolean;
function DeleteFile(const FileName: string): Boolean;
function RenameFile(const OldName, NewName: string): Boolean;
function CreateDir(const Dir: string): Boolean;
function RemoveDir(const Dir: string): Boolean;
function ForceDirectories(Dir: string): Boolean;
function GetCurrentDir: string;
function ExtractFileName(const FileName: string): string;
function ExtractFilePath(const FileName: string): string;
function ExtractFileDir(const FileName: string): string;
function ExtractFileExt(const FileName: string): string;
function ChangeFileExt(const FileName, Extension: string): string;
function IncludeTrailingPathDelimiter(const S: string): string;
function ExcludeTrailingPathDelimiter(const S: string): string;
function GetEnvironmentVariable(const Name: string): string;
{ the environment's strings, NAME=value, numbered from 1 }
function GetEnvironmentVariableCount: Integer;
function GetEnvironmentString(Index: Integer): string;

{ Others }
{ the program's name, its file's without the extension, and its maker's; or what these two say }
type
  TGetAppNameEvent = function: string;
  TGetVendorNameEvent = function: string;
var
  OnGetApplicationName: TGetAppNameEvent;
  OnGetVendorName: TGetVendorNameEvent;
function ApplicationName: string;
function VendorName: string;
procedure Sleep(Milliseconds: Cardinal);
procedure FreeAndNil(var Obj);
procedure Abort;
procedure RaiseLastOSError; overload;
procedure RaiseLastOSError(LastError: Integer); overload;
function SysErrorMessage(ErrorCode: Integer): string;

{$I sysutilsx.inc}
{$I numhelp.inc}

implementation

uses
  Strings;

var
  { FormatSettings as the program found them }
  SystemSettings: TFormatSettings;

{ the runtime's (nprt, gxrt) }
function np_floattostr(V: Double): string; external;
function np_floattostrf(V: Double; Fmt, Precision, Digits: Integer): string; external;
function np_formatfloat(const Fmt: string; V: Double): string; external;
function np_formatdatetime(const Fmt: string; D: Double): string; external;
function np_trystrtoint64(const S: string; var V: Int64): Integer; external;
function np_trystrtofloat(const S: string; var V: Double): Integer; external;
function np_inttohex(V: Int64; Digits: Integer): string; external;
function np_trim(const S: string; How: Integer): string; external;
function np_comparetext(const A, B: string): Integer; external;
function np_stringreplace(const S, F, T: string; All, IgnoreCase: Integer): string; external;
function np_locchar(Which: Integer): Char; external;
procedure np_formatsettings(FS: Pointer; Dec, Thou: PChar); external;
function np_usesettings(FS: Pointer): Pointer; external;
function np_shortdateformat: string; external;
function np_fileexists(const Name: string; Dir: Integer): Integer; external;
function np_deletefile(const Name: string): Integer; external;
function np_renamefile(const A, B: string): Integer; external;
function np_createdir(const Name: string): Integer; external;
function np_removedir(const Name: string): Integer; external;
function np_getcurrentdir: string; external;
function np_getenv(const Name: string): string; external;
function np_envcount: LongInt; external;
function np_envstr(Index: LongInt): string; external;
procedure np_sleep(Ms: Integer); external;
function np_tickcount: Int64; external;
function np_syserrormessage(Code: Integer): string; external;
procedure np_set_exchook(Hook: Pointer); external;
function gx_timeserial(H, M, S: Integer): Double; external;
function gx_hour(D: Double): SmallInt; external;
function gx_minute(D: Double): SmallInt; external;
function gx_second(D: Double): SmallInt; external;
function gx_formatdt(D: Double; Named: Integer): string; external;

{ The exception for a run-time error or a runtime's error: the runtime raises it }
function MakeExcept(Code: Integer; const Msg: string): Pointer;
var
  E: Exception;
begin
  case Code of
    2..106:
      begin
        E := EInOutError.Create(Msg);
        EInOutError(E).ErrorCode := Code;
      end;
    200: E := EDivByZero.Create(Msg);
    201: E := ERangeError.Create(Msg);
    205: E := EOverflow.Create(Msg);
    207: E := EInvalidOp.Create(Msg);
    208: E := EZeroDivide.Create(Msg);
    203: E := EOutOfMemory.Create(Msg);
    204: E := EInvalidPointer.Create(Msg);
    211: E := EAbstractError.Create(Msg);
    215: E := EIntOverflow.Create(Msg);
    216: E := EAccessViolation.Create(Msg);
    219: E := EInvalidCast.Create(Msg);
    228: E := EIntfCastError.Create(Msg);
    1000: E := EConvertError.Create(Msg);
    1001: E := EListError.Create(Msg);
    1002: E := EStreamError.Create(Msg);
    1003: E := EFOpenError.Create(Msg);
    1004: E := EFCreateError.Create(Msg);
  else
    E := Exception.Create(Msg);
  end;
  Result := E;
end;

function IntToStr(Value: Integer): string;
begin
  Str(Value, Result);
end;

function IntToStr(Value: Int64): string;
begin
  Str(Value, Result);
end;

function IntToStr(Value: QWord): string;
begin
  Result := UIntToStr(Value);
end;

function UIntToStr(Value: QWord): string;
begin
  Str(Value, Result);
end;

function IntToHex(Value: Int64; Digits: Integer): string;
begin
  Result := np_inttohex(Value, Digits);
end;

procedure ConvertError(const S, Kind: string);
begin
  raise EConvertError.Create('''' + S + ''' is not a valid ' + Kind);
end;

function TryStrToInt64(const S: string; out Value: Int64): Boolean;
var
  V: Int64;
begin
  V := 0;
  Result := np_trystrtoint64(S, V) <> 0;
  Value := V;
end;

function TryStrToInt(const S: string; out Value: Integer): Boolean;
var
  V: Int64;
begin
  Result := TryStrToInt64(S, V) and (V >= -2147483648) and (V <= 2147483647);
  if Result then
    Value := V
  else
    Value := 0;
end;

function StrToInt(const S: string): Integer;
begin
  if not TryStrToInt(S, Result) then
    ConvertError(S, 'integer value');
end;

function StrToInt64(const S: string): Int64;
begin
  if not TryStrToInt64(S, Result) then
    ConvertError(S, 'integer value');
end;

function StrToIntDef(const S: string; Default: Integer): Integer;
begin
  if not TryStrToInt(S, Result) then
    Result := Default;
end;

function StrToInt64Def(const S: string; Default: Int64): Int64;
begin
  if not TryStrToInt64(S, Result) then
    Result := Default;
end;

function FloatToStr(Value: Double): string;
begin
  Result := np_floattostr(Value);
end;

function FloatToStrF(Value: Double; Format: TFloatFormat; Precision, Digits: Integer): string;
begin
  if Format = ffCurrency then
    Result := FormatSettings.CurrencyString + np_floattostrf(Value, Ord(ffNumber), Precision, Digits)
  else
    Result := np_floattostrf(Value, Ord(Format), Precision, Digits);
end;

function FormatFloat(const Fmt: string; Value: Double): string;
begin
  Result := np_formatfloat(Fmt, Value);
end;

function TryStrToFloat(const S: string; out Value: Double): Boolean;
var
  V: Double;
begin
  V := 0;
  Result := np_trystrtofloat(S, V) <> 0;
  Value := V;
end;

function StrToFloat(const S: string): Double;
begin
  if not TryStrToFloat(S, Result) then
    ConvertError(S, 'floating point value');
end;

function StrToFloatDef(const S: string; const Default: Double): Double;
begin
  if not TryStrToFloat(S, Result) then
    Result := Default;
end;

function BoolToStr(B: Boolean; const TrueS, FalseS: string): string;
begin
  if B then Result := TrueS else Result := FalseS;
end;

function BoolToStr(B: Boolean; UseBoolStrs: Boolean = False): string;
begin
  if UseBoolStrs then
  begin
    if B then Result := 'True' else Result := 'False';
  end
  else if B then
    Result := '-1'
  else
    Result := '0';
end;

function StrToBoolDef(const S: string; Default: Boolean): Boolean;
var
  I: Int64;
begin
  if SameText(S, 'True') or SameText(S, 'Yes') then
    Result := True
  else if SameText(S, 'False') or SameText(S, 'No') then
    Result := False
  else if TryStrToInt64(S, I) then
    Result := I <> 0
  else
    Result := Default;
end;

function StrToBool(const S: string): Boolean;
begin
  if not (SameText(S, 'True') or SameText(S, 'Yes') or SameText(S, 'False') or SameText(S, 'No') or (StrToInt64Def(S, 1) = StrToInt64Def(S, 2))) then
    ConvertError(S, 'boolean value');
  Result := StrToBoolDef(S, False);
end;

function Trim(const S: string): string;
begin
  Result := np_trim(S, 0);
end;

function TrimLeft(const S: string): string;
begin
  Result := np_trim(S, 1);
end;

function TrimRight(const S: string): string;
begin
  Result := np_trim(S, 2);
end;

function UpperCase(const S: string): string;
begin
  Result := System.UpperCase(S);
end;

function LowerCase(const S: string): string;
begin
  Result := System.LowerCase(S);
end;

function AnsiUpperCase(const S: string): string;
begin
  Result := System.UpperCase(S);
end;

function AnsiLowerCase(const S: string): string;
begin
  Result := System.LowerCase(S);
end;

function CompareStr(const S1, S2: string): Integer;
begin
  if S1 < S2 then
    Result := -1
  else if S1 > S2 then
    Result := 1
  else
    Result := 0;
end;

function CompareText(const S1, S2: string): Integer;
begin
  Result := np_comparetext(S1, S2);
end;

function SameText(const S1, S2: string): Boolean;
begin
  Result := np_comparetext(S1, S2) = 0;
end;

function AnsiCompareStr(const S1, S2: string): Integer;
begin
  Result := CompareStr(S1, S2);
end;

function AnsiCompareText(const S1, S2: string): Integer;
begin
  Result := np_comparetext(S1, S2);
end;

function AnsiSameText(const S1, S2: string): Boolean;
begin
  Result := np_comparetext(S1, S2) = 0;
end;

function AnsiStrComp(S1, S2: PChar): Integer;
begin
  Result := AnsiCompareStr(S1, S2);
end;

function AnsiStrIComp(S1, S2: PChar): Integer;
begin
  Result := AnsiCompareText(S1, S2);
end;

function AnsiStrLComp(S1, S2: PChar; MaxLen: Cardinal): Integer;
begin
  Result := AnsiCompareStr(Copy(string(S1), 1, MaxLen), Copy(string(S2), 1, MaxLen));
end;

function AnsiStrLIComp(S1, S2: PChar; MaxLen: Cardinal): Integer;
begin
  Result := AnsiCompareText(Copy(string(S1), 1, MaxLen), Copy(string(S2), 1, MaxLen));
end;

function AllocMem(Size: SizeUInt): Pointer;
begin
  GetMem(Result, Size);
  FillChar(Result^, Size, 0);
end;

function AnsiDequotedStr(const S: string; AQuote: Char): string;
var
  I: Integer;
begin
  if (Length(S) < 2) or (S[1] <> AQuote) or (S[Length(S)] <> AQuote) then
    Exit(S);
  Result := '';
  I := 2;
  while I < Length(S) do
  begin
    Result := Result + S[I];
    if (S[I] = AQuote) and (S[I + 1] = AQuote) then
      Inc(I);
    Inc(I);
  end;
end;

function AnsiQuotedStr(const S: string; Quote: Char): string;
var
  I: Integer;
begin
  Result := Quote;
  for I := 1 to Length(S) do
  begin
    Result := Result + S[I];
    if S[I] = Quote then
      Result := Result + Quote;
  end;
  Result := Result + Quote;
end;

function QuotedStr(const S: string): string;
begin
  Result := AnsiQuotedStr(S, '''');
end;

function StringReplace(const S, OldPattern, NewPattern: string; Flags: TReplaceFlags): string;
begin
  Result := np_stringreplace(S, OldPattern, NewPattern, Ord(rfReplaceAll in Flags), Ord(rfIgnoreCase in Flags));
end;

function LastDelimiter(const Delimiters, S: string): Integer;
begin
  Result := Length(S);
  while (Result > 0) and (Pos(S[Result], Delimiters) = 0) do
    Dec(Result);
end;

function IsDelimiter(const Delimiters, S: string; Index: Integer): Boolean;
begin
  Result := (Index >= 1) and (Index <= Length(S)) and (Pos(S[Index], Delimiters) > 0);
end;

function AdjustLineBreaks(const S: string): string;
var
  I: Integer;
begin
  Result := '';
  I := 1;
  while I <= Length(S) do
  begin
    if S[I] = #13 then
    begin
      Result := Result + LineEnding;
      if (I < Length(S)) and (S[I + 1] = #10) then
        Inc(I);
    end
    else if S[I] = #10 then
      Result := Result + LineEnding
    else
      Result := Result + S[I];
    Inc(I);
  end;
end;

function WrapText(const Line: string; MaxCol: Integer): string;
var
  I, Col, LastSpace: Integer;
  S: string;
begin
  S := Line;
  Col := 0;
  LastSpace := 0;
  I := 1;
  while I <= Length(S) do
  begin
    Inc(Col);
    if S[I] = ' ' then
      LastSpace := I;
    if (Col > MaxCol) and (LastSpace > 0) then
    begin
      Delete(S, LastSpace, 1);
      Insert(LineEnding, S, LastSpace);
      I := LastSpace + Length(LineEnding) - 1;
      Col := 0;
      LastSpace := 0;
    end;
    Inc(I);
  end;
  Result := S;
end;

function IsValidIdent(const Ident: string): Boolean;
var
  I: Integer;
begin
  Result := False;
  if (Length(Ident) = 0) or not (Ident[1] in ['A'..'Z', 'a'..'z', '_']) then
    Exit;
  for I := 2 to Length(Ident) do
    if not (Ident[I] in ['A'..'Z', 'a'..'z', '0'..'9', '_']) then
      Exit;
  Result := True;
end;

function CharInSet(C: Char; const CharSet: TSysCharSet): Boolean;
begin
  Result := C in CharSet;
end;

function StrLen(P: PChar): SizeInt;
begin
  Result := Strings.StrLen(P);
end;

function StrEnd(P: PChar): PChar;
begin
  Result := Strings.StrEnd(P);
end;

function StrMove(Dest, Source: PChar; Count: SizeInt): PChar;
begin
  Result := Strings.StrMove(Dest, Source, Count);
end;

function StrCopy(Dest, Source: PChar): PChar;
begin
  Result := Strings.StrCopy(Dest, Source);
end;

function StrECopy(Dest, Source: PChar): PChar;
begin
  Result := Strings.StrECopy(Dest, Source);
end;

function StrLCopy(Dest, Source: PChar; MaxLen: SizeInt): PChar;
begin
  Result := Strings.StrLCopy(Dest, Source, MaxLen);
end;

function StrCat(Dest, Source: PChar): PChar;
begin
  Result := Strings.StrCat(Dest, Source);
end;

function StrLCat(Dest, Source: PChar; MaxLen: SizeInt): PChar;
begin
  Result := Strings.StrLCat(Dest, Source, MaxLen);
end;

function StrComp(Str1, Str2: PChar): SizeInt;
begin
  Result := Strings.StrComp(Str1, Str2);
end;

function StrIComp(Str1, Str2: PChar): SizeInt;
begin
  Result := Strings.StrIComp(Str1, Str2);
end;

function StrLComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
begin
  Result := Strings.StrLComp(Str1, Str2, MaxLen);
end;

function StrLIComp(Str1, Str2: PChar; MaxLen: SizeInt): SizeInt;
begin
  Result := Strings.StrLIComp(Str1, Str2, MaxLen);
end;

function StrScan(P: PChar; C: Char): PChar;
begin
  Result := Strings.StrScan(P, C);
end;

function StrRScan(P: PChar; C: Char): PChar;
begin
  Result := Strings.StrRScan(P, C);
end;

function StrPos(Str1, Str2: PChar): PChar;
begin
  Result := Strings.StrPos(Str1, Str2);
end;

function StrUpper(P: PChar): PChar;
begin
  Result := Strings.StrUpper(P);
end;

function StrLower(P: PChar): PChar;
begin
  Result := Strings.StrLower(P);
end;

function StrAlloc(Size: SizeInt): PChar;
begin
  Result := Strings.StrAlloc(Size);
end;

function StrNew(P: PChar): PChar;
begin
  Result := Strings.StrNew(P);
end;

function StrPCopy(Dest: PChar; const Source: string): PChar;
begin
  Result := Strings.StrMove(Dest, PChar(Source), Length(Source) + 1);
end;

function StrPLCopy(Dest: PChar; const Source: string; MaxLen: SizeInt): PChar;
begin
  Result := Strings.StrLCopy(Dest, PChar(Source), MaxLen);
end;

procedure StrDispose(P: PChar);
begin
  Strings.StrDispose(P);
end;

function StrPas(P: PChar): string;
begin
  Result := P;
end;

function np_io_utc: Int64; external;
function np_io_local(Ms: Int64; ToUtc: LongInt): Int64; external;

{ A date and time as milliseconds from 1899-12-30 on (the time of a day before it is added, not taken away) and back }
function DateMs(const D: TDateTime): Int64;
begin
  Result := Int64(Trunc(D)) * MSecsPerDay + Round(Abs(Frac(D)) * MSecsPerDay);
end;

function MsDate(M: Int64): TDateTime;
var
  Day, Rest: Int64;
begin
  Day := M div MSecsPerDay;
  Rest := M mod MSecsPerDay;
  if Rest < 0 then
  begin
    Rest := Rest + MSecsPerDay;
    Dec(Day);
  end;
  if Day >= 0 then
    Result := Day + Rest / MSecsPerDay
  else
    Result := Day - Rest / MSecsPerDay;
end;

{ the whole day M milliseconds are in, and how far into it }
function DayOfMs(M: Int64; out Rest: Int64): Int64;
begin
  Result := M div MSecsPerDay;
  Rest := M mod MSecsPerDay;
  if Rest < 0 then
  begin
    Rest := Rest + MSecsPerDay;
    Dec(Result);
  end;
end;

{ its thousandths left out: what is shown in seconds is never rounded up }
function WholeSeconds(const D: TDateTime): TDateTime;
var
  M, R: Int64;
begin
  M := DateMs(D);
  DayOfMs(M, R);
  Result := MsDate(M - R mod 1000);
end;

function Now: TDateTime;
begin
  Result := MsDate(np_io_local(np_io_utc, 0) + Int64(25569) * MSecsPerDay);
end;

function Date: TDateTime;
begin
  Result := Trunc(Now);
end;

function Time: TDateTime;
begin
  Result := Frac(Now);
end;

const
  MonthLengths: array[1..12] of Word = (31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);

function EncodeDate(Year, Month, Day: Word): TDateTime;
var
  Y, M: Integer;
begin
  if (Year < 1) or (Year > 9999) or (Month < 1) or (Month > 12) or (Day < 1) or
    (Day > MonthLengths[Month] + Ord((Month = 2) and IsLeapYear(Year))) then
    raise EConvertError.Create('Invalid argument to date encode');
  { the year begins in March here: its leap day comes last }
  Y := Year;
  M := Month - 3;
  if M < 0 then
  begin
    Inc(M, 12);
    Dec(Y);
  end;
  Result := Y * 365 + Y div 4 - Y div 100 + Y div 400 + (M * 153 + 2) div 5 + Day - 1 - 693899;
end;

function EncodeTime(Hour, Min, Sec, MSec: Word): TDateTime;
begin
  if (Hour > 23) or (Min > 59) or (Sec > 59) or (MSec > 999) then
    raise EConvertError.Create('Invalid argument to time encode');
  Result := (Hour * 3600000.0 + Min * 60000.0 + Sec * 1000.0 + MSec) / MSecsPerDay;
end;

procedure DecodeDate(const DateTime: TDateTime; out Year, Month, Day: Word);
var
  N, R: Int64;
  Era, Y, D, M: Integer;
begin
  N := DayOfMs(DateMs(DateTime), R) + 693899;
  if N < 306 then
  begin
    { (nothing before the year 1) }
    Year := 0;
    Month := 0;
    Day := 0;
    Exit;
  end;
  Era := N div 146097;
  D := N mod 146097;
  Y := (D - D div 1460 + D div 36524 - D div 146096) div 365;
  D := D - (Y * 365 + Y div 4 - Y div 100);
  M := (D * 5 + 2) div 153;
  Day := D - (M * 153 + 2) div 5 + 1;
  Y := Y + Era * 400;
  if M >= 10 then
  begin
    Month := M - 9;
    Year := Y + 1;
  end
  else
  begin
    Month := M + 3;
    Year := Y;
  end;
end;

procedure DecodeTime(const DateTime: TDateTime; out Hour, Min, Sec, MSec: Word);
var
  Ms: Int64;
begin
  DayOfMs(DateMs(DateTime), Ms);
  Hour := Ms div 3600000;
  Min := (Ms div 60000) mod 60;
  Sec := (Ms div 1000) mod 60;
  MSec := Ms mod 1000;
end;

function DayOfWeek(const DateTime: TDateTime): Integer;
var
  N, R: Int64;
begin
  N := (DayOfMs(DateMs(DateTime), R) + 6) mod 7;
  if N < 0 then
    N := N + 7;
  Result := N + 1;
end;

function IsLeapYear(Year: Word): Boolean;
begin
  Result := (Year mod 4 = 0) and ((Year mod 100 <> 0) or (Year mod 400 = 0));
end;

function IncMonth(const DateTime: TDateTime; NumberOfMonths: Integer = 1): TDateTime;
const
  Days: array[1..12] of Integer = (31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);
var
  Y, M, D: Word;
  YY, MM, Max: Integer;
begin
  DecodeDate(DateTime, Y, M, D);
  MM := M - 1 + NumberOfMonths;
  YY := Y + MM div 12;
  MM := MM mod 12;
  if MM < 0 then
  begin
    Inc(MM, 12);
    Dec(YY);
  end;
  Inc(MM);
  Max := Days[MM];
  if (MM = 2) and IsLeapYear(YY) then
    Max := 29;
  if D > Max then
    D := Max;
  Result := MsDate(DateMs(EncodeDate(YY, MM, D)) + Round(Abs(Frac(DateTime)) * MSecsPerDay));
end;

{ Whether the program has set FormatSettings' pictures of dates and times: then these are used, else the
  system's own }
function OwnDates: Boolean;
begin
  Result := (FormatSettings.ShortDateFormat <> SystemSettings.ShortDateFormat) or
    (FormatSettings.LongTimeFormat <> SystemSettings.LongTimeFormat) or
    (FormatSettings.DateSeparator <> SystemSettings.DateSeparator) or
    (FormatSettings.TimeSeparator <> SystemSettings.TimeSeparator) or
    (FormatSettings.LongDateFormat <> SystemSettings.LongDateFormat) or
    (FormatSettings.ShortTimeFormat <> SystemSettings.ShortTimeFormat);
end;

function DateToStr(const DateTime: TDateTime): string;
begin
  if OwnDates then
    Exit(DateToStr(DateTime, FormatSettings));
  Result := gx_formatdt(WholeSeconds(DateTime), 2);
end;

function TimeToStr(const DateTime: TDateTime): string;
begin
  if OwnDates then
    Exit(TimeToStr(DateTime, FormatSettings));
  Result := gx_formatdt(WholeSeconds(DateTime), 3);
end;

function DateTimeToStr(const DateTime: TDateTime): string;
begin
  if OwnDates then
    Exit(DateTimeToStr(DateTime, FormatSettings));
  Result := gx_formatdt(WholeSeconds(DateTime), 0);
end;

function FormatDateTime(const Fmt: string; DateTime: TDateTime): string;
begin
  if OwnDates then
    Exit(FormatDateTime(Fmt, DateTime, FormatSettings));
  Result := np_formatdatetime(Fmt, DateTime);
end;

function GetTickCount64: QWord;
begin
  Result := np_tickcount;
end;

function FileExists(const FileName: string): Boolean;
begin
  Result := np_fileexists(FileName, 0) <> 0;
end;

function DirectoryExists(const Directory: string): Boolean;
begin
  Result := np_fileexists(Directory, 1) <> 0;
end;

function DeleteFile(const FileName: string): Boolean;
begin
  Result := np_deletefile(FileName) <> 0;
end;

function RenameFile(const OldName, NewName: string): Boolean;
begin
  Result := np_renamefile(OldName, NewName) <> 0;
end;

function CreateDir(const Dir: string): Boolean;
begin
  Result := np_createdir(Dir) <> 0;
end;

function RemoveDir(const Dir: string): Boolean;
begin
  Result := np_removedir(Dir) <> 0;
end;

function ForceDirectories(Dir: string): Boolean;
var
  Parent: string;
begin
  Dir := ExcludeTrailingPathDelimiter(Dir);
  if (Dir = '') or DirectoryExists(Dir) then
    Exit(True);
  Parent := ExtractFileDir(Dir);
  if (Parent <> '') and (Parent <> Dir) and not DirectoryExists(Parent) then
    if not ForceDirectories(Parent) then
      Exit(False);
  Result := CreateDir(Dir);
end;

function GetCurrentDir: string;
begin
  Result := np_getcurrentdir;
end;

function PathDelimiters: string;
begin
{$IFDEF WINDOWS}
  Result := '\/:';
{$ELSE}
  Result := '/';
{$ENDIF}
end;

function ExtractFileName(const FileName: string): string;
begin
  Result := Copy(FileName, LastDelimiter(PathDelimiters, FileName) + 1, MaxInt);
end;

function ExtractFilePath(const FileName: string): string;
begin
  Result := Copy(FileName, 1, LastDelimiter(PathDelimiters, FileName));
end;

function ExtractFileDir(const FileName: string): string;
var
  I: Integer;
begin
  I := LastDelimiter(PathDelimiters, FileName);
  if (I > 1) and (FileName[I] <> ':') and (Pos(FileName[I - 1], PathDelimiters) = 0) then
    Dec(I);
  Result := Copy(FileName, 1, I);
end;

function ExtractFileExt(const FileName: string): string;
var
  I: Integer;
begin
  I := LastDelimiter('.' + PathDelimiters, FileName);
  if (I > 0) and (FileName[I] = '.') then
    Result := Copy(FileName, I, MaxInt)
  else
    Result := '';
end;

function ChangeFileExt(const FileName, Extension: string): string;
var
  I: Integer;
begin
  I := LastDelimiter('.' + PathDelimiters, FileName);
  if (I = 0) or (FileName[I] <> '.') then
    I := Length(FileName) + 1;
  Result := Copy(FileName, 1, I - 1) + Extension;
end;

function IncludeTrailingPathDelimiter(const S: string): string;
begin
  Result := S;
  if (Result = '') or (Result[Length(Result)] <> PathDelim) then
    Result := Result + PathDelim;
end;

function ExcludeTrailingPathDelimiter(const S: string): string;
begin
  Result := S;
  if (Length(Result) > 1) and (Result[Length(Result)] = PathDelim) then
    SetLength(Result, Length(Result) - 1);
end;

function GetEnvironmentVariableCount: Integer;
begin
  Result := np_envcount;
end;

function GetEnvironmentString(Index: Integer): string;
begin
  Result := np_envstr(Index);
end;

function GetEnvironmentVariable(const Name: string): string;
begin
  Result := np_getenv(Name);
end;

function ApplicationName: string;
begin
  if Assigned(OnGetApplicationName) then
    Result := OnGetApplicationName()
  else
    Result := ChangeFileExt(ExtractFileName(ParamStr(0)), '');
end;

function VendorName: string;
begin
  Result := '';
  if Assigned(OnGetVendorName) then
    Result := OnGetVendorName();
end;

procedure Sleep(Milliseconds: Cardinal);
begin
  np_sleep(Milliseconds);
end;

procedure FreeAndNil(var Obj);
var
  P: TObject;
begin
  P := TObject(Obj);
  TObject(Obj) := nil;
  P.Free;
end;

procedure Abort;
begin
  raise EAbort.Create('Operation aborted');
end;

function SysErrorMessage(ErrorCode: Integer): string;
begin
  Result := np_syserrormessage(ErrorCode);
end;

procedure RaiseLastOSError;
begin
  RaiseLastOSError(GetLastOSError);
end;

procedure RaiseLastOSError(LastError: Integer);
var
  E: EOSError;
begin
  if LastError <> 0 then
    E := EOSError.CreateFmt('System error, (OS Code %d):' + sLineBreak + '%s', [LastError, SysErrorMessage(LastError)])
  else
    E := EOSError.Create('Unknown operating system error code');
  E.ErrorCode := LastError;
  raise E;
end;

function UnlockResource(ResData: THandle): Boolean;
begin
  Result := False;
end;

function FreeResource(ResData: THandle): Boolean;
begin
  Result := False;
end;

function np_res_string(Id: LongWord; Text: PChar): LongInt; cdecl; external;

function LoadStr(Ident: Integer): string;
var
  N: Integer;
begin
  N := np_res_string(LongWord(Ident), nil);
  SetLength(Result, N);
  if N > 0 then
    np_res_string(LongWord(Ident), @Result[1]);
end;

function FmtLoadStr(Ident: Integer; const Args: array of const): string;
begin
  Result := Format(LoadStr(Ident), Args);
end;

{$I sysutilsx_imp.inc}
{$I numhelp_imp.inc}

initialization
  np_set_exchook(@MakeExcept);
  FormatSettings.DecimalSeparator := np_locchar(0);
  FormatSettings.ThousandSeparator := np_locchar(1);
  FormatSettings.CurrencyString := '';
  FormatSettings.ShortDateFormat := np_shortdateformat;
  FormatSettings.LongTimeFormat := 'hh:nn:ss';
  FormatSettings.DateSeparator := DateSepOf(FormatSettings.ShortDateFormat);
  FormatSettings.TimeSeparator := ':';
  FormatSettings.TwoDigitYearCenturyWindow := 50;
  FormatSettings.CurrencyFormat := 1;
  FormatSettings.NegCurrFormat := 5;
  FormatSettings.CurrencyDecimals := 2;
  FormatSettings.ListSeparator := ',';
  FormatSettings.LongDateFormat := 'dd" "mmmm" "yyyy';
  FormatSettings.ShortTimeFormat := 'hh:nn';
  FormatSettings.TimeAMString := 'AM';
  FormatSettings.TimePMString := 'PM';
  SystemSettings := FormatSettings;
  DecimalSeparator := FormatSettings.DecimalSeparator;
  ThousandSeparator := FormatSettings.ThousandSeparator;
  { numbers' text (Format, FloatToStr, StrToFloat) as the program sets these }
  np_formatsettings(@FormatSettings, @DecimalSeparator, @ThousandSeparator);

finalization
  TEncoding.FreeEncodings;
end.
