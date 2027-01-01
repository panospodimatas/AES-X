{ SysUtils' helpers of the number types, Boolean and TGUID (the interface).  Written from Delphi's and Free
  Pascal's documentation. }

function StrToQWord(const S: string): QWord;
function StrToQWordDef(const S: string; Default: QWord): QWord;
function TryStrToQWord(const S: string; out Value: QWord): Boolean;
{ Delphi's names of them, and a Cardinal's }
function StrToUInt64(const S: string): UInt64;
function StrToUInt64Def(const S: string; const Default: UInt64): UInt64;
function TryStrToUInt64(const S: string; out Value: UInt64): Boolean;
function StrToUInt(const S: string): Cardinal;
function StrToUIntDef(const S: string; Default: Cardinal): Cardinal;
function TryStrToUInt(const S: string; out Value: Cardinal): Boolean;

type
  { Delphi's and Free Pascal's helpers of the number types: I.ToString, Integer.Parse('5'), 255.ToHexString, X.IsNan ... }
  TByteHelper = type helper for Byte
  public
    const MaxValue = Byte(255);
    const MinValue = Byte(0);
    class function Size: Integer; static;
    class function ToString(const AValue: Byte): string; overload; static;
    class function Parse(const S: string): Byte; static;
    class function TryParse(const S: string; out AValue: Byte): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): Byte;
    function ClearBit(const Index: Integer): Byte;
    function ToggleBit(const Index: Integer): Byte;
    function TestBit(const Index: Integer): Boolean;
  end;

  TShortIntHelper = type helper for ShortInt
  public
    const MaxValue = ShortInt(127);
    const MinValue = ShortInt(-128);
    class function Size: Integer; static;
    class function ToString(const AValue: ShortInt): string; overload; static;
    class function Parse(const S: string): ShortInt; static;
    class function TryParse(const S: string; out AValue: ShortInt): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): ShortInt;
    function ClearBit(const Index: Integer): ShortInt;
    function ToggleBit(const Index: Integer): ShortInt;
    function TestBit(const Index: Integer): Boolean;
  end;

  TSmallIntHelper = type helper for SmallInt
  public
    const MaxValue = SmallInt(32767);
    const MinValue = SmallInt(-32768);
    class function Size: Integer; static;
    class function ToString(const AValue: SmallInt): string; overload; static;
    class function Parse(const S: string): SmallInt; static;
    class function TryParse(const S: string; out AValue: SmallInt): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): SmallInt;
    function ClearBit(const Index: Integer): SmallInt;
    function ToggleBit(const Index: Integer): SmallInt;
    function TestBit(const Index: Integer): Boolean;
  end;

  TWordHelper = type helper for Word
  public
    const MaxValue = Word(65535);
    const MinValue = Word(0);
    class function Size: Integer; static;
    class function ToString(const AValue: Word): string; overload; static;
    class function Parse(const S: string): Word; static;
    class function TryParse(const S: string; out AValue: Word): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): Word;
    function ClearBit(const Index: Integer): Word;
    function ToggleBit(const Index: Integer): Word;
    function TestBit(const Index: Integer): Boolean;
  end;

  TIntegerHelper = type helper for Integer
  public
    const MaxValue = Integer(2147483647);
    const MinValue = Integer(-2147483647 - 1);
    class function Size: Integer; static;
    class function ToString(const AValue: Integer): string; overload; static;
    class function Parse(const S: string): Integer; static;
    class function TryParse(const S: string; out AValue: Integer): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): Integer;
    function ClearBit(const Index: Integer): Integer;
    function ToggleBit(const Index: Integer): Integer;
    function TestBit(const Index: Integer): Boolean;
  end;

  TCardinalHelper = type helper for Cardinal
  public
    const MaxValue = Cardinal(4294967295);
    const MinValue = Cardinal(0);
    class function Size: Integer; static;
    class function ToString(const AValue: Cardinal): string; overload; static;
    class function Parse(const S: string): Cardinal; static;
    class function TryParse(const S: string; out AValue: Cardinal): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): Cardinal;
    function ClearBit(const Index: Integer): Cardinal;
    function ToggleBit(const Index: Integer): Cardinal;
    function TestBit(const Index: Integer): Boolean;
  end;

  TInt64Helper = type helper for Int64
  public
    const MaxValue = Int64(9223372036854775807);
    const MinValue = Int64(-9223372036854775807 - 1);
    class function Size: Integer; static;
    class function ToString(const AValue: Int64): string; overload; static;
    class function Parse(const S: string): Int64; static;
    class function TryParse(const S: string; out AValue: Int64): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): Int64;
    function ClearBit(const Index: Integer): Int64;
    function ToggleBit(const Index: Integer): Int64;
    function TestBit(const Index: Integer): Boolean;
  end;

  TQWordHelper = type helper for QWord
  public
    const MaxValue = QWord(18446744073709551615);
    const MinValue = QWord(0);
    class function Size: Integer; static;
    class function ToString(const AValue: QWord): string; overload; static;
    class function Parse(const S: string): QWord; static;
    class function TryParse(const S: string; out AValue: QWord): Boolean; static;
    function ToString: string; overload;
    function ToBoolean: Boolean;
    function ToHexString: string; overload;
    function ToHexString(const MinDigits: Integer): string; overload;
    function ToSingle: Single;
    function ToDouble: Double;
    function ToExtended: Extended;
    function SetBit(const Index: Integer): QWord;
    function ClearBit(const Index: Integer): QWord;
    function ToggleBit(const Index: Integer): QWord;
    function TestBit(const Index: Integer): Boolean;
  end;

  TSingleHelper = type helper for Single
  public
    const Epsilon: Single = 1.4012984643248170709e-45;
    const MaxValue: Single = 340282346638528859811704183484516925440.0;
    const MinValue: Single = -340282346638528859811704183484516925440.0;
    const PositiveInfinity: Single = 1.0 / 0.0;
    const NegativeInfinity: Single = -1.0 / 0.0;
    const NaN: Single = 0.0 / 0.0;
    class function Size: Integer; static;
    class function ToString(const AValue: Single): string; overload; static;
    class function ToString(const AValue: Single; const AFormatSettings: TFormatSettings): string; overload; static;
    class function ToString(const AValue: Single; const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string; overload; static;
    class function Parse(const S: string): Single; overload; static;
    class function Parse(const S: string; const AFormatSettings: TFormatSettings): Single; overload; static;
    class function TryParse(const S: string; out AValue: Single): Boolean; overload; static;
    class function TryParse(const S: string; out AValue: Single; const AFormatSettings: TFormatSettings): Boolean; overload; static;
    class function IsNan(const AValue: Single): Boolean; overload; static;
    class function IsInfinity(const AValue: Single): Boolean; overload; static;
    class function IsNegativeInfinity(const AValue: Single): Boolean; overload; static;
    class function IsPositiveInfinity(const AValue: Single): Boolean; overload; static;
    function ToString: string; overload;
    function ToString(const AFormatSettings: TFormatSettings): string; overload;
    function ToString(const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string; overload;
    function IsNan: Boolean; overload;
    function IsInfinity: Boolean; overload;
    function IsNegativeInfinity: Boolean; overload;
    function IsPositiveInfinity: Boolean; overload;
  end;

  TDoubleHelper = type helper for Double
  public
    const Epsilon: Double = 4.9406564584124654418e-324;
    const MaxValue: Double = 1.7976931348623157081e+308;
    const MinValue: Double = -1.7976931348623157081e+308;
    const PositiveInfinity: Double = 1.0 / 0.0;
    const NegativeInfinity: Double = -1.0 / 0.0;
    const NaN: Double = 0.0 / 0.0;
    class function Size: Integer; static;
    class function ToString(const AValue: Double): string; overload; static;
    class function ToString(const AValue: Double; const AFormatSettings: TFormatSettings): string; overload; static;
    class function ToString(const AValue: Double; const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string; overload; static;
    class function Parse(const S: string): Double; overload; static;
    class function Parse(const S: string; const AFormatSettings: TFormatSettings): Double; overload; static;
    class function TryParse(const S: string; out AValue: Double): Boolean; overload; static;
    class function TryParse(const S: string; out AValue: Double; const AFormatSettings: TFormatSettings): Boolean; overload; static;
    class function IsNan(const AValue: Double): Boolean; overload; static;
    class function IsInfinity(const AValue: Double): Boolean; overload; static;
    class function IsNegativeInfinity(const AValue: Double): Boolean; overload; static;
    class function IsPositiveInfinity(const AValue: Double): Boolean; overload; static;
    function ToString: string; overload;
    function ToString(const AFormatSettings: TFormatSettings): string; overload;
    function ToString(const AFormat: TFloatFormat; const APrecision, ADigits: Integer): string; overload;
    function IsNan: Boolean; overload;
    function IsInfinity: Boolean; overload;
    function IsNegativeInfinity: Boolean; overload;
    function IsPositiveInfinity: Boolean; overload;
  end;

{$SCOPEDENUMS ON}
  { B.ToString(TUseBoolStrs.True): 'True', 'False'; else '-1', '0' }
  TUseBoolStrs = (False, True);
{$SCOPEDENUMS OFF}
  TBooleanHelper = type helper for Boolean
  public
    class function Size: Integer; static;
    class function ToString(const AValue: Boolean; UseBoolStrs: TUseBoolStrs = TUseBoolStrs.False): string; overload; static;
    class function Parse(const S: string): Boolean; static;
    class function TryToParse(const S: string; out AValue: Boolean): Boolean; static;
    function ToString(UseBoolStrs: TUseBoolStrs = TUseBoolStrs.False): string; overload;
    function ToInteger: Integer;
  end;

  TGUIDHelper = record helper for TGUID
  public
    class function Create(const S: string): TGUID; overload; static;
    class function Create(A: Cardinal; B, C: Word; D, E, F, G, H, I, J, K: Byte): TGUID; overload; static;
    class function NewGuid: TGUID; static;
    class function Empty: TGUID; static;
    function IsEmpty: Boolean;
    function ToString: string;
  end;
