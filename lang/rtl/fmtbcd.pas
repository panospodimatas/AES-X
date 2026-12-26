unit FmtBCD;
{ gxPascal's FmtBCD: TBCD, Delphi's and Free Pascal's packed decimal number -- up to 64 digits, up to
  63 of them after the point, two to a byte -- with its arithmetic, its conversions, FormatBCD and
  Variants holding one. The arithmetic is done on numbers unpacked to a digit a byte (TDigits) and
  is exact; a result longer than a TBCD is rounded, half up. }

{$MODE DELPHI}
{$H+}

interface

uses
  SysUtils, Variants;

const
  MaxStringDigits = 100;
  _NoDecimal = -255;
  _DefaultDecimals = 10;
  MaxFmtBCDFractionSize = 64;
  MaxFmtBCDDigits = 32;
  DefaultFmtBCDScale = 6;
  MaxBCDPrecision = 18;
  MaxBCDScale = 4;

type
  FmtBCDStringtype = string;

  PBCD = ^TBCD;
  { Precision: how many digits; SignSpecialPlaces: the sign's bit ($80) and how many digits are after
    the point; Fraction: the digits, the first one in the first byte's high half }
  TBCD = packed record
    Precision: Byte;
    SignSpecialPlaces: Byte;
    Fraction: packed array[0..31] of Byte;
    class operator Implicit(V: Byte): TBCD;
    class operator Implicit(V: Word): TBCD;
    class operator Implicit(V: LongWord): TBCD;
    class operator Implicit(V: QWord): TBCD;
    class operator Implicit(V: ShortInt): TBCD;
    class operator Implicit(V: SmallInt): TBCD;
    class operator Implicit(V: LongInt): TBCD;
    class operator Implicit(V: Int64): TBCD;
    class operator Implicit(V: Single): TBCD;
    class operator Implicit(V: Double): TBCD;
    class operator Implicit(const V: string): TBCD;
    class operator Implicit(const V: TBCD): Byte;
    class operator Implicit(const V: TBCD): Word;
    class operator Implicit(const V: TBCD): LongWord;
    class operator Implicit(const V: TBCD): QWord;
    class operator Implicit(const V: TBCD): ShortInt;
    class operator Implicit(const V: TBCD): SmallInt;
    class operator Implicit(const V: TBCD): LongInt;
    class operator Implicit(const V: TBCD): Int64;
    class operator Implicit(const V: TBCD): Single;
    class operator Implicit(const V: TBCD): Double;
    class operator Implicit(const V: TBCD): string;
    class operator Add(const A, B: TBCD): TBCD;
    class operator Subtract(const A, B: TBCD): TBCD;
    class operator Multiply(const A, B: TBCD): TBCD;
    class operator Divide(const A, B: TBCD): TBCD;
    class operator Negative(const A: TBCD): TBCD;
    class operator Equal(const A, B: TBCD): Boolean;
    class operator NotEqual(const A, B: TBCD): Boolean;
    class operator LessThan(const A, B: TBCD): Boolean;
    class operator LessThanOrEqual(const A, B: TBCD): Boolean;
    class operator GreaterThan(const A, B: TBCD): Boolean;
    class operator GreaterThanOrEqual(const A, B: TBCD): Boolean;
  end;

  EBCDException = class(Exception);
  EBCDOverflowException = class(EBCDException);
  EBCDNotImplementedException = class(EBCDException);

function BCDPrecision(const BCD: TBCD): Word;
function BCDScale(const BCD: TBCD): Word;
function IsBCDNegative(const BCD: TBCD): Boolean;

procedure BCDNegate(var BCD: TBCD);
{ InBCD with at most Places digits after the point; False if some had to go }
function NormalizeBCD(const InBCD: TBCD; var OutBCD: TBCD; const Precision, Places: Integer): Boolean;

{ Numbers of the other kinds go in as TBCDs, by the conversions }
procedure BCDAdd(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
procedure BCDSubtract(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
procedure BCDMultiply(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
procedure BCDDivide(const Dividend, Divisor: TBCD; var BCDout: TBCD);

procedure VarFmtBCDCreate(var ADest: Variant; const ABCD: TBCD); overload;
function VarFmtBCDCreate: Variant; overload;
function VarFmtBCDCreate(const AValue: string; Precision, Scale: Word): Variant; overload;
function VarFmtBCDCreate(const AValue: Double; Precision: Word = 18; Scale: Word = 4): Variant; overload;
function VarFmtBCDCreate(const ABCD: TBCD): Variant; overload;
function VarIsFmtBCD(const AValue: Variant): Boolean;
function VarFmtBCD: TVarType;

function StrToBCD(const AValue: string): TBCD; overload;
function StrToBCD(const AValue: string; const Format: TFormatSettings): TBCD; overload;
function TryStrToBCD(const AValue: string; var BCD: TBCD): Boolean; overload;
function TryStrToBCD(const AValue: string; var BCD: TBCD; const Format: TFormatSettings): Boolean; overload;
function DoubleToBCD(const AValue: Double): TBCD; overload;
procedure DoubleToBCD(const AValue: Double; var BCD: TBCD); overload;
function IntegerToBCD(const AValue: Int64): TBCD;
function VarToBCD(const AValue: Variant): TBCD;
function CurrToBCD(const Curr: Currency; var BCD: TBCD; Precision: Integer = 32;
  Decimals: Integer = 4): Boolean; overload;
function CurrToBCD(const Curr: Currency): TBCD; overload;

function BCDToStr(const BCD: TBCD): string; overload;
function BCDToStr(const BCD: TBCD; const Format: TFormatSettings): string; overload;
function BCDToDouble(const BCD: TBCD): Double;
function BCDToInteger(const BCD: TBCD; Truncate: Boolean = False): Int64;
function BCDToCurr(const BCD: TBCD; var Curr: Currency): Boolean;

function BCDToStrF(const BCD: TBCD; Format: TFloatFormat; const Precision, Digits: Integer): string;
{ As FormatFloat formats: up to three parts, for numbers above, below and equal to 0 }
function FormatBCD(const Format: string; BCD: TBCD): string;

{ -1: BCD1 is the smaller one, 0: they are equal, 1: it is the larger one }
function BCDCompare(const BCD1, BCD2: TBCD): Integer;

function NullBCD: TBCD;
function ZeroBCD: TBCD;
function OneBCD: TBCD;

implementation

const
  SignBit = $80;
  PlacesMask = $3F;
  MaxDigits = 64;

type
  { A number a digit a byte: Count digits, the first IntCount of them before the point }
  TDigits = record
    Neg: Boolean;
    IntCount: Integer;
    Count: Integer;
    D: array[0..263] of Byte;
  end;

  { What a Variant with a TBCD holds }
  TBCDHolder = class(TInterfacedObject, INPVarCustom)
  private
    FValue: TBCD;
  public
    constructor Create(const AValue: TBCD);
    function ToText: string;
    function ToFloat: Double;
    function Data: Pointer;
  end;

{ --- packed and unpacked --- }

procedure ClearDigits(var N: TDigits);
begin
  FillChar(N, SizeOf(N), 0);
end;

procedure Unpack(const BCD: TBCD; var N: TDigits);
var
  I, Places: Integer;
  B: Byte;
begin
  ClearDigits(N);
  N.Neg := BCD.SignSpecialPlaces and SignBit <> 0;
  Places := BCD.SignSpecialPlaces and PlacesMask;
  N.Count := BCD.Precision;
  if N.Count > MaxDigits then
    N.Count := MaxDigits;
  for I := 0 to N.Count - 1 do
  begin
    B := BCD.Fraction[I div 2];
    if Odd(I) then
      N.D[I] := B and $0F
    else
      N.D[I] := B shr 4;
  end;
  { fewer digits than places: 0s between the point and the first one }
  if Places > N.Count then
  begin
    Move(N.D[0], N.D[Places - N.Count], N.Count);
    FillChar(N.D[0], Places - N.Count, 0);
    N.Count := Places;
  end;
  N.IntCount := N.Count - Places;
end;

{ Only the first Keep digits, the last one rounded; a carry past the first one makes a digit more }
procedure RoundAt(var N: TDigits; Keep: Integer);
var
  I: Integer;
  Up: Boolean;
begin
  if (Keep >= N.Count) or (Keep < 0) then
    Exit;
  Up := N.D[Keep] >= 5;
  N.Count := Keep;
  I := Keep - 1;
  while Up and (I >= 0) do
  begin
    if N.D[I] = 9 then
      N.D[I] := 0
    else
    begin
      Inc(N.D[I]);
      Up := False;
    end;
    Dec(I);
  end;
  if Up then
  begin
    Move(N.D[0], N.D[1], N.Count);
    N.D[0] := 1;
    Inc(N.Count);
    Inc(N.IntCount);
  end;
end;

{ Without the 0s that say nothing: before the point's first digit and at the end after it }
procedure Trim0(var N: TDigits);
var
  Lead: Integer;
begin
  Lead := 0;
  while (Lead < N.IntCount) and (N.D[Lead] = 0) do
    Inc(Lead);
  if Lead > 0 then
  begin
    Move(N.D[Lead], N.D[0], N.Count - Lead);
    Dec(N.Count, Lead);
    Dec(N.IntCount, Lead);
  end;
  while (N.Count > N.IntCount) and (N.D[N.Count - 1] = 0) do
    Dec(N.Count);
end;

function Pack(var N: TDigits; var BCD: TBCD): Boolean;
var
  I: Integer;
begin
  FillChar(BCD, SizeOf(BCD), 0);
  Trim0(N);
  if N.Count - N.IntCount > MaxDigits - 1 then
    RoundAt(N, N.IntCount + MaxDigits - 1);
  if (N.Count > MaxDigits) and (N.IntCount <= MaxDigits) then
    RoundAt(N, MaxDigits);
  Trim0(N);
  Result := N.IntCount <= MaxDigits;
  if not Result or (N.Count = 0) then
    Exit;
  BCD.Precision := N.Count;
  BCD.SignSpecialPlaces := N.Count - N.IntCount;
  if N.Neg then
    BCD.SignSpecialPlaces := BCD.SignSpecialPlaces or SignBit;
  for I := 0 to N.Count - 1 do
    if Odd(I) then
      BCD.Fraction[I div 2] := BCD.Fraction[I div 2] or N.D[I]
    else
      BCD.Fraction[I div 2] := N.D[I] shl 4;
end;

procedure PackOr(var N: TDigits; var BCD: TBCD; const Where: string);
begin
  if not Pack(N, BCD) then
    raise EBCDOverflowException.Create('in ' + Where);
end;

function IsZero(const N: TDigits): Boolean;
var
  I: Integer;
begin
  for I := 0 to N.Count - 1 do
    if N.D[I] <> 0 then
      Exit(False);
  Result := True;
end;

{ Both with as many digits before the point and after it, and one 0 before them for a carry }
procedure Align(var A, B: TDigits);

  procedure Widen(var N: TDigits; IntCount, Places: Integer);
  var
    Pad: Integer;
  begin
    Pad := IntCount - N.IntCount;
    Move(N.D[0], N.D[Pad], N.Count);
    FillChar(N.D[0], Pad, 0);
    N.IntCount := IntCount;
    N.Count := N.Count + Pad;
    while N.Count < IntCount + Places do
    begin
      N.D[N.Count] := 0;
      Inc(N.Count);
    end;
  end;

var
  IntCount, Places: Integer;
begin
  IntCount := A.IntCount;
  if B.IntCount > IntCount then
    IntCount := B.IntCount;
  Places := A.Count - A.IntCount;
  if B.Count - B.IntCount > Places then
    Places := B.Count - B.IntCount;
  Widen(A, IntCount + 1, Places);
  Widen(B, IntCount + 1, Places);
end;

{ For two aligned ones, without their signs }
function CompareDigits(const A, B: TDigits): Integer;
var
  I: Integer;
begin
  for I := 0 to A.Count - 1 do
    if A.D[I] <> B.D[I] then
      Exit(Ord(A.D[I] > B.D[I]) * 2 - 1);
  Result := 0;
end;

procedure AddDigits(var A: TDigits; const B: TDigits);
var
  I, V, Carry: Integer;
begin
  Carry := 0;
  for I := A.Count - 1 downto 0 do
  begin
    V := A.D[I] + B.D[I] + Carry;
    Carry := V div 10;
    A.D[I] := V mod 10;
  end;
end;

{ A - B in R; A isn't the smaller one }
procedure SubDigits(const A, B: TDigits; var R: TDigits);
var
  I, V, Borrow: Integer;
begin
  R := A;
  Borrow := 0;
  for I := A.Count - 1 downto 0 do
  begin
    V := A.D[I] - B.D[I] - Borrow;
    Borrow := Ord(V < 0);
    R.D[I] := V + Borrow * 10;
  end;
end;

procedure Sum(const BCD1, BCD2: TBCD; Negate2: Boolean; var Res: TBCD; const Where: string);
var
  A, B, R: TDigits;
begin
  Unpack(BCD1, A);
  Unpack(BCD2, B);
  B.Neg := B.Neg xor Negate2;
  Align(A, B);
  if A.Neg = B.Neg then
  begin
    AddDigits(A, B);
    R := A;
  end
  else if CompareDigits(A, B) >= 0 then
    SubDigits(A, B, R)
  else
    SubDigits(B, A, R);
  PackOr(R, Res, Where);
end;

{ --- about a number --- }

function BCDPrecision(const BCD: TBCD): Word;
begin
  Result := BCD.Precision;
end;

function BCDScale(const BCD: TBCD): Word;
begin
  Result := BCD.SignSpecialPlaces and PlacesMask;
end;

function IsBCDNegative(const BCD: TBCD): Boolean;
begin
  Result := BCD.SignSpecialPlaces and SignBit <> 0;
end;

function NullBCD: TBCD;
begin
  FillChar(Result, SizeOf(Result), 0);
end;

function ZeroBCD: TBCD;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Precision := 1;
end;

function OneBCD: TBCD;
begin
  FillChar(Result, SizeOf(Result), 0);
  Result.Precision := 1;
  Result.Fraction[0] := $10;
end;

function BCDCompare(const BCD1, BCD2: TBCD): Integer;
var
  A, B: TDigits;
begin
  Unpack(BCD1, A);
  Unpack(BCD2, B);
  if IsZero(A) then
    A.Neg := False;
  if IsZero(B) then
    B.Neg := False;
  if A.Neg <> B.Neg then
    Result := 1 - 2 * Ord(A.Neg)
  else
  begin
    Align(A, B);
    Result := CompareDigits(A, B);
    if A.Neg then
      Result := -Result;
  end;
end;

{ --- arithmetic --- }

procedure BCDNegate(var BCD: TBCD);
begin
  if BCD.Precision <> 0 then
    BCD.SignSpecialPlaces := BCD.SignSpecialPlaces xor SignBit;
end;

function NormalizeBCD(const InBCD: TBCD; var OutBCD: TBCD; const Precision, Places: Integer): Boolean;
var
  N: TDigits;
begin
  if (Precision < 0) or (Precision > MaxFmtBCDFractionSize) or (Places < 0) or
    (Places >= MaxFmtBCDFractionSize) then
    raise ERangeError.Create('Range check error');
  Result := BCDScale(InBCD) <= Places;
  if Result then
    OutBCD := InBCD
  else
  begin
    Unpack(InBCD, N);
    N.Count := N.IntCount + Places;
    PackOr(N, OutBCD, 'NormalizeBCD');
  end;
end;

procedure BCDAdd(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
begin
  Sum(BCDin1, BCDin2, False, BCDout, 'BCDAdd');
end;

procedure BCDSubtract(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
begin
  Sum(BCDin1, BCDin2, True, BCDout, 'BCDSubtract');
end;

procedure BCDMultiply(const BCDin1, BCDin2: TBCD; var BCDout: TBCD);
var
  A, B, R: TDigits;
  I, J, V, Carry: Integer;
begin
  Unpack(BCDin1, A);
  Unpack(BCDin2, B);
  ClearDigits(R);
  R.Neg := A.Neg xor B.Neg;
  R.Count := A.Count + B.Count;
  R.IntCount := A.IntCount + B.IntCount;
  for I := A.Count - 1 downto 0 do
  begin
    Carry := 0;
    for J := B.Count - 1 downto 0 do
    begin
      V := R.D[I + J + 1] + A.D[I] * B.D[J] + Carry;
      Carry := V div 10;
      R.D[I + J + 1] := V mod 10;
    end;
    if B.Count > 0 then
      R.D[I] := Carry;
  end;
  PackOr(R, BCDout, 'BCDMultiply');
end;

{ The remainder's next digit: Rest * 10 + Digit, how many times the divisor goes in it and what is
  left. Rest has the divisor's length and one digit before it }
function DivideStep(var Rest: TDigits; const Divisor: TDigits; Digit: Byte): Byte;
var
  R: TDigits;
begin
  Move(Rest.D[1], Rest.D[0], Rest.Count - 1);
  Rest.D[Rest.Count - 1] := Digit;
  Result := 0;
  while CompareDigits(Rest, Divisor) >= 0 do
  begin
    SubDigits(Rest, Divisor, R);
    Rest := R;
    Inc(Result);
  end;
end;

procedure BCDDivide(const Dividend, Divisor: TBCD; var BCDout: TBCD);
var
  A, B, Rest, R: TDigits;
  Lead, K, Point: Integer;
  Digit: Byte;
begin
  Unpack(Divisor, B);
  if IsZero(B) then
    raise EBCDException.Create('Division by zero');
  Unpack(Dividend, A);
  ClearDigits(R);
  R.Neg := A.Neg xor B.Neg;
  { both without their points: the quotient's comes this far }
  Point := A.IntCount + B.Count - B.IntCount;
  { the divisor from its first digit, a 0 before it }
  Lead := 0;
  while B.D[Lead] = 0 do
    Inc(Lead);
  Dec(B.Count, Lead);
  Move(B.D[Lead], B.D[1], B.Count);
  B.D[0] := 0;
  Inc(B.Count);
  ClearDigits(Rest);
  Rest.Count := B.Count;
  K := 0;
  while (K < Point) or (K < A.Count) or ((K < Point + MaxDigits) and not IsZero(Rest)) do
  begin
    Digit := 0;
    if K < A.Count then
      Digit := A.D[K];
    R.D[K] := DivideStep(Rest, B, Digit);
    Inc(K);
  end;
  R.Count := K;
  R.IntCount := Point;
  PackOr(R, BCDout, 'BCDDivide');
end;

{ --- from the other kinds --- }

function TryStrToBCD(const AValue: string; var BCD: TBCD; const Format: TFormatSettings): Boolean;
var
  N: TDigits;
  S: string;
  I, Exponent, Pad: Integer;
  Ch: Char;
  Point: Boolean;
begin
  FillChar(BCD, SizeOf(BCD), 0);
  S := Trim(AValue);
  Result := True;
  if S = '' then
    Exit;
  Result := False;
  ClearDigits(N);
  Exponent := 0;
  Point := False;
  I := 1;
  if S[1] in ['+', '-'] then
  begin
    N.Neg := S[1] = '-';
    Inc(I);
  end;
  while I <= Length(S) do
  begin
    Ch := S[I];
    if Ch in ['0'..'9'] then
    begin
      if N.Count < 200 then
      begin
        { a 0 at the start is no digit }
        if (Ch <> '0') or (N.Count > 0) or Point then
        begin
          N.D[N.Count] := Ord(Ch) - Ord('0');
          Inc(N.Count);
          if not Point then
            Inc(N.IntCount);
        end;
      end
      else if not Point then
        Exit;
    end
    else if Ch = Format.DecimalSeparator then
    begin
      if Point then
        Exit;
      Point := True;
    end
    else if Ch in ['e', 'E'] then
    begin
      S := Copy(S, I + 1, MaxInt);
      if (S <> '') and not TryStrToInt(S, Exponent) or (Abs(Exponent) > 999) then
        Exit;
      Break;
    end
    else if (Ch <> Format.ThousandSeparator) or (Ch = #0) then
      Exit;
    Inc(I);
  end;
  Trim0(N);
  if N.Count > 0 then
  begin
    { the point moved by the exponent, 0s put where it comes before or after the digits }
    N.IntCount := N.IntCount + Exponent;
    if N.IntCount < 0 then
    begin
      Pad := -N.IntCount;
      if Pad > MaxDigits then
      begin
        Result := True;
        Exit;
      end;
      if N.Count > 196 - Pad then
        N.Count := 196 - Pad;
      Move(N.D[0], N.D[Pad], N.Count);
      FillChar(N.D[0], Pad, 0);
      N.IntCount := 0;
      Inc(N.Count, Pad);
    end;
    if N.IntCount > 200 then
      Exit;
    while N.Count < N.IntCount do
    begin
      N.D[N.Count] := 0;
      Inc(N.Count);
    end;
  end;
  Result := Pack(N, BCD);
end;

function TryStrToBCD(const AValue: string; var BCD: TBCD): Boolean;
begin
  Result := TryStrToBCD(AValue, BCD, DefaultFormatSettings);
end;

function StrToBCD(const AValue: string; const Format: TFormatSettings): TBCD;
begin
  if not TryStrToBCD(AValue, Result, Format) then
    raise EBCDException.CreateFmt('"%s" is not a valid BCD value', [AValue]);
end;

function StrToBCD(const AValue: string): TBCD;
begin
  Result := StrToBCD(AValue, DefaultFormatSettings);
end;

procedure DoubleToBCD(const AValue: Double; var BCD: TBCD);
var
  FS: TFormatSettings;
  S: string;
begin
  FS := DefaultFormatSettings;
  FS.DecimalSeparator := '.';
  FS.ThousandSeparator := #0;
  { the fewest digits that say the same number }
  S := FloatToStrF(AValue, ffExponent, 15, 2, FS);
  if StrToFloat(S, FS) <> AValue then
    S := FloatToStrF(AValue, ffExponent, 16, 2, FS);
  if StrToFloat(S, FS) <> AValue then
    S := FloatToStrF(AValue, ffExponent, 17, 2, FS);
  BCD := StrToBCD(S, FS);
end;

function DoubleToBCD(const AValue: Double): TBCD;
begin
  DoubleToBCD(AValue, Result);
end;

function UIntToBCD(V: QWord; Neg: Boolean): TBCD;
var
  N: TDigits;
  I: Integer;
begin
  if V = 0 then
    Exit(ZeroBCD);
  ClearDigits(N);
  N.Neg := Neg;
  N.Count := 20;
  N.IntCount := 20;
  for I := 19 downto 0 do
  begin
    N.D[I] := V mod 10;
    V := V div 10;
  end;
  Pack(N, Result);
end;

function IntegerToBCD(const AValue: Int64): TBCD;
begin
  if AValue < 0 then
    Result := UIntToBCD(QWord(-(AValue + 1)) + 1, True)
  else
    Result := UIntToBCD(QWord(AValue), False);
end;

function CurrToBCD(const Curr: Currency; var BCD: TBCD; Precision: Integer = 32;
  Decimals: Integer = 4): Boolean;
var
  N: TDigits;
  I: Integer;
begin
  { a Currency's four places as a whole number }
  BCD := IntegerToBCD(Round(Curr * 10000));
  Unpack(BCD, N);
  while N.Count < 4 do
  begin
    Move(N.D[0], N.D[1], N.Count);
    N.D[0] := 0;
    Inc(N.Count);
  end;
  N.IntCount := N.Count - 4;
  Result := True;
  if Decimals < 4 then
  begin
    for I := N.IntCount + Decimals to N.Count - 1 do
      if N.D[I] <> 0 then
        Result := False;
    N.Count := N.IntCount + Decimals;
  end;
  Pack(N, BCD);
end;

function CurrToBCD(const Curr: Currency): TBCD;
begin
  CurrToBCD(Curr, Result);
end;

function VarToBCD(const AValue: Variant): TBCD;
begin
  if VarIsFmtBCD(AValue) then
    Result := PBCD(VarCustomData(AValue))^
  else
    case VarType(AValue) of
      varEmpty: Result := NullBCD;
      varCurrency: Result := CurrToBCD(AValue);
      varSingle, varDouble, varDate: Result := DoubleToBCD(AValue);
      varQWord: Result := UIntToBCD(AValue, False);
      varBoolean: Result := IntegerToBCD(-Ord(Boolean(AValue)));
      varString, varOleStr, varUString: Result := StrToBCD(string(AValue));
    else
      if not VarIsOrdinal(AValue) then
        raise EBCDNotImplementedException.Create('not implemented');
      Result := IntegerToBCD(AValue);
    end;
end;

{ --- to the other kinds --- }

{ The digits From..From + Count - 1, 0s for those there aren't }
function DigitText(const N: TDigits; From, Count: Integer): string;
var
  I: Integer;
begin
  Result := StringOfChar('0', Count);
  for I := 1 to Count do
    if From + I - 1 < N.Count then
      Result[I] := Chr(Ord('0') + N.D[From + I - 1]);
end;

function IntText(const N: TDigits): string;
begin
  Result := DigitText(N, 0, N.IntCount);
  if Result = '' then
    Result := '0';
end;

function BCDToStr(const BCD: TBCD; const Format: TFormatSettings): string;
var
  N: TDigits;
begin
  Unpack(BCD, N);
  Result := IntText(N);
  if N.Count > N.IntCount then
    Result := Result + Format.DecimalSeparator + DigitText(N, N.IntCount, N.Count - N.IntCount);
  if N.Neg then
    Result := '-' + Result;
end;

function BCDToStr(const BCD: TBCD): string;
begin
  Result := BCDToStr(BCD, DefaultFormatSettings);
end;

function BCDToDouble(const BCD: TBCD): Double;
var
  FS: TFormatSettings;
begin
  FS := DefaultFormatSettings;
  FS.DecimalSeparator := '.';
  Result := StrToFloat(BCDToStr(BCD, FS), FS);
end;

function BCDToInteger(const BCD: TBCD; Truncate: Boolean = False): Int64;
var
  N: TDigits;
  I: Integer;
begin
  Unpack(BCD, N);
  if not Truncate then
    RoundAt(N, N.IntCount);
  { counted below 0, where the smallest Int64 has a place too }
  Result := 0;
  for I := 0 to N.IntCount - 1 do
    Result := Result * 10 - N.D[I];
  if not N.Neg then
    Result := -Result;
end;

function BCDToCurr(const BCD: TBCD; var Curr: Currency): Boolean;
var
  N: TDigits;
begin
  Result := BCDPrecision(BCD) - BCDScale(BCD) <= 15;
  if not Result then
    Exit;
  Unpack(BCD, N);
  RoundAt(N, N.IntCount + 4);
  Curr := StrToInt64(DigitText(N, 0, N.IntCount + 4)) / 10000;
  if N.Neg then
    Curr := -Curr;
end;

{ --- formatted --- }

{ A , (the settings' own) before each three digits from the right }
function Thousands(const S: string): string;
var
  I: Integer;
begin
  Result := S;
  if DefaultFormatSettings.ThousandSeparator = #0 then
    Exit;
  I := Length(S) - 2;
  while I > 1 do
  begin
    Insert(DefaultFormatSettings.ThousandSeparator, Result, I);
    Dec(I, 3);
  end;
end;

{ Without its sign, Digits places, , at the thousands if asked for }
function FixedText(N: TDigits; Digits: Integer; Group: Boolean): string;
begin
  if Digits < 0 then
    Digits := 0;
  RoundAt(N, N.IntCount + Digits);
  Result := IntText(N);
  if Group then
    Result := Thousands(Result);
  if Digits > 0 then
    Result := Result + DefaultFormatSettings.DecimalSeparator + DigitText(N, N.IntCount, Digits);
end;

function ExponentText(N: TDigits; Precision, Digits: Integer): string;
var
  First, E: Integer;
begin
  if Precision < 1 then
    Precision := 1;
  First := 0;
  while (First < N.Count) and (N.D[First] = 0) do
    Inc(First);
  if First = N.Count then
  begin
    First := 0;
    E := 0;
    N.Count := 0;
  end
  else
  begin
    E := N.IntCount;
    RoundAt(N, First + Precision);
    { a carry past the first digit: a new first one }
    if N.IntCount > E then
      First := 0;
    if (First > 0) and (N.D[First - 1] <> 0) then
      Dec(First);
    E := N.IntCount - First - 1;
  end;
  Result := DigitText(N, First, 1);
  if Precision > 1 then
    Result := Result + DefaultFormatSettings.DecimalSeparator + DigitText(N, First + 1, Precision - 1);
  if E < 0 then
    Result := Result + SysUtils.Format('E%.*d', [Digits, E])
  else
    Result := Result + SysUtils.Format('E+%.*d', [Digits, E]);
end;

{ S, a number without its sign, with the currency where the settings put it: $ stands for the
  currency, n for the number }
function CurrencyText(const S: string; Neg: Boolean): string;
const
  Above: array[0..3] of string = ('$n', 'n$', '$ n', 'n $');
  Below: array[0..15] of string = ('($n)', '-$n', '$-n', '$n-', '(n$)', '-n$', 'n-$', 'n$-', '-n $',
    '-$ n', 'n $-', '$ n-', '$ -n', 'n- $', '($ n)', '(n $)');
var
  Form: string;
  I: Integer;
begin
  if Neg then
    Form := Below[DefaultFormatSettings.NegCurrFormat and 15]
  else
    Form := Above[DefaultFormatSettings.CurrencyFormat and 3];
  Result := '';
  for I := 1 to Length(Form) do
    case Form[I] of
      '$': Result := Result + DefaultFormatSettings.CurrencyString;
      'n': Result := Result + S;
    else
      Result := Result + Form[I];
    end;
end;

function BCDToStrF(const BCD: TBCD; Format: TFloatFormat; const Precision, Digits: Integer): string;
var
  N: TDigits;
begin
  if Format = ffGeneral then
    Exit(BCDToStr(BCD));
  Unpack(BCD, N);
  case Format of
    ffExponent: Result := ExponentText(N, Precision, Digits);
    ffFixed: Result := FixedText(N, Digits, False);
  else
    Result := FixedText(N, Digits, True);
  end;
  if Format = ffCurrency then
    Result := CurrencyText(Result, N.Neg)
  else if N.Neg then
    Result := '-' + Result;
end;

{ The Index'th of Format's parts, which ; outside quotes ends }
function FormatPart(const Format: string; Index: Integer; out Found: Boolean): string;
var
  I, Part: Integer;
  Quote: Char;
begin
  Result := '';
  Part := 1;
  Quote := #0;
  for I := 1 to Length(Format) do
  begin
    if Quote <> #0 then
    begin
      if Format[I] = Quote then
        Quote := #0;
    end
    else if Format[I] in ['''', '"'] then
      Quote := Format[I]
    else if Format[I] = ';' then
    begin
      Inc(Part);
      Continue;
    end;
    if Part = Index then
      Result := Result + Format[I];
  end;
  Found := (Part >= Index) and (Result <> '');
end;

{ Part in signs a character each: quoted text and text as it is keep theirs, the digits' places are
  #1 (for 0) and #2 (for #), the point is #3; a , leaves nothing but Group }
function FormatSigns(const Part: string; out Group: Boolean): string;
var
  I: Integer;
  Quote: Char;
  HasPoint: Boolean;
begin
  Result := '';
  Group := False;
  HasPoint := False;
  Quote := #0;
  for I := 1 to Length(Part) do
    if Quote <> #0 then
    begin
      if Part[I] = Quote then
        Quote := #0
      else
        Result := Result + Part[I];
    end
    else
      case Part[I] of
        '''', '"': Quote := Part[I];
        ',': Group := True;
        '0': Result := Result + #1;
        '#': Result := Result + #2;
        '.':
          if not HasPoint then
          begin
            HasPoint := True;
            Result := Result + #3;
          end;
      else
        Result := Result + Part[I];
      end;
end;

{ The digits after the point into the signs after it }
function PlaceDecimals(const Signs, Digits: string): string;
var
  I, K: Integer;
begin
  Result := '';
  K := 0;
  for I := 1 to Length(Signs) do
    if Signs[I] in [#1, #2] then
    begin
      Inc(K);
      if K <= Length(Digits) then
        Result := Result + Digits[K]
      else if Signs[I] = #1 then
        Result := Result + '0';
    end
    else
      Result := Result + Signs[I];
end;

{ The digits before the point into the signs before it, from the right; those that are left, and the
  sign, go before the first place }
function PlaceInteger(const Signs, Digits: string; Group: Boolean; const Sign: string): string;
var
  I, First, K, Done: Integer;

  procedure Digit;
  begin
    if Group and (Done > 0) and (Done mod 3 = 0) and (DefaultFormatSettings.ThousandSeparator <> #0) then
      Result := DefaultFormatSettings.ThousandSeparator + Result;
    Result := Digits[K] + Result;
    Dec(K);
    Inc(Done);
  end;

begin
  Result := '';
  K := Length(Digits);
  Done := 0;
  First := 1;
  while (First <= Length(Signs)) and not (Signs[First] in [#1, #2]) do
    Inc(First);
  if First > Length(Signs) then
  begin
    { no place at all: at the end }
    while K > 0 do
      Digit;
    Exit(Signs + Sign + Result);
  end;
  for I := Length(Signs) downto 1 do
  begin
    if not (Signs[I] in [#1, #2]) then
      Result := Signs[I] + Result
    else if K > 0 then
    begin
      if (Signs[I] = #2) and (Digits = '0') then
        K := 0
      else
        Digit;
    end
    else if Signs[I] = #1 then
      Result := '0' + Result;
    if I = First then
    begin
      while K > 0 do
        Digit;
      Result := Sign + Result;
    end;
  end;
end;

function FormatBCD(const Format: string; BCD: TBCD): string;
var
  N: TDigits;
  Part, Signs, Sign: string;
  Wanted, Point, Places, I: Integer;
  Found, Group: Boolean;
begin
  case BCDCompare(BCD, NullBCD) of
    0: Wanted := 3;
    1: Wanted := 1;
  else
    Wanted := 2;
  end;
  Sign := '';
  Part := FormatPart(Format, Wanted, Found);
  if not Found then
  begin
    Part := FormatPart(Format, 1, Found);
    if Wanted = 2 then
      Sign := '-';
  end;
  Unpack(BCD, N);
  N.Neg := False;
  if not Found then
    Exit(Sign + FixedText(N, N.Count - N.IntCount, False));
  Signs := FormatSigns(Part, Group);
  Point := Pos(#3, Signs);
  Places := 0;
  if Point > 0 then
    for I := Point + 1 to Length(Signs) do
      if Signs[I] in [#1, #2] then
        Inc(Places);
  if N.Count - N.IntCount < Places then
    Places := N.Count - N.IntCount;
  RoundAt(N, N.IntCount + Places);
  if Point = 0 then
    Result := PlaceInteger(Signs, IntText(N), Group, Sign)
  else
  begin
    Result := PlaceInteger(Copy(Signs, 1, Point - 1), IntText(N), Group, Sign);
    if Point < Length(Signs) then
      Result := Result + DefaultFormatSettings.DecimalSeparator +
        PlaceDecimals(Copy(Signs, Point + 1, MaxInt), DigitText(N, N.IntCount, Places));
  end;
end;

{ --- in Variants --- }

constructor TBCDHolder.Create(const AValue: TBCD);
begin
  inherited Create;
  FValue := AValue;
end;

function TBCDHolder.ToText: string;
begin
  Result := BCDToStr(FValue);
end;

function TBCDHolder.ToFloat: Double;
begin
  Result := BCDToDouble(FValue);
end;

function TBCDHolder.Data: Pointer;
begin
  Result := @FValue;
end;

function VarFmtBCD: TVarType;
begin
  Result := varCustomFirst;
end;

function VarFmtBCDCreate(const ABCD: TBCD): Variant;
begin
  Result := VarCustom(TBCDHolder.Create(ABCD), VarFmtBCD);
end;

procedure VarFmtBCDCreate(var ADest: Variant; const ABCD: TBCD);
begin
  ADest := VarFmtBCDCreate(ABCD);
end;

function VarFmtBCDCreate: Variant;
begin
  Result := VarFmtBCDCreate(NullBCD);
end;

function VarFmtBCDCreate(const AValue: string; Precision, Scale: Word): Variant;
begin
  Result := VarFmtBCDCreate(StrToBCD(AValue));
end;

function VarFmtBCDCreate(const AValue: Double; Precision: Word = 18; Scale: Word = 4): Variant;
begin
  Result := VarFmtBCDCreate(DoubleToBCD(AValue));
end;

function VarIsFmtBCD(const AValue: Variant): Boolean;
begin
  Result := (VarType(AValue) = varCustomFirst) and VarIsCustom(AValue);
end;

{ --- the operators --- }

class operator TBCD.Implicit(V: Byte): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: Word): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: LongWord): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: QWord): TBCD;
begin
  Result := UIntToBCD(V, False);
end;

class operator TBCD.Implicit(V: ShortInt): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: SmallInt): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: LongInt): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: Int64): TBCD;
begin
  Result := IntegerToBCD(V);
end;

class operator TBCD.Implicit(V: Single): TBCD;
begin
  Result := DoubleToBCD(V);
end;

class operator TBCD.Implicit(V: Double): TBCD;
begin
  Result := DoubleToBCD(V);
end;

class operator TBCD.Implicit(const V: string): TBCD;
begin
  Result := StrToBCD(V);
end;

class operator TBCD.Implicit(const V: TBCD): Byte;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): Word;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): LongWord;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): QWord;
begin
  Result := QWord(BCDToInteger(V));
end;

class operator TBCD.Implicit(const V: TBCD): ShortInt;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): SmallInt;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): LongInt;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): Int64;
begin
  Result := BCDToInteger(V);
end;

class operator TBCD.Implicit(const V: TBCD): Single;
begin
  Result := BCDToDouble(V);
end;

class operator TBCD.Implicit(const V: TBCD): Double;
begin
  Result := BCDToDouble(V);
end;

class operator TBCD.Implicit(const V: TBCD): string;
begin
  Result := BCDToStr(V);
end;

class operator TBCD.Add(const A, B: TBCD): TBCD;
begin
  BCDAdd(A, B, Result);
end;

class operator TBCD.Subtract(const A, B: TBCD): TBCD;
begin
  BCDSubtract(A, B, Result);
end;

class operator TBCD.Multiply(const A, B: TBCD): TBCD;
begin
  BCDMultiply(A, B, Result);
end;

class operator TBCD.Divide(const A, B: TBCD): TBCD;
begin
  BCDDivide(A, B, Result);
end;

class operator TBCD.Negative(const A: TBCD): TBCD;
begin
  Result := A;
  BCDNegate(Result);
end;

class operator TBCD.Equal(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) = 0;
end;

class operator TBCD.NotEqual(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) <> 0;
end;

class operator TBCD.LessThan(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) < 0;
end;

class operator TBCD.LessThanOrEqual(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) <= 0;
end;

class operator TBCD.GreaterThan(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) > 0;
end;

class operator TBCD.GreaterThanOrEqual(const A, B: TBCD): Boolean;
begin
  Result := BCDCompare(A, B) >= 0;
end;

end.
