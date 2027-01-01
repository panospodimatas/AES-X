{ SysUtils' second part (the interface): files by handle and by search, file dates, paths, the string helper,
  TEncoding, TStringBuilder, dates from text, GUIDs, processes and the system's errors.  Written from Delphi's
  and Free Pascal's documentation; Free Pascal 3.2.2 is the reference its tests are checked against. }

const
  fmShareCompat = $0000;
  fmShareExclusive = $0010;
  fmShareDenyWrite = $0020;
  fmShareDenyRead = $0030;
  { FileOpen's and FileCreate's handle when they fail }
  feInvalidHandle = THandle(-1);
  fsFromBeginning = 0;
  fsFromCurrent = 1;
  fsFromEnd = 2;
  { a file's attributes (FindFirst, FileGetAttr) }
  faReadOnly = $00000001;
  faHidden = $00000002;
  faSysFile = $00000004;
  faVolumeId = $00000008;
  faDirectory = $00000010;
  faArchive = $00000020;
  faNormal = $00000080;
  faTemporary = $00000100;
  faSymLink = $00000400;
  faCompressed = $00000800;
  faEncrypted = $00004000;
  faVirtual = $00010000;
  faAnyFile = $000001FF;

type
  { Delphi's references to routines and anonymous methods }
  TProc = reference to procedure;
  TProc<T> = reference to procedure(Arg1: T);
  TProc<T1, T2> = reference to procedure(Arg1: T1; Arg2: T2);
  TProc<T1, T2, T3> = reference to procedure(Arg1: T1; Arg2: T2; Arg3: T3);
  TProc<T1, T2, T3, T4> = reference to procedure(Arg1: T1; Arg2: T2; Arg3: T3; Arg4: T4);
  TFunc<TResult> = reference to function: TResult;
  TFunc<T, TResult> = reference to function(Arg1: T): TResult;
  TFunc<T1, T2, TResult> = reference to function(Arg1: T1; Arg2: T2): TResult;
  TFunc<T1, T2, T3, TResult> = reference to function(Arg1: T1; Arg2: T2; Arg3: T3): TResult;
  TFunc<T1, T2, T3, T4, TResult> = reference to function(Arg1: T1; Arg2: T2; Arg3: T3; Arg4: T4): TResult;
  TPredicate<T> = reference to function(Arg1: T): Boolean;
  { FindFirst's: a file found (Time as FileAge's, Name without its folder) }
  TSearchRec = record
    Time: LongInt;
    Size: Int64;
    Attr: LongInt;
    Name: string;
    ExcludeAttr: LongInt;
    FindHandle: Pointer;
  end;

  TStringArray = array of string;
  TCharArray = array of Char;
  TUnicodeCharArray = array of UnicodeChar;
  TStringSplitOptions = (None, ExcludeEmpty, ExcludeLastEmpty);
  TCompareOption = (coLingIgnoreCase, coLingIgnoreDiacritic, coIgnoreCase, coIgnoreKanaType, coIgnoreNonSpace,
    coIgnoreSymbols, coIgnoreWidth, coLingCasing, coDigitAsNumbers, coStringSort);
  TCompareOptions = set of TCompareOption;

  { Delphi's and Free Pascal's string helper: S.Split([',']), S.IndexOf('x'), 'abc'.ToUpper ... (its
    indexes from 0, as theirs) }
  TStringHelper = type helper for AnsiString
  private
    function GetChar(AIndex: SizeInt): Char;
    function GetLength: SizeInt;
  public
    const Empty = '';
    class function Compare(const A: string; const B: string): Integer; overload; static;
    class function Compare(const A: string; const B: string; IgnoreCase: Boolean): Integer; overload; static;
    class function Compare(const A: string; const B: string; Options: TCompareOptions): Integer; overload; static;
    class function Compare(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt): Integer; overload; static;
    class function Compare(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt; IgnoreCase: Boolean): Integer; overload; static;
    class function CompareOrdinal(const A: string; const B: string): Integer; overload; static;
    class function CompareOrdinal(const A: string; IndexA: SizeInt; const B: string; IndexB: SizeInt; ALen: SizeInt): Integer; overload; static;
    class function CompareText(const A: string; const B: string): Integer; static;
    class function Copy(const Str: string): string; static;
    class function Create(AChar: Char; ACount: SizeInt): string; overload; static;
    class function Create(const AValue: array of Char): string; overload; static;
    class function Create(const AValue: array of Char; StartIndex: SizeInt; ALen: SizeInt): string; overload; static;
    class function EndsText(const ASubText, AText: string): Boolean; static;
    class function Equals(const A: string; const B: string): Boolean; overload; static;
    class function Format(const AFormat: string; const Args: array of const): string; overload; static;
    class function IsNullOrEmpty(const AValue: string): Boolean; static;
    class function IsNullOrWhiteSpace(const AValue: string): Boolean; static;
    class function Join(const Separator: string; const Values: array of string): string; overload; static;
    class function Join(const Separator: string; const Values: array of string; StartIndex: SizeInt; ACount: SizeInt): string; overload; static;
    class function LowerCase(const S: string): string; overload; static;
    class function UpperCase(const S: string): string; overload; static;
    class function Parse(const AValue: Boolean): string; overload; static;
    class function Parse(const AValue: Integer): string; overload; static;
    class function Parse(const AValue: Int64): string; overload; static;
    class function Parse(const AValue: Double): string; overload; static;
    class function ToBoolean(const S: string): Boolean; overload; static;
    class function ToDouble(const S: string): Double; overload; static;
    class function ToExtended(const S: string): Extended; overload; static;
    class function ToInt64(const S: string): Int64; overload; static;
    class function ToInteger(const S: string): Integer; overload; static;
    class function ToSingle(const S: string): Single; overload; static;
    function CompareTo(const B: string): Integer;
    function Contains(const AValue: string): Boolean;
    procedure CopyTo(SourceIndex: SizeInt; var Destination: array of Char; DestinationIndex: SizeInt; ACount: SizeInt);
    function CountChar(const C: Char): SizeInt;
    function DeQuotedString: string; overload;
    function DeQuotedString(const AQuoteChar: Char): string; overload;
    function EndsWith(const AValue: string): Boolean; overload;
    function EndsWith(const AValue: string; IgnoreCase: Boolean): Boolean; overload;
    function Equals(const AValue: string): Boolean; overload;
    function Format(const Args: array of const): string; overload;
    function GetHashCode: Integer;
    function IndexOf(AValue: Char): SizeInt; overload;
    function IndexOf(const AValue: string): SizeInt; overload;
    function IndexOf(AValue: Char; StartIndex: SizeInt): SizeInt; overload;
    function IndexOf(const AValue: string; StartIndex: SizeInt): SizeInt; overload;
    function IndexOf(AValue: Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function IndexOf(const AValue: string; StartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function IndexOfUnQuoted(const AValue: string; StartQuote, EndQuote: Char; StartIndex: SizeInt = 0): SizeInt;
    function IndexOfAny(const AnyOf: array of Char): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of Char; StartIndex: SizeInt): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of string): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function IndexOfAny(const AnyOf: array of string; StartIndex: SizeInt; ACount: SizeInt; out AMatch: SizeInt): SizeInt; overload;
    function IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char): SizeInt; overload;
    function IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char; StartIndex: SizeInt): SizeInt; overload;
    function IndexOfAnyUnquoted(const AnyOf: array of Char; StartQuote, EndQuote: Char; StartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function Insert(StartIndex: SizeInt; const AValue: string): string;
    function IsDelimiter(const Delimiters: string; Index: SizeInt): Boolean;
    function IsEmpty: Boolean;
    function LastDelimiter(const Delims: string): SizeInt;
    function LastIndexOf(AValue: Char): SizeInt; overload;
    function LastIndexOf(const AValue: string): SizeInt; overload;
    function LastIndexOf(AValue: Char; AStartIndex: SizeInt): SizeInt; overload;
    function LastIndexOf(const AValue: string; AStartIndex: SizeInt): SizeInt; overload;
    function LastIndexOf(AValue: Char; AStartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function LastIndexOf(const AValue: string; AStartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function LastIndexOfAny(const AnyOf: array of Char): SizeInt; overload;
    function LastIndexOfAny(const AnyOf: array of Char; AStartIndex: SizeInt): SizeInt; overload;
    function LastIndexOfAny(const AnyOf: array of Char; AStartIndex: SizeInt; ACount: SizeInt): SizeInt; overload;
    function PadLeft(ATotalWidth: SizeInt): string; overload;
    function PadLeft(ATotalWidth: SizeInt; PaddingChar: Char): string; overload;
    function PadRight(ATotalWidth: SizeInt): string; overload;
    function PadRight(ATotalWidth: SizeInt; PaddingChar: Char): string; overload;
    function QuotedString: string; overload;
    function QuotedString(const AQuoteChar: Char): string; overload;
    function Remove(StartIndex: SizeInt): string; overload;
    function Remove(StartIndex: SizeInt; ACount: SizeInt): string; overload;
    function Replace(OldChar: Char; NewChar: Char): string; overload;
    function Replace(OldChar: Char; NewChar: Char; ReplaceFlags: TReplaceFlags): string; overload;
    function Replace(const OldValue: string; const NewValue: string): string; overload;
    function Replace(const OldValue: string; const NewValue: string; ReplaceFlags: TReplaceFlags): string; overload;
    function Split(const Separators: array of Char): TStringArray; overload;
    function Split(const Separators: array of Char; ACount: SizeInt): TStringArray; overload;
    function Split(const Separators: array of Char; Options: TStringSplitOptions): TStringArray; overload;
    function Split(const Separators: array of Char; ACount: SizeInt; Options: TStringSplitOptions): TStringArray; overload;
    function Split(const Separators: array of string): TStringArray; overload;
    function Split(const Separators: array of string; ACount: SizeInt): TStringArray; overload;
    function Split(const Separators: array of string; Options: TStringSplitOptions): TStringArray; overload;
    function Split(const Separators: array of string; ACount: SizeInt; Options: TStringSplitOptions): TStringArray; overload;
    function Split(const Separators: array of Char; AQuote: Char): TStringArray; overload;
    function Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char): TStringArray; overload;
    function Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; Options: TStringSplitOptions): TStringArray; overload;
    function Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; ACount: SizeInt): TStringArray; overload;
    function Split(const Separators: array of Char; AQuoteStart, AQuoteEnd: Char; ACount: SizeInt; Options: TStringSplitOptions): TStringArray; overload;
    function StartsWith(const AValue: string): Boolean; overload;
    function StartsWith(const AValue: string; IgnoreCase: Boolean): Boolean; overload;
    function Substring(AStartIndex: SizeInt): string; overload;
    function Substring(AStartIndex: SizeInt; ALen: SizeInt): string; overload;
    function ToBoolean: Boolean; overload;
    function ToInteger: Integer; overload;
    function ToInt64: Int64; overload;
    function ToSingle: Single; overload;
    function ToDouble: Double; overload;
    function ToExtended: Extended; overload;
    function ToCharArray: TCharArray; overload;
    function ToCharArray(AStartIndex: SizeInt; ALen: SizeInt): TCharArray; overload;
    function ToLower: string; overload;
    function ToLowerInvariant: string;
    function ToUpper: string; overload;
    function ToUpperInvariant: string;
    function Trim: string; overload;
    function TrimLeft: string; overload;
    function TrimRight: string; overload;
    function Trim(const ATrimChars: array of Char): string; overload;
    function TrimLeft(const ATrimChars: array of Char): string; overload;
    function TrimRight(const ATrimChars: array of Char): string; overload;
    function TrimEnd(const ATrimChars: array of Char): string;
    function TrimStart(const ATrimChars: array of Char): string;
    property Chars[AIndex: SizeInt]: Char read GetChar;
    property Length: SizeInt read GetLength;
  end;

  { An encoding: text to bytes and back.  gxPascal's strings are UTF-8 (UnicodeString is string), so
    GetBytes encodes a string's text, GetString decodes bytes to one; a character count is UTF-16's (as
    Delphi's and Free Pascal's) }
  TEncoding = class
  protected
    FCodePage: Cardinal;
    FName: string;
    FPreamble: TBytes;
    FStandard: Boolean;
    function Encode(const S: string): TBytes; virtual; abstract;
    function Decode(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string; virtual; abstract;
  public
    class function ANSI: TEncoding; static;
    class function ASCII: TEncoding; static;
    class function BigEndianUnicode: TEncoding; static;
    class function Default: TEncoding; static;
    class function SystemEncoding: TEncoding; static;
    class function Unicode: TEncoding; static;
    class function UTF8: TEncoding; static;
    class function GetEncoding(CodePage: Integer): TEncoding; overload; static;
    class function GetEncoding(const EncodingName: string): TEncoding; overload; static;
    class function IsStandardEncoding(AEncoding: TEncoding): Boolean; static;
    class function GetBufferEncoding(const Buffer: TBytes; var AEncoding: TEncoding): Integer; overload; static;
    class function GetBufferEncoding(const Buffer: TBytes; var AEncoding: TEncoding; ADefaultEncoding: TEncoding): Integer; overload; static;
    class function Convert(Source, Destination: TEncoding; const Bytes: TBytes): TBytes; overload;
    class function Convert(Source, Destination: TEncoding; const Bytes: TBytes; StartIndex, Count: Integer): TBytes; overload;
    class procedure FreeEncodings;
    function Clone: TEncoding; virtual;
    function GetByteCount(const S: string): Integer; overload;
    function GetByteCount(const S: string; CharIndex, CharCount: Integer): Integer; overload;
    function GetByteCount(const Chars: TUnicodeCharArray): Integer; overload;
    function GetBytes(const S: string): TBytes; overload;
    function GetBytes(const S: string; CharIndex, CharCount: Integer; var Bytes: TBytes; ByteIndex: Integer): Integer; overload;
    function GetBytes(const Chars: TUnicodeCharArray): TBytes; overload;
    function GetCharCount(const Bytes: TBytes): Integer; overload;
    function GetCharCount(const Bytes: TBytes; ByteIndex, ByteCount: Integer): Integer; overload;
    function GetChars(const Bytes: TBytes): TUnicodeCharArray; overload;
    function GetChars(const Bytes: TBytes; ByteIndex, ByteCount: Integer): TUnicodeCharArray; overload;
    function GetString(const Bytes: TBytes): string; overload;
    function GetString(const Bytes: TBytes; ByteIndex, ByteCount: Integer): string; overload;
    function GetAnsiBytes(const S: string): TBytes; overload;
    function GetAnsiString(const Bytes: TBytes): string; overload;
    function GetMaxByteCount(CharCount: Integer): Integer; virtual;
    function GetMaxCharCount(ByteCount: Integer): Integer; virtual;
    function GetPreamble: TBytes;
    function IsSingleByte: Boolean; virtual;
    property CodePage: Cardinal read FCodePage;
    property EncodingName: string read FName;
  end;

  { the text in a buffer that grows: Append, Insert, Remove, Replace, then ToString (its indexes from 0) }
  TStringBuilder = class
  private
    FData: string;
    FLength: Integer;
    FMaxCapacity: Integer;
    function GetCapacity: Integer;
    procedure SetCapacity(AValue: Integer);
    function GetC(Index: Integer): Char;
    procedure SetC(Index: Integer; AValue: Char);
    procedure SetLength(AValue: Integer);
    procedure CheckRange(Idx, Count, MaxLen: Integer);
    procedure DoAppend(const S: string);
    procedure DoInsert(Index: Integer; const S: string);
  public
    constructor Create; overload;
    constructor Create(ACapacity: Integer); overload;
    constructor Create(const AValue: string); overload;
    constructor Create(ACapacity: Integer; AMaxCapacity: Integer); overload;
    constructor Create(const AValue: string; ACapacity: Integer); overload;
    constructor Create(const AValue: string; StartIndex: Integer; ALength: Integer; ACapacity: Integer); overload;
    function Append(const AValue: Boolean): TStringBuilder; overload;
    function Append(const AValue: Char): TStringBuilder; overload;
    function Append(const AValue: Double): TStringBuilder; overload;
    function Append(const AValue: Integer): TStringBuilder; overload;
    function Append(const AValue: Int64): TStringBuilder; overload;
    function Append(const AValue: Cardinal): TStringBuilder; overload;
    function Append(const AValue: QWord): TStringBuilder; overload;
    function Append(const AValue: TObject): TStringBuilder; overload;
    function Append(const AValue: string): TStringBuilder; overload;
    function Append(const AValue: PChar): TStringBuilder; overload;
    function Append(const AValue: TCharArray): TStringBuilder; overload;
    function Append(const AValue: Char; RepeatCount: Integer): TStringBuilder; overload;
    function Append(const AValue: TCharArray; StartIndex: Integer; ACharCount: Integer): TStringBuilder; overload;
    function Append(const AValue: string; StartIndex: Integer; Count: Integer): TStringBuilder; overload;
    function Append(const Fmt: string; const Args: array of const): TStringBuilder; overload;
    function AppendFormat(const Fmt: string; const Args: array of const): TStringBuilder;
    function AppendLine: TStringBuilder; overload;
    function AppendLine(const AValue: string): TStringBuilder; overload;
    procedure Clear;
    procedure CopyTo(SourceIndex: Integer; var Destination: TCharArray; DestinationIndex: Integer; Count: Integer);
    function EnsureCapacity(ACapacity: Integer): Integer;
    function Equals(StringBuilder: TStringBuilder): Boolean; reintroduce;
    function Insert(Index: Integer; const AValue: Boolean): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: Char): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: Double): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: Integer): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: Int64): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: TObject): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: string): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: TCharArray): TStringBuilder; overload;
    function Insert(Index: Integer; const AValue: string; const ARepeatCount: Integer): TStringBuilder; overload;
    function Remove(StartIndex: Integer; RemLength: Integer): TStringBuilder;
    function Replace(const OldChar, NewChar: Char): TStringBuilder; overload;
    function Replace(const OldChar, NewChar: Char; StartIndex: Integer; Count: Integer): TStringBuilder; overload;
    function Replace(const OldValue, NewValue: string): TStringBuilder; overload;
    function Replace(const OldValue, NewValue: string; StartIndex: Integer; Count: Integer): TStringBuilder; overload;
    function ToString: string; overload;
    function ToString(AStartIndex: Integer; ALength: Integer): string; overload;
    property Chars[Index: Integer]: Char read GetC write SetC; default;
    property Length: Integer read FLength write SetLength;
    property Capacity: Integer read GetCapacity write SetCapacity;
    property MaxCapacity: Integer read FMaxCapacity;
  end;

