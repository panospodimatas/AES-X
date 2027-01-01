unit TimeSpan;
{ gxPascal's RTL: Delphi's System.TimeSpan -- TTimeSpan, a length of time in ticks of 100 nanoseconds.  Written from
  Delphi's documentation. }

{$MODE DELPHI}

interface

uses
  SysUtils;

type
  TTimeSpan = record
  private
    FTicks: Int64;
    function GetDays: Integer;
    function GetHours: Integer;
    function GetMinutes: Integer;
    function GetSeconds: Integer;
    function GetMilliseconds: Integer;
    function GetTotalDays: Double;
    function GetTotalHours: Double;
    function GetTotalMinutes: Double;
    function GetTotalSeconds: Double;
    function GetTotalMilliseconds: Double;
    class function Scaled(Value, Scale: Double): TTimeSpan; static;
    class function GetMinValue: TTimeSpan; static;
    class function GetMaxValue: TTimeSpan; static;
    class function GetZero: TTimeSpan; static;
  public const
    TicksPerMillisecond = Int64(10000);
    TicksPerSecond = Int64(10000000);
    TicksPerMinute = Int64(600000000);
    TicksPerHour = Int64(36000000000);
    TicksPerDay = Int64(864000000000);
  public
    constructor Create(ATicks: Int64); overload;
    constructor Create(Hours, Minutes, Seconds: Integer); overload;
    constructor Create(Days, Hours, Minutes, Seconds: Integer); overload;
    constructor Create(Days, Hours, Minutes, Seconds, Milliseconds: Integer); overload;
    function Add(const TS: TTimeSpan): TTimeSpan; overload;
    function Duration: TTimeSpan;
    function Negate: TTimeSpan;
    function Subtract(const TS: TTimeSpan): TTimeSpan; overload;
    { [-][d.]hh:mm:ss[.fffffff] }
    function ToString: string;
    class function FromDays(Value: Double): TTimeSpan; static;
    class function FromHours(Value: Double): TTimeSpan; static;
    class function FromMinutes(Value: Double): TTimeSpan; static;
    class function FromSeconds(Value: Double): TTimeSpan; static;
    class function FromMilliseconds(Value: Double): TTimeSpan; static;
    class function FromTicks(Value: Int64): TTimeSpan; static;
    class function Subtract(const D1, D2: TDateTime): TTimeSpan; overload; static;
    class function Parse(const S: string): TTimeSpan; static;
    class function TryParse(const S: string; out Value: TTimeSpan): Boolean; static;
    class operator Add(const Left, Right: TTimeSpan): TTimeSpan;
    class operator Add(const Left: TTimeSpan; Right: TDateTime): TDateTime;
    class operator Add(const Left: TDateTime; Right: TTimeSpan): TDateTime;
    class operator Subtract(const Left, Right: TTimeSpan): TTimeSpan;
    class operator Subtract(const Left: TDateTime; Right: TTimeSpan): TDateTime;
    class operator Equal(const Left, Right: TTimeSpan): Boolean;
    class operator NotEqual(const Left, Right: TTimeSpan): Boolean;
    class operator GreaterThan(const Left, Right: TTimeSpan): Boolean;
    class operator GreaterThanOrEqual(const Left, Right: TTimeSpan): Boolean;
    class operator LessThan(const Left, Right: TTimeSpan): Boolean;
    class operator LessThanOrEqual(const Left, Right: TTimeSpan): Boolean;
    class operator Negative(const Value: TTimeSpan): TTimeSpan;
    class operator Positive(const Value: TTimeSpan): TTimeSpan;
    class operator Implicit(const Value: TTimeSpan): string;
    class operator Explicit(const Value: TTimeSpan): string;
    property Ticks: Int64 read FTicks;
    property Days: Integer read GetDays;
    property Hours: Integer read GetHours;
    property Minutes: Integer read GetMinutes;
    property Seconds: Integer read GetSeconds;
    property Milliseconds: Integer read GetMilliseconds;
    property TotalDays: Double read GetTotalDays;
    property TotalHours: Double read GetTotalHours;
    property TotalMinutes: Double read GetTotalMinutes;
    property TotalSeconds: Double read GetTotalSeconds;
    property TotalMilliseconds: Double read GetTotalMilliseconds;
    class property MinValue: TTimeSpan read GetMinValue;
    class property MaxValue: TTimeSpan read GetMaxValue;
    class property Zero: TTimeSpan read GetZero;
  end;

implementation

constructor TTimeSpan.Create(ATicks: Int64);
begin
  FTicks := ATicks;
end;

constructor TTimeSpan.Create(Hours, Minutes, Seconds: Integer);
begin
  FTicks := Int64(Hours) * TicksPerHour + Int64(Minutes) * TicksPerMinute + Int64(Seconds) * TicksPerSecond;
end;

constructor TTimeSpan.Create(Days, Hours, Minutes, Seconds: Integer);
begin
  FTicks := Int64(Days) * TicksPerDay + Int64(Hours) * TicksPerHour + Int64(Minutes) * TicksPerMinute +
    Int64(Seconds) * TicksPerSecond;
end;

constructor TTimeSpan.Create(Days, Hours, Minutes, Seconds, Milliseconds: Integer);
begin
  FTicks := Int64(Days) * TicksPerDay + Int64(Hours) * TicksPerHour + Int64(Minutes) * TicksPerMinute +
    Int64(Seconds) * TicksPerSecond + Int64(Milliseconds) * TicksPerMillisecond;
end;

function TTimeSpan.GetDays: Integer;
begin
  Result := Integer(FTicks div TicksPerDay);
end;

function TTimeSpan.GetHours: Integer;
begin
  Result := Integer((FTicks div TicksPerHour) mod 24);
end;

function TTimeSpan.GetMinutes: Integer;
begin
  Result := Integer((FTicks div TicksPerMinute) mod 60);
end;

function TTimeSpan.GetSeconds: Integer;
begin
  Result := Integer((FTicks div TicksPerSecond) mod 60);
end;

function TTimeSpan.GetMilliseconds: Integer;
begin
  Result := Integer((FTicks div TicksPerMillisecond) mod 1000);
end;

function TTimeSpan.GetTotalDays: Double;
begin
  Result := FTicks / TicksPerDay;
end;

function TTimeSpan.GetTotalHours: Double;
begin
  Result := FTicks / TicksPerHour;
end;

function TTimeSpan.GetTotalMinutes: Double;
begin
  Result := FTicks / TicksPerMinute;
end;

function TTimeSpan.GetTotalSeconds: Double;
begin
  Result := FTicks / TicksPerSecond;
end;

function TTimeSpan.GetTotalMilliseconds: Double;
begin
  Result := FTicks / TicksPerMillisecond;
end;

class function TTimeSpan.Scaled(Value, Scale: Double): TTimeSpan;
begin
  if Value <> Value then
    raise EArgumentException.Create('Value cannot be NaN');
  if Abs(Value * Scale) > 9.2e18 then
    raise EArgumentOutOfRangeException.Create('TimeSpan overflowed because the duration is too long');
  { (to the millisecond, as Delphi's) }
  Result.FTicks := Round(Value * Scale / TicksPerMillisecond) * TicksPerMillisecond;
end;

class function TTimeSpan.GetMinValue: TTimeSpan;
begin
  Result.FTicks := Low(Int64);
end;

class function TTimeSpan.GetMaxValue: TTimeSpan;
begin
  Result.FTicks := High(Int64);
end;

class function TTimeSpan.GetZero: TTimeSpan;
begin
  Result.FTicks := 0;
end;

function TTimeSpan.Add(const TS: TTimeSpan): TTimeSpan;
begin
  Result.FTicks := FTicks + TS.FTicks;
end;

function TTimeSpan.Duration: TTimeSpan;
begin
  Result.FTicks := Abs(FTicks);
end;

function TTimeSpan.Negate: TTimeSpan;
begin
  Result.FTicks := -FTicks;
end;

function TTimeSpan.Subtract(const TS: TTimeSpan): TTimeSpan;
begin
  Result.FTicks := FTicks - TS.FTicks;
end;

function TTimeSpan.ToString: string;
var
  T, F: Int64;
begin
  Result := '';
  T := FTicks;
  if T < 0 then
  begin
    Result := '-';
    T := -T;
  end;
  if T div TicksPerDay > 0 then
    Result := Result + IntToStr(T div TicksPerDay) + '.';
  Result := Result + Format('%.2d:%.2d:%.2d', [(T div TicksPerHour) mod 24, (T div TicksPerMinute) mod 60,
    (T div TicksPerSecond) mod 60]);
  F := T mod TicksPerSecond;
  if F <> 0 then
    Result := Result + Format('.%.7d', [F]);
end;

class function TTimeSpan.FromDays(Value: Double): TTimeSpan;
begin
  Result := Scaled(Value, TicksPerDay);
end;

class function TTimeSpan.FromHours(Value: Double): TTimeSpan;
begin
  Result := Scaled(Value, TicksPerHour);
end;

class function TTimeSpan.FromMinutes(Value: Double): TTimeSpan;
begin
  Result := Scaled(Value, TicksPerMinute);
end;

class function TTimeSpan.FromSeconds(Value: Double): TTimeSpan;
begin
  Result := Scaled(Value, TicksPerSecond);
end;

class function TTimeSpan.FromMilliseconds(Value: Double): TTimeSpan;
begin
  Result := Scaled(Value, TicksPerMillisecond);
end;

class function TTimeSpan.FromTicks(Value: Int64): TTimeSpan;
begin
  Result.FTicks := Value;
end;

class function TTimeSpan.Subtract(const D1, D2: TDateTime): TTimeSpan;
begin
  Result.FTicks := Round((Double(D1) - Double(D2)) * 86400000.0) * TicksPerMillisecond;
end;

class function TTimeSpan.TryParse(const S: string; out Value: TTimeSpan): Boolean;
var
  T: string;
  P, N, Digits: Integer;
  Neg: Boolean;
  Part: array[0..3] of Int64;
  F, V: Int64;
  Day: Boolean;

  function Number(out X: Int64): Boolean;
  var
    From: Integer;
  begin
    From := P;
    X := 0;
    while (P <= Length(T)) and (T[P] in ['0'..'9']) and (P - From < 9) do
    begin
      X := X * 10 + Ord(T[P]) - 48;
      Inc(P);
    end;
    Digits := P - From;
    Result := Digits > 0;
  end;

begin
  Value.FTicks := 0;
  Result := False;
  T := Trim(S);
  P := 1;
  Neg := (T <> '') and (T[1] = '-');
  if Neg then
    Inc(P);
  Part[0] := 0;
  F := 0;
  Day := False;
  if not Number(V) then
    Exit;
  if P > Length(T) then
  begin
    { a number alone: days }
    Value.FTicks := V * TicksPerDay;
    if Neg then
      Value.FTicks := -Value.FTicks;
    Exit(True);
  end;
  if T[P] = '.' then
  begin
    Day := True;
    Part[0] := V;
    Inc(P);
    if not Number(V) then
      Exit;
  end;
  Part[1] := V;
  Part[2] := 0;
  Part[3] := 0;
  N := 2;
  while (P <= Length(T)) and (T[P] = ':') and (N <= 3) do
  begin
    Inc(P);
    if not Number(Part[N]) then
      Exit;
    Inc(N);
  end;
  if N = 2 then
    Exit;
  if (P <= Length(T)) and (T[P] = '.') and (N = 4) then
  begin
    Inc(P);
    if not Number(F) or (Digits > 7) then
      Exit;
    while Digits < 7 do
    begin
      F := F * 10;
      Inc(Digits);
    end;
  end;
  if (P <= Length(T)) or (Part[1] > 23) or (Part[2] > 59) or (Part[3] > 59) then
    Exit;
  Value.FTicks := Part[0] * TicksPerDay + Part[1] * TicksPerHour + Part[2] * TicksPerMinute + Part[3] * TicksPerSecond + F;
  if Neg then
    Value.FTicks := -Value.FTicks;
  Result := True;
end;

class function TTimeSpan.Parse(const S: string): TTimeSpan;
begin
  if not TryParse(S, Result) then
    raise EConvertError.CreateFmt('''%s'' is not a valid time span', [S]);
end;

class operator TTimeSpan.Add(const Left, Right: TTimeSpan): TTimeSpan;
begin
  Result.FTicks := Left.FTicks + Right.FTicks;
end;

class operator TTimeSpan.Add(const Left: TTimeSpan; Right: TDateTime): TDateTime;
begin
  Result := Double(Right) + Left.TotalDays;
end;

class operator TTimeSpan.Add(const Left: TDateTime; Right: TTimeSpan): TDateTime;
begin
  Result := Double(Left) + Right.TotalDays;
end;

class operator TTimeSpan.Subtract(const Left, Right: TTimeSpan): TTimeSpan;
begin
  Result.FTicks := Left.FTicks - Right.FTicks;
end;

class operator TTimeSpan.Subtract(const Left: TDateTime; Right: TTimeSpan): TDateTime;
begin
  Result := Double(Left) - Right.TotalDays;
end;

class operator TTimeSpan.Equal(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks = Right.FTicks;
end;

class operator TTimeSpan.NotEqual(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks <> Right.FTicks;
end;

class operator TTimeSpan.GreaterThan(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks > Right.FTicks;
end;

class operator TTimeSpan.GreaterThanOrEqual(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks >= Right.FTicks;
end;

class operator TTimeSpan.LessThan(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks < Right.FTicks;
end;

class operator TTimeSpan.LessThanOrEqual(const Left, Right: TTimeSpan): Boolean;
begin
  Result := Left.FTicks <= Right.FTicks;
end;

class operator TTimeSpan.Negative(const Value: TTimeSpan): TTimeSpan;
begin
  Result.FTicks := -Value.FTicks;
end;

class operator TTimeSpan.Positive(const Value: TTimeSpan): TTimeSpan;
begin
  Result := Value;
end;

class operator TTimeSpan.Implicit(const Value: TTimeSpan): string;
begin
  Result := Value.ToString;
end;

class operator TTimeSpan.Explicit(const Value: TTimeSpan): string;
begin
  Result := Value.ToString;
end;

end.
