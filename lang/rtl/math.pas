unit Math;
{ gxPascal's Math: the usual functions, from Delphi's and Free Pascal's documentation }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

const
  NaN = 0.0 / 0.0;
  Infinity = 1.0 / 0.0;
  NegInfinity = -1.0 / 0.0;
  MinDouble = 4.9406564584124654e-324;
  MaxDouble = 1.7976931348623157e+308;

type
  { the FPU's rounding, precision and exceptions (Free Pascal's and Delphi's) }
  TFPURoundingMode = (rmNearest, rmDown, rmUp, rmTruncate);
  TRoundingMode = TFPURoundingMode;
  TFPUPrecisionMode = (pmSingle, pmReserved, pmDouble, pmExtended);
  TFPUException = (exInvalidOp, exDenormalized, exZeroDivide, exOverflow, exUnderflow, exPrecision);
  TFPUExceptionMask = set of TFPUException;
  TArithmeticException = TFPUException;
  TArithmeticExceptionMask = TFPUExceptionMask;

  TValueSign = -1..1;
  TRoundToRange = -37..37;

function Min(A, B: Integer): Integer; overload;
function Min(A, B: Int64): Int64; overload;
function Min(A, B: Double): Double; overload;
function Max(A, B: Integer): Integer; overload;
function Max(A, B: Int64): Int64; overload;
function Max(A, B: Double): Double; overload;
function MinIntValue(const Data: array of Integer): Integer;
function MaxIntValue(const Data: array of Integer): Integer;
function MinValue(const Data: array of Double): Double;
function MaxValue(const Data: array of Double): Double;
function Sum(const Data: array of Double): Double;
function SumInt(const Data: array of Integer): Int64;
function Mean(const Data: array of Double): Double;
function Floor(X: Double): Int64;
function Ceil(X: Double): Int64;
function Power(Base, Exponent: Double): Double;
function IntPower(Base: Double; Exponent: Integer): Double;
function Log10(X: Double): Double;
function Log2(X: Double): Double;
function LogN(Base, X: Double): Double;
function Ln1p(X: Double): Double;
function Tan(X: Double): Double;
function Cotan(X: Double): Double;
function ArcSin(X: Double): Double;
function ArcCos(X: Double): Double;
function ArcTan2(Y, X: Double): Double;
function Sinh(X: Double): Double;
function Cosh(X: Double): Double;
function Tanh(X: Double): Double;
function Hypot(X, Y: Double): Double;
function DegToRad(Degrees: Double): Double;
function RadToDeg(Radians: Double): Double;
function Sign(X: Double): TValueSign; overload;
function Sign(X: Int64): TValueSign; overload;
function IsNan(X: Double): Boolean;
function IsInfinite(X: Double): Boolean;
function IsZero(X: Double): Boolean;
function SameValue(A, B: Double; Epsilon: Double = 0): Boolean;
function InRange(Value, AMin, AMax: Integer): Boolean; overload;
function InRange(Value, AMin, AMax: Double): Boolean; overload;
function EnsureRange(Value, AMin, AMax: Integer): Integer; overload;
function EnsureRange(Value, AMin, AMax: Double): Double; overload;
function RandomRange(AFrom, ATo: Integer): Integer;
function RoundTo(Value: Double; Digits: TRoundToRange): Double;
function SimpleRoundTo(Value: Double; Digits: TRoundToRange = -2): Double;
procedure DivMod(Dividend: Integer; Divisor: Word; var Result, Remainder: Word);
function Fmod(X, Y: Double): Double;

{ the rounding of real arithmetic and of conversions (C's fesetround); the mode before }
function GetRoundMode: TFPURoundingMode;
function SetRoundMode(const RoundMode: TFPURoundingMode): TFPURoundingMode;
{ kept, nothing changes: reals are C's double }
function GetPrecisionMode: TFPUPrecisionMode;
function SetPrecisionMode(const Precision: TFPUPrecisionMode): TFPUPrecisionMode;
{ exZeroDivide and exInvalidOp masked: a real division by 0 gives an infinity or NaN, not
  EZeroDivide or EInvalidOp; the others kept only }
function GetExceptionMask: TFPUExceptionMask;
function SetExceptionMask(const Mask: TFPUExceptionMask): TFPUExceptionMask;
procedure ClearExceptions(RaisePending: Boolean = True);

implementation

function c_pow(X, Y: Double): Double; external name 'pow';
function c_fegetround: Integer; external name 'fegetround';
function c_fesetround(Mode: Integer): Integer; external name 'fesetround';

const
  { C's FE_ rounding modes (fenv.h): nearest, down, up, toward zero; Windows' C library has
    MSVC's _RC_ values, the others x87's }
{$IFDEF MSWINDOWS}
  FeModes: array[TFPURoundingMode] of Integer = ($000, $100, $200, $300);
{$ELSE}
  FeModes: array[TFPURoundingMode] of Integer = ($000, $400, $800, $C00);
{$ENDIF}

var
  PrecisionMode: TFPUPrecisionMode = pmDouble;
  ExceptionMask: TFPUExceptionMask = [exDenormalized, exUnderflow, exPrecision];

function GetRoundMode: TFPURoundingMode;
var
  M: TFPURoundingMode;
  F: Integer;
begin
  F := c_fegetround;
  Result := rmNearest;
  for M := Low(TFPURoundingMode) to High(TFPURoundingMode) do
    if FeModes[M] = F then
      Result := M;
end;

function SetRoundMode(const RoundMode: TFPURoundingMode): TFPURoundingMode;
begin
  Result := GetRoundMode;
  c_fesetround(FeModes[RoundMode]);
end;

function GetPrecisionMode: TFPUPrecisionMode;
begin
  Result := PrecisionMode;
end;

function SetPrecisionMode(const Precision: TFPUPrecisionMode): TFPUPrecisionMode;
begin
  Result := PrecisionMode;
  PrecisionMode := Precision;
end;

function GetExceptionMask: TFPUExceptionMask;
begin
  Result := ExceptionMask;
end;

procedure np_fpumask(Mask: Integer); external;

function SetExceptionMask(const Mask: TFPUExceptionMask): TFPUExceptionMask;
var
  Bits: Integer;
begin
  Result := ExceptionMask;
  ExceptionMask := Mask;
  Bits := 0;
  if exInvalidOp in Mask then
    Bits := Bits or 1;
  if exZeroDivide in Mask then
    Bits := Bits or 4;
  np_fpumask(Bits);
end;

procedure ClearExceptions(RaisePending: Boolean = True);
begin
end;
function c_floor(X: Double): Double; external name 'floor';
function c_ceil(X: Double): Double; external name 'ceil';
function c_log10(X: Double): Double; external name 'log10';
function c_log2(X: Double): Double; external name 'log2';
function c_log1p(X: Double): Double; external name 'log1p';
function c_tan(X: Double): Double; external name 'tan';
function c_asin(X: Double): Double; external name 'asin';
function c_acos(X: Double): Double; external name 'acos';
function c_atan2(Y, X: Double): Double; external name 'atan2';
function c_sinh(X: Double): Double; external name 'sinh';
function c_cosh(X: Double): Double; external name 'cosh';
function c_tanh(X: Double): Double; external name 'tanh';
function c_hypot(X, Y: Double): Double; external name 'hypot';
function c_fmod(X, Y: Double): Double; external name 'fmod';

function Min(A, B: Integer): Integer;
begin
  if A < B then Result := A else Result := B;
end;

function Min(A, B: Int64): Int64;
begin
  if A < B then Result := A else Result := B;
end;

function Min(A, B: Double): Double;
begin
  if A < B then Result := A else Result := B;
end;

function Max(A, B: Integer): Integer;
begin
  if A > B then Result := A else Result := B;
end;

function Max(A, B: Int64): Int64;
begin
  if A > B then Result := A else Result := B;
end;

function Max(A, B: Double): Double;
begin
  if A > B then Result := A else Result := B;
end;

function MinIntValue(const Data: array of Integer): Integer;
var
  I: Integer;
begin
  Result := Data[0];
  for I := 1 to High(Data) do
    if Data[I] < Result then
      Result := Data[I];
end;

function MaxIntValue(const Data: array of Integer): Integer;
var
  I: Integer;
begin
  Result := Data[0];
  for I := 1 to High(Data) do
    if Data[I] > Result then
      Result := Data[I];
end;

function MinValue(const Data: array of Double): Double;
var
  I: Integer;
begin
  Result := Data[0];
  for I := 1 to High(Data) do
    if Data[I] < Result then
      Result := Data[I];
end;

function MaxValue(const Data: array of Double): Double;
var
  I: Integer;
begin
  Result := Data[0];
  for I := 1 to High(Data) do
    if Data[I] > Result then
      Result := Data[I];
end;

function Sum(const Data: array of Double): Double;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to High(Data) do
    Result := Result + Data[I];
end;

function SumInt(const Data: array of Integer): Int64;
var
  I: Integer;
begin
  Result := 0;
  for I := 0 to High(Data) do
    Result := Result + Data[I];
end;

function Mean(const Data: array of Double): Double;
begin
  Result := Sum(Data) / (High(Data) + 1);
end;

function Floor(X: Double): Int64;
begin
  Result := Trunc(c_floor(X));
end;

function Ceil(X: Double): Int64;
begin
  Result := Trunc(c_ceil(X));
end;

function Power(Base, Exponent: Double): Double;
begin
  Result := c_pow(Base, Exponent);
end;

function IntPower(Base: Double; Exponent: Integer): Double;
var
  E: Integer;
begin
  Result := 1;
  E := Abs(Exponent);
  while E > 0 do
  begin
    if Odd(E) then
      Result := Result * Base;
    Base := Base * Base;
    E := E shr 1;
  end;
  if Exponent < 0 then
    Result := 1 / Result;
end;

function Log10(X: Double): Double;
begin
  Result := c_log10(X);
end;

function Log2(X: Double): Double;
begin
  Result := c_log2(X);
end;

function LogN(Base, X: Double): Double;
begin
  Result := Ln(X) / Ln(Base);
end;

function Ln1p(X: Double): Double;
begin
  Result := c_log1p(X);
end;

function Tan(X: Double): Double;
begin
  Result := c_tan(X);
end;

function Cotan(X: Double): Double;
begin
  Result := 1 / c_tan(X);
end;

function ArcSin(X: Double): Double;
begin
  Result := c_asin(X);
end;

function ArcCos(X: Double): Double;
begin
  Result := c_acos(X);
end;

function ArcTan2(Y, X: Double): Double;
begin
  Result := c_atan2(Y, X);
end;

function Sinh(X: Double): Double;
begin
  Result := c_sinh(X);
end;

function Cosh(X: Double): Double;
begin
  Result := c_cosh(X);
end;

function Tanh(X: Double): Double;
begin
  Result := c_tanh(X);
end;

function Hypot(X, Y: Double): Double;
begin
  Result := c_hypot(X, Y);
end;

function DegToRad(Degrees: Double): Double;
begin
  Result := Degrees * (Pi / 180);
end;

function RadToDeg(Radians: Double): Double;
begin
  Result := Radians * (180 / Pi);
end;

function Sign(X: Double): TValueSign;
begin
  if X > 0 then Result := 1 else if X < 0 then Result := -1 else Result := 0;
end;

function Sign(X: Int64): TValueSign;
begin
  if X > 0 then Result := 1 else if X < 0 then Result := -1 else Result := 0;
end;

function IsNan(X: Double): Boolean;
begin
  Result := X <> X;
end;

function IsInfinite(X: Double): Boolean;
begin
  Result := (X = Infinity) or (X = NegInfinity);
end;

function IsZero(X: Double): Boolean;
begin
  Result := Abs(X) <= 1E-12;
end;

function SameValue(A, B: Double; Epsilon: Double = 0): Boolean;
begin
  if Epsilon = 0 then
    Epsilon := Max(Min(Abs(A), Abs(B)) * 1E-12, 1E-12);
  if A > B then
    Result := (A - B) <= Epsilon
  else
    Result := (B - A) <= Epsilon;
end;

function InRange(Value, AMin, AMax: Integer): Boolean;
begin
  Result := (Value >= AMin) and (Value <= AMax);
end;

function InRange(Value, AMin, AMax: Double): Boolean;
begin
  Result := (Value >= AMin) and (Value <= AMax);
end;

function EnsureRange(Value, AMin, AMax: Integer): Integer;
begin
  Result := Value;
  if Result < AMin then Result := AMin;
  if Result > AMax then Result := AMax;
end;

function EnsureRange(Value, AMin, AMax: Double): Double;
begin
  Result := Value;
  if Result < AMin then Result := AMin;
  if Result > AMax then Result := AMax;
end;

function RandomRange(AFrom, ATo: Integer): Integer;
begin
  if AFrom > ATo then
    Result := Random(AFrom - ATo) + ATo
  else
    Result := Random(ATo - AFrom) + AFrom;
end;

function RoundTo(Value: Double; Digits: TRoundToRange): Double;
var
  F: Double;
begin
  F := IntPower(10, Digits);
  Result := Round(Value / F) * F;
end;

function SimpleRoundTo(Value: Double; Digits: TRoundToRange = -2): Double;
var
  F: Double;
begin
  F := IntPower(10, -Digits);
  if Value < 0 then
    Result := Trunc(Value * F - 0.5) / F
  else
    Result := Trunc(Value * F + 0.5) / F;
end;

procedure DivMod(Dividend: Integer; Divisor: Word; var Result, Remainder: Word);
begin
  Result := Dividend div Divisor;
  Remainder := Dividend mod Divisor;
end;

function Fmod(X, Y: Double): Double;
begin
  Result := c_fmod(X, Y);
end;

end.