{ Files by handle: the C library's descriptor; feInvalidHandle when one can't be had }
function FileOpen(const FileName: string; Mode: Integer): THandle;
function FileCreate(const FileName: string): THandle; overload;
function FileCreate(const FileName: string; Rights: Integer): THandle; overload;
function FileCreate(const FileName: string; ShareMode: Integer; Rights: Integer): THandle; overload;
function FileRead(Handle: THandle; out Buffer; Count: LongInt): LongInt;
function FileWrite(Handle: THandle; const Buffer; Count: LongInt): LongInt;
function FileSeek(Handle: THandle; FOffset, Origin: LongInt): LongInt; overload;
function FileSeek(Handle: THandle; FOffset: Int64; Origin: LongInt): Int64; overload;
function FileFlush(Handle: THandle): Boolean;
procedure FileClose(Handle: THandle);
function FileTruncate(Handle: THandle; Size: Int64): Boolean;
function FileGetDate(Handle: THandle): LongInt;
{ files by name }
function FileAge(const FileName: string): LongInt; overload;
function FileAge(const FileName: string; out FileDateTime: TDateTime; FollowLink: Boolean = True): Boolean; overload;
function FileGetAttr(const FileName: string): LongInt;
function FileIsReadOnly(const FileName: string): Boolean;
{ the same file by its name: on Windows and the Atari whatever its case }
function SameFileName(const S1, S2: string): Boolean;
function AnsiCompareFileName(const S1, S2: string): Integer;
function FileSetAttr(const FileName: string; Attr: LongInt): LongInt;
function FileSetReadOnly(const FileName: string; ReadOnly: Boolean): Boolean;
function FileSetDate(const FileName: string; Age: LongInt): LongInt;
function FileSearch(const Name, DirList: string): string;
function FileDateToDateTime(Filedate: LongInt): TDateTime;
function DateTimeToFileDate(DateTime: TDateTime): LongInt;
function FindFirst(const Path: string; Attr: LongInt; out Rslt: TSearchRec): LongInt;
function FindNext(var Rslt: TSearchRec): LongInt;
procedure FindClose(var F: TSearchRec);
{ paths }
function ExpandFileName(const FileName: string): string;
function ExpandUNCFileName(const FileName: string): string;
function ExtractRelativePath(const BaseName, DestName: string): string;
function ExtractFileDrive(const FileName: string): string;
function ExtractShortPathName(const FileName: string): string;
function IncludeLeadingPathDelimiter(const Path: string): string;
function ExcludeLeadingPathDelimiter(const Path: string): string;
function IsPathDelimiter(const Path: string; Index: Integer): Boolean;
function SetDirSeparators(const FileName: string): string;
function ConcatPaths(const Paths: array of string): string;
function GetTempDir(Global: Boolean): string; overload;
function GetTempDir: string; overload;
function GetTempFileName(const Dir, Prefix: string): string; overload;
function GetTempFileName: string; overload;
function SetCurrentDir(const NewDir: string): Boolean;
{ bytes, memory and text }
function CompareMem(P1, P2: Pointer; Length: PtrUInt): Boolean;
function BytesOf(const Val: string): TBytes; overload;
function BytesOf(const Val: Char): TBytes; overload;
function StringOf(const Bytes: TBytes): string;
function WideBytesOf(const Value: string): TBytes;
function WideStringOf(const Value: TBytes): string;
function UTF8Encode(const S: string): string;
function UTF8Decode(const S: string): string;
function UTF8ToString(const S: string): string;
function AnsiToUTF8(const S: string): string;
function UTF8ToAnsi(const S: string): string;
function StringToGUID(const S: string): TGUID;
function GUIDToString(const GUID: TGUID): string;
function TryStringToGUID(const S: string; out Guid: TGUID): Boolean;
function IsEqualGUID(const Guid1, Guid2: TGUID): Boolean;
function CreateGUID(out Guid: TGUID): Integer;
{ dates and times from text: FormatSettings' ShortDateFormat says the order of day, month and year,
  DateSeparator and TimeSeparator what is between them }
