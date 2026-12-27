unit DateUtils;
{ gxPascal's DateUtils, from Delphi's and Free Pascal's documentation }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils;

const
  DaySunday = 7;
  DayMonday = 1;

function YearOf(const AValue: TDateTime): Word;
function MonthOf(const AValue: TDateTime): Word;
function DayOf(const AValue: TDateTime): Word;
function HourOf(const AValue: TDateTime): Word;
function MinuteOf(const AValue: TDateTime): Word;
function SecondOf(const AValue: TDateTime): Word;
function MilliSecondOf(const AValue: TDateTime): Word;
function DayOfTheWeek(const AValue: TDateTime): Word;
function DayOfTheYear(const AValue: TDateTime): Word;
function DaysInMonth(const AValue: TDateTime): Word;
function DaysInAMonth(const AYear, AMonth: Word): Word;
function DaysInYear(const AValue: TDateTime): Word;
function EncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
procedure DecodeDateTime(const AValue: TDateTime; out AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word);
function DateOf(const AValue: TDateTime): TDateTime;
function TimeOf(const AValue: TDateTime): TDateTime;
function StartOfTheDay(const AValue: TDateTime): TDateTime;
function EndOfTheDay(const AValue: TDateTime): TDateTime;
function StartOfTheMonth(const AValue: TDateTime): TDateTime;
function EndOfTheMonth(const AValue: TDateTime): TDateTime;
function StartOfTheYear(const AValue: TDateTime): TDateTime;
function IncYear(const AValue: TDateTime; const ANumberOfYears: Integer = 1): TDateTime;
function IncWeek(const AValue: TDateTime; const ANumberOfWeeks: Integer = 1): TDateTime;
function IncDay(const AValue: TDateTime; const ANumberOfDays: Integer = 1): TDateTime;
function IncHour(const AValue: TDateTime; const ANumberOfHours: Int64 = 1): TDateTime;
function IncMinute(const AValue: TDateTime; const ANumberOfMinutes: Int64 = 1): TDateTime;
function IncSecond(const AValue: TDateTime; const ANumberOfSeconds: Int64 = 1): TDateTime;
function DaysBetween(const ANow, AThen: TDateTime): Integer;
function HoursBetween(const ANow, AThen: TDateTime): Int64;
function MinutesBetween(const ANow, AThen: TDateTime): Int64;
function SecondsBetween(const ANow, AThen: TDateTime): Int64;
function YearsBetween(const ANow, AThen: TDateTime): Integer;
function SameDate(const A, B: TDateTime): Boolean;
function IsToday(const AValue: TDateTime): Boolean;
function Today: TDateTime;
function Yesterday: TDateTime;
function Tomorrow: TDateTime;
function DateTimeToUnix(const AValue: TDateTime): Int64;
function UnixToDateTime(const AValue: Int64): TDateTime;
{ the local time as UTC and back; TZOffset: the local time minus UTC, in minutes }
function LocalTimeToUniversal(LT: TDateTime): TDateTime; overload;
function LocalTimeToUniversal(LT: TDateTime; TZOffset: Integer): TDateTime; overload;
function UniversalTimeToLocal(UT: TDateTime): TDateTime; overload;
function UniversalTimeToLocal(UT: TDateTime; TZOffset: Integer): TDateTime; overload;

implementation

function LocalTimeToUniversal(LT: TDateTime): TDateTime;
begin
  Result := LocalTimeToUniversal(LT, -GetLocalTimeOffset);
end;

function LocalTimeToUniversal(LT: TDateTime; TZOffset: Integer): TDateTime;
begin
  Result := IncMinute(LT, -TZOffset);
end;

function UniversalTimeToLocal(UT: TDateTime): TDateTime;
begin
  Result := UniversalTimeToLocal(UT, -GetLocalTimeOffset);
end;

function UniversalTimeToLocal(UT: TDateTime; TZOffset: Integer): TDateTime;
begin
  Result := IncMinute(UT, TZOffset);
end;

const
  UnixDateDelta = 25569;

function YearOf(const AValue: TDateTime): Word;
var
  Y, M, D: Word;
begin
  DecodeDate(AValue, Y, M, D);
  Result := Y;
end;

function MonthOf(const AValue: TDateTime): Word;
var
  Y, M, D: Word;
begin
  DecodeDate(AValue, Y, M, D);
  Result := M;
end;

function DayOf(const AValue: TDateTime): Word;
var
  Y, M, D: Word;
begin
  DecodeDate(AValue, Y, M, D);
  Result := D;
end;

function HourOf(const AValue: TDateTime): Word;
var
  H, M, S, MS: Word;
begin
  DecodeTime(AValue, H, M, S, MS);
  Result := H;
end;

function MinuteOf(const AValue: TDateTime): Word;
var
  H, M, S, MS: Word;
begin
  DecodeTime(AValue, H, M, S, MS);
  Result := M;
end;

function SecondOf(const AValue: TDateTime): Word;
var
  H, M, S, MS: Word;
begin
  DecodeTime(AValue, H, M, S, MS);
  Result := S;
end;

function MilliSecondOf(const AValue: TDateTime): Word;
var
  H, M, S, MS: Word;
begin
  DecodeTime(AValue, H, M, S, MS);
  Result := MS;
end;

function DayOfTheWeek(const AValue: TDateTime): Word;
begin
  { ISO: Monday 1 .. Sunday 7 }
  Result := (DayOfWeek(AValue) + 5) mod 7 + 1;
end;

function DayOfTheYear(const AValue: TDateTime): Word;
begin
  Result := Trunc(DateOf(AValue) - StartOfTheYear(AValue)) + 1;
end;

function DaysInAMonth(const AYear, AMonth: Word): Word;
const
  Days: array[1..12] of Word = (31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31);
begin
  Result := Days[AMonth];
  if (AMonth = 2) and IsLeapYear(AYear) then
    Result := 29;
end;

function DaysInMonth(const AValue: TDateTime): Word;
begin
  Result := DaysInAMonth(YearOf(AValue), MonthOf(AValue));
end;

function DaysInYear(const AValue: TDateTime): Word;
begin
  if IsLeapYear(YearOf(AValue)) then
    Result := 366
  else
    Result := 365;
end;

function EncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
begin
  Result := EncodeDate(AYear, AMonth, ADay) + EncodeTime(AHour, AMinute, ASecond, AMilliSecond);
end;

procedure DecodeDateTime(const AValue: TDateTime; out AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word);
begin
  DecodeDate(AValue, AYear, AMonth, ADay);
  DecodeTime(AValue, AHour, AMinute, ASecond, AMilliSecond);
end;

function DateOf(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue);
end;

function TimeOf(const AValue: TDateTime): TDateTime;
begin
  Result := Frac(AValue);
end;

function StartOfTheDay(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue);
end;

function EndOfTheDay(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue) + EncodeTime(23, 59, 59, 999);
end;

function StartOfTheMonth(const AValue: TDateTime): TDateTime;
begin
  Result := EncodeDate(YearOf(AValue), MonthOf(AValue), 1);
end;

function EndOfTheMonth(const AValue: TDateTime): TDateTime;
begin
  Result := EncodeDate(YearOf(AValue), MonthOf(AValue), DaysInMonth(AValue)) + EncodeTime(23, 59, 59, 999);
end;

function StartOfTheYear(const AValue: TDateTime): TDateTime;
begin
  Result := EncodeDate(YearOf(AValue), 1, 1);
end;

function IncYear(const AValue: TDateTime; const ANumberOfYears: Integer = 1): TDateTime;
begin
  Result := IncMonth(AValue, ANumberOfYears * 12);
end;

function IncWeek(const AValue: TDateTime; const ANumberOfWeeks: Integer = 1): TDateTime;
begin
  Result := AValue + ANumberOfWeeks * 7;
end;

function IncDay(const AValue: TDateTime; const ANumberOfDays: Integer = 1): TDateTime;
begin
  Result := AValue + ANumberOfDays;
end;

function IncHour(const AValue: TDateTime; const ANumberOfHours: Int64 = 1): TDateTime;
begin
  Result := AValue + ANumberOfHours / HoursPerDay;
end;

function IncMinute(const AValue: TDateTime; const ANumberOfMinutes: Int64 = 1): TDateTime;
begin
  Result := AValue + ANumberOfMinutes / MinsPerDay;
end;

function IncSecond(const AValue: TDateTime; const ANumberOfSeconds: Int64 = 1): TDateTime;
begin
  Result := AValue + ANumberOfSeconds / SecsPerDay;
end;

function Span(const ANow, AThen: TDateTime): Double;
begin
  if ANow > AThen then
    Result := ANow - AThen
  else
    Result := AThen - ANow;
end;

function DaysBetween(const ANow, AThen: TDateTime): Integer;
begin
  Result := Trunc(Span(ANow, AThen) + 1E-9);
end;

function HoursBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := Trunc(Span(ANow, AThen) * HoursPerDay + 1E-9);
end;

function MinutesBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := Trunc(Span(ANow, AThen) * MinsPerDay + 1E-9);
end;

function SecondsBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := Trunc(Span(ANow, AThen) * SecsPerDay + 1E-7);
end;

function YearsBetween(const ANow, AThen: TDateTime): Integer;
begin
  Result := Trunc(Span(ANow, AThen) / 365.25 + 1E-9);
end;

function SameDate(const A, B: TDateTime): Boolean;
begin
  Result := Trunc(A) = Trunc(B);
end;

function Today: TDateTime;
begin
  Result := Date;
end;

function Yesterday: TDateTime;
begin
  Result := Date - 1;
end;

function Tomorrow: TDateTime;
begin
  Result := Date + 1;
end;

function IsToday(const AValue: TDateTime): Boolean;
begin
  Result := SameDate(AValue, Date);
end;

function DateTimeToUnix(const AValue: TDateTime): Int64;
begin
  Result := Round((AValue - UnixDateDelta) * SecsPerDay);
end;

function UnixToDateTime(const AValue: Int64): TDateTime;
begin
  Result := AValue / SecsPerDay + UnixDateDelta;
end;

end.