function StrToDate(const S: string): TDateTime; overload;
function StrToDate(const S: string; const AFormatSettings: TFormatSettings): TDateTime; overload;
function StrToDate(const S: string; const UseFormat: string; Separator: Char): TDateTime; overload;
function StrToTime(const S: string): TDateTime; overload;
function StrToTime(const S: string; const AFormatSettings: TFormatSettings): TDateTime; overload;
function StrToDateTime(const S: string): TDateTime; overload;
function StrToDateTime(const S: string; const AFormatSettings: TFormatSettings): TDateTime; overload;
function TryStrToDate(const S: string; out Value: TDateTime): Boolean; overload;
function TryStrToDate(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean; overload;
function TryStrToTime(const S: string; out Value: TDateTime): Boolean; overload;
function TryStrToTime(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean; overload;
function TryStrToDateTime(const S: string; out Value: TDateTime): Boolean; overload;
function TryStrToDateTime(const S: string; out Value: TDateTime; const AFormatSettings: TFormatSettings): Boolean; overload;
function StrToDateDef(const S: string; const Defvalue: TDateTime): TDateTime;
function StrToTimeDef(const S: string; const Defvalue: TDateTime): TDateTime;
function StrToDateTimeDef(const S: string; const Defvalue: TDateTime): TDateTime;
function TryEncodeDate(Year, Month, Day: Word; out Date: TDateTime): Boolean;
function TryEncodeTime(Hour, Min, Sec, MSec: Word; out Time: TDateTime): Boolean;
function CurrentYear: Word;
{ the system: its last error, programs run, the bell }
function GetLastOSError: Integer;
function ExecuteProcess(const Path: string; const ComLine: string): Integer; overload;
function ExecuteProcess(const Path: string; const ComLine: array of string): Integer; overload;
procedure Beep;

{ numbers and dates by the FormatSettings given (the last parameter), and Currency's (a Double here) }
function Format(const Fmt: string; const Args: array of const; const AFormatSettings: TFormatSettings): string; overload;
function FloatToStr(Value: Double; const AFormatSettings: TFormatSettings): string; overload;
function FloatToStrF(Value: Double; Format: TFloatFormat; Precision, Digits: Integer; const AFormatSettings: TFormatSettings): string; overload;
function FormatFloat(const Fmt: string; Value: Double; const AFormatSettings: TFormatSettings): string; overload;
function StrToFloat(const S: string; const AFormatSettings: TFormatSettings): Double; overload;
function StrToFloatDef(const S: string; const Default: Double; const AFormatSettings: TFormatSettings): Double; overload;
function TryStrToFloat(const S: string; out Value: Double; const AFormatSettings: TFormatSettings): Boolean; overload;
function CurrToStr(Value: Currency): string; overload;
function CurrToStr(Value: Currency; const AFormatSettings: TFormatSettings): string; overload;
function CurrToStrF(Value: Currency; Format: TFloatFormat; Digits: Integer): string; overload;
function CurrToStrF(Value: Currency; Format: TFloatFormat; Digits: Integer; const AFormatSettings: TFormatSettings): string; overload;
function FormatCurr(const Format: string; Value: Currency): string; overload;
function FormatCurr(const Format: string; Value: Currency; const AFormatSettings: TFormatSettings): string; overload;
function StrToCurr(const S: string): Currency; overload;
function StrToCurr(const S: string; const AFormatSettings: TFormatSettings): Currency; overload;
function TryStrToCurr(const S: string; out Value: Currency): Boolean; overload;
function TryStrToCurr(const S: string; out Value: Currency; const AFormatSettings: TFormatSettings): Boolean; overload;
function StrToCurrDef(const S: string; Default: Currency): Currency;
type
  { a log's entries }
  TEventType = (etCustom, etInfo, etWarning, etError, etDebug);
  TEventTypes = set of TEventType;

var
  { where ShowException's message goes when there is no console }
  OnShowException: procedure(var Msg: ShortString) = nil;

procedure ShowException(ExceptObject: TObject; ExceptAddr: Pointer);
function TryStrToBool(const S: string; out Value: Boolean): Boolean;
function DateToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings): string; overload;
function TimeToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings): string; overload;
function DateTimeToStr(const DateTime: TDateTime; const AFormatSettings: TFormatSettings; ForceTimeIfZero: Boolean = False): string; overload;
function FormatDateTime(const Fmt: string; DateTime: TDateTime; const AFormatSettings: TFormatSettings): string; overload;
procedure DateTimeToString(out Result: string; const FormatStr: string; const DateTime: TDateTime); overload;
procedure DateTimeToString(out Result: string; const FormatStr: string; const DateTime: TDateTime; const AFormatSettings: TFormatSettings); overload;

type
  { days since 1 January 1 (that day 1), and milliseconds since midnight }
  TTimeStamp = record
    Time: LongInt;
    Date: LongInt;
  end;
  TFileName = string;
  PTimeStamp = ^TTimeStamp;

  { Many threads may read at once, one alone writes; a reader may ask to write too }
  IReadWriteSync = interface
    ['{7B108C52-1D8F-4CDB-9CDF-57E071193D3F}']
    procedure BeginRead;
    procedure EndRead;
    function BeginWrite: Boolean;
    procedure EndWrite;
  end;

  TSimpleRWSync = class(TInterfacedObject, IReadWriteSync)
  public
    procedure BeginRead;
    procedure EndRead;
    function BeginWrite: Boolean;
    procedure EndWrite;
  end;

  TMultiReadExclusiveWriteSynchronizer = class(TInterfacedObject, IReadWriteSync)
  private
    FReaders: array of record Id: TThreadID; Count: Integer; end;
    FWriter: TThreadID;
    FWrites, FWaiting, FRevision: Integer;
    function FindReader: Integer;
    procedure AddReads(N: Integer);
  public
    procedure BeginRead;
    procedure EndRead;
    { False when another thread has written since this one's BeginRead: read again }
    function BeginWrite: Boolean;
    procedure EndWrite;
    property RevisionLevel: Integer read FRevision;
  end;
  TMREWSync = TMultiReadExclusiveWriteSynchronizer;

const
  DateDelta = 693594;

function DateTimeToTimeStamp(DateTime: TDateTime): TTimeStamp;
function TimeStampToDateTime(const TimeStamp: TTimeStamp): TDateTime;
function MSecsToTimeStamp(MSecs: Comp): TTimeStamp;
function TimeStampToMSecs(const TimeStamp: TTimeStamp): Comp;
function ComposeDateTime(Date, Time: TDateTime): TDateTime;
