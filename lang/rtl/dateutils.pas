unit DateUtils;
{ gxPascal's DateUtils, from Delphi's and Free Pascal's documentation.  What adds and compares counts whole milliseconds, so
  that a TDateTime's rounding never shows, before 1899-12-30 as after it. }

{ Delphi's mode, whatever the program's }
{$MODE DELPHI}

interface

uses
  SysUtils, Types, TimeSpan;

type
  EDateTimeException = class(Exception);
  ELocalTimeInvalid = class(EDateTimeException);

const
  DaysPerWeek = 7;
  WeeksPerFortnight = 2;
  MonthsPerYear = 12;
  YearsPerDecade = 10;
  YearsPerCentury = 100;
  YearsPerMillennium = 1000;

  DayMonday = 1;
  DayTuesday = 2;
  DayWednesday = 3;
  DayThursday = 4;
  DayFriday = 5;
  DaySaturday = 6;
  DaySunday = 7;

  MonthJanuary = 1;
  MonthFebruary = 2;
  MonthMarch = 3;
  MonthApril = 4;
  MonthMay = 5;
  MonthJune = 6;
  MonthJuly = 7;
  MonthAugust = 8;
  MonthSeptember = 9;
  MonthOctober = 10;
  MonthNovember = 11;
  MonthDecember = 12;

  OneHour = 1 / 24;
  OneMinute = 1 / 1440;
  OneSecond = 1 / 86400;
  OneMillisecond = 1 / 86400000;
  EpochAsJulianDate = 2415018.5;
  EpochAsUnixDate = -2209161600;

  DaysPerYear: array[Boolean] of Word = (365, 366);
  ApproxDaysPerMonth: Double = 30.4375;
  ApproxDaysPerYear: Double = 365.25;
  { a part Recode leaves as it is }
  RecodeLeaveFieldAsIs = High(Word);

function DateOf(const AValue: TDateTime): TDateTime;
function TimeOf(const AValue: TDateTime): TDateTime;
function IsInLeapYear(const AValue: TDateTime): Boolean;
function IsPM(const AValue: TDateTime): Boolean;
function IsAM(const AValue: TDateTime): Boolean;
function IsValidDate(const AYear, AMonth, ADay: Word): Boolean;
function IsValidTime(const AHour, AMinute, ASecond, AMilliSecond: Word): Boolean;
function IsValidDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): Boolean;
function IsValidDateDay(const AYear, ADayOfYear: Word): Boolean;
function IsValidDateWeek(const AYear, AWeekOfYear, ADayOfWeek: Word): Boolean;
function IsValidDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word): Boolean;
{ weeks are ISO 8601's: from Monday, the first is the one with four days or more }
function WeeksInYear(const AValue: TDateTime): Word;
function WeeksInAYear(const AYear: Word): Word;
function DaysInYear(const AValue: TDateTime): Word;
function DaysInAYear(const AYear: Word): Word;
function DaysInMonth(const AValue: TDateTime): Word;
function DaysInAMonth(const AYear, AMonth: Word): Word;
function Today: TDateTime;
function Yesterday: TDateTime;
function Tomorrow: TDateTime;
function IsToday(const AValue: TDateTime): Boolean;
function IsSameDay(const AValue, ABasis: TDateTime): Boolean;
function IsSameMonth(const AValue, ABasis: TDateTime): Boolean;
function PreviousDayOfWeek(DayOfWeek: Word): Word;

function YearOf(const AValue: TDateTime): Word;
function MonthOf(const AValue: TDateTime): Word;
function WeekOf(const AValue: TDateTime): Word;
function DayOf(const AValue: TDateTime): Word;
function HourOf(const AValue: TDateTime): Word;
function MinuteOf(const AValue: TDateTime): Word;
function SecondOf(const AValue: TDateTime): Word;
function MilliSecondOf(const AValue: TDateTime): Word;

function StartOfTheYear(const AValue: TDateTime): TDateTime;
function EndOfTheYear(const AValue: TDateTime): TDateTime;
function StartOfAYear(const AYear: Word): TDateTime;
function EndOfAYear(const AYear: Word): TDateTime;
function StartOfTheMonth(const AValue: TDateTime): TDateTime;
function EndOfTheMonth(const AValue: TDateTime): TDateTime;
function StartOfAMonth(const AYear, AMonth: Word): TDateTime;
function EndOfAMonth(const AYear, AMonth: Word): TDateTime;
function StartOfTheWeek(const AValue: TDateTime): TDateTime;
function EndOfTheWeek(const AValue: TDateTime): TDateTime;
function StartOfAWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word = 1): TDateTime;
function EndOfAWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word = 7): TDateTime;
function StartOfTheDay(const AValue: TDateTime): TDateTime;
function EndOfTheDay(const AValue: TDateTime): TDateTime;
function StartOfADay(const AYear, AMonth, ADay: Word): TDateTime; overload;
function StartOfADay(const AYear, ADayOfYear: Word): TDateTime; overload;
function EndOfADay(const AYear, AMonth, ADay: Word): TDateTime; overload;
function EndOfADay(const AYear, ADayOfYear: Word): TDateTime; overload;

function MonthOfTheYear(const AValue: TDateTime): Word;
function WeekOfTheYear(const AValue: TDateTime): Word; overload;
function WeekOfTheYear(const AValue: TDateTime; out AYear: Word): Word; overload;
function DayOfTheYear(const AValue: TDateTime): Word;
function HourOfTheYear(const AValue: TDateTime): Word;
function MinuteOfTheYear(const AValue: TDateTime): LongWord;
function SecondOfTheYear(const AValue: TDateTime): LongWord;
function MilliSecondOfTheYear(const AValue: TDateTime): Int64;
function WeekOfTheMonth(const AValue: TDateTime): Word; overload;
function WeekOfTheMonth(const AValue: TDateTime; out AYear, AMonth: Word): Word; overload;
function DayOfTheMonth(const AValue: TDateTime): Word;
function HourOfTheMonth(const AValue: TDateTime): Word;
function MinuteOfTheMonth(const AValue: TDateTime): Word;
function SecondOfTheMonth(const AValue: TDateTime): LongWord;
function MilliSecondOfTheMonth(const AValue: TDateTime): LongWord;
{ Monday 1 .. Sunday 7 }
function DayOfTheWeek(const AValue: TDateTime): Word;
function HourOfTheWeek(const AValue: TDateTime): Word;
function MinuteOfTheWeek(const AValue: TDateTime): Word;
function SecondOfTheWeek(const AValue: TDateTime): LongWord;
function MilliSecondOfTheWeek(const AValue: TDateTime): LongWord;
function HourOfTheDay(const AValue: TDateTime): Word;
function MinuteOfTheDay(const AValue: TDateTime): Word;
function SecondOfTheDay(const AValue: TDateTime): LongWord;
function MilliSecondOfTheDay(const AValue: TDateTime): LongWord;
function MinuteOfTheHour(const AValue: TDateTime): Word;
function SecondOfTheHour(const AValue: TDateTime): Word;
function MilliSecondOfTheHour(const AValue: TDateTime): LongWord;
function SecondOfTheMinute(const AValue: TDateTime): Word;
function MilliSecondOfTheMinute(const AValue: TDateTime): LongWord;
function MilliSecondOfTheSecond(const AValue: TDateTime): Word;

function WithinPastYears(const ANow, AThen: TDateTime; const AYears: Integer): Boolean;
function WithinPastMonths(const ANow, AThen: TDateTime; const AMonths: Integer): Boolean;
function WithinPastWeeks(const ANow, AThen: TDateTime; const AWeeks: Integer): Boolean;
function WithinPastDays(const ANow, AThen: TDateTime; const ADays: Integer): Boolean;
function WithinPastHours(const ANow, AThen: TDateTime; const AHours: Int64): Boolean;
function WithinPastMinutes(const ANow, AThen: TDateTime; const AMinutes: Int64): Boolean;
function WithinPastSeconds(const ANow, AThen: TDateTime; const ASeconds: Int64): Boolean;
function WithinPastMilliSeconds(const ANow, AThen: TDateTime; const AMilliSeconds: Int64): Boolean;

{ whole ones; years and months are taken as 365.25 and 30.4375 days (MonthsBetween's AExact: the calendar's) }
function YearsBetween(const ANow, AThen: TDateTime): Integer;
function MonthsBetween(const ANow, AThen: TDateTime; AExact: Boolean = False): Integer;
function WeeksBetween(const ANow, AThen: TDateTime): Integer;
function DaysBetween(const ANow, AThen: TDateTime): Integer;
function HoursBetween(const ANow, AThen: TDateTime): Int64;
function MinutesBetween(const ANow, AThen: TDateTime): Int64;
function SecondsBetween(const ANow, AThen: TDateTime): Int64;
function MilliSecondsBetween(const ANow, AThen: TDateTime): Int64;
procedure PeriodBetween(const ANow, AThen: TDateTime; out Years, Months, Days: Word);
function DateTimeInRange(ADateTime, AStartDateTime, AEndDateTime: TDateTime; AInclusive: Boolean = True): Boolean;
function TimeInRange(ATime, AStartTime, AEndTime: TTime; AInclusive: Boolean = True): Boolean;
function DateInRange(ADate, AStartDate, AEndDate: TDate; AInclusive: Boolean = True): Boolean;

function YearSpan(const ANow, AThen: TDateTime): Double;
function MonthSpan(const ANow, AThen: TDateTime): Double;
function WeekSpan(const ANow, AThen: TDateTime): Double;
function DaySpan(const ANow, AThen: TDateTime): Double;
function HourSpan(const ANow, AThen: TDateTime): Double;
function MinuteSpan(const ANow, AThen: TDateTime): Double;
function SecondSpan(const ANow, AThen: TDateTime): Double;
function MilliSecondSpan(const ANow, AThen: TDateTime): Double;

function IncYear(const AValue: TDateTime; const ANumberOfYears: Integer = 1): TDateTime;
function IncWeek(const AValue: TDateTime; const ANumberOfWeeks: Integer = 1): TDateTime;
function IncDay(const AValue: TDateTime; const ANumberOfDays: Integer = 1): TDateTime;
function IncHour(const AValue: TDateTime; const ANumberOfHours: Int64 = 1): TDateTime;
function IncMinute(const AValue: TDateTime; const ANumberOfMinutes: Int64 = 1): TDateTime;
function IncSecond(const AValue: TDateTime; const ANumberOfSeconds: Int64 = 1): TDateTime;
function IncMilliSecond(const AValue: TDateTime; const ANumberOfMilliSeconds: Int64 = 1): TDateTime;

function EncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
procedure DecodeDateTime(const AValue: TDateTime; out AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word);
function TryEncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word; out AValue: TDateTime): Boolean;
function EncodeDateWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word = 1): TDateTime;
procedure DecodeDateWeek(const AValue: TDateTime; out AYear, AWeekOfYear, ADayOfWeek: Word);
function TryEncodeDateWeek(const AYear, AWeekOfYear: Word; out AValue: TDateTime; const ADayOfWeek: Word = 1): Boolean;
function EncodeDateDay(const AYear, ADayOfYear: Word): TDateTime;
procedure DecodeDateDay(const AValue: TDateTime; out AYear, ADayOfYear: Word);
function TryEncodeDateDay(const AYear, ADayOfYear: Word; out AValue: TDateTime): Boolean;
function EncodeDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word): TDateTime;
procedure DecodeDateMonthWeek(const AValue: TDateTime; out AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word);
function TryEncodeDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word; out AValue: TDateTime): Boolean;
{ a time of any number of hours }
function TryEncodeTimeInterval(Hour, Min, Sec, MSec: Word; out Time: TDateTime): Boolean;
function EncodeTimeInterval(Hour, Minute, Second, MilliSecond: Word): TDateTime;

function RecodeYear(const AValue: TDateTime; const AYear: Word): TDateTime;
function RecodeMonth(const AValue: TDateTime; const AMonth: Word): TDateTime;
function RecodeDay(const AValue: TDateTime; const ADay: Word): TDateTime;
function RecodeHour(const AValue: TDateTime; const AHour: Word): TDateTime;
function RecodeMinute(const AValue: TDateTime; const AMinute: Word): TDateTime;
function RecodeSecond(const AValue: TDateTime; const ASecond: Word): TDateTime;
function RecodeMilliSecond(const AValue: TDateTime; const AMilliSecond: Word): TDateTime;
function RecodeDate(const AValue: TDateTime; const AYear, AMonth, ADay: Word): TDateTime;
function RecodeTime(const AValue: TDateTime; const AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
function RecodeDateTime(const AValue: TDateTime; const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
function TryRecodeDateTime(const AValue: TDateTime; const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word;
  out AResult: TDateTime): Boolean;

function CompareDateTime(const A, B: TDateTime): TValueRelationship;
function SameDateTime(const A, B: TDateTime): Boolean;
function CompareDate(const A, B: TDateTime): TValueRelationship;
function SameDate(const A, B: TDateTime): Boolean;
function CompareTime(const A, B: TDateTime): TValueRelationship;
function SameTime(const A, B: TDateTime): Boolean;

{ the third Friday of a month and the like }
function NthDayOfWeek(const AValue: TDateTime): Word;
procedure DecodeDayOfWeekInMonth(const AValue: TDateTime; out AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word);
function EncodeDayOfWeekInMonth(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word): TDateTime;
function TryEncodeDayOfWeekInMonth(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word; out AValue: TDateTime): Boolean;

procedure InvalidDateTimeError(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word; const ABaseDate: TDateTime = 0);
procedure InvalidDateWeekError(const AYear, AWeekOfYear, ADayOfWeek: Word);
procedure InvalidDateDayError(const AYear, ADayOfYear: Word);
procedure InvalidDateMonthWeekError(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word);
procedure InvalidDayOfWeekInMonthError(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word);

function DateTimeToJulianDate(const AValue: TDateTime): Double;
function JulianDateToDateTime(const AValue: Double): TDateTime;
function TryJulianDateToDateTime(const AValue: Double; out ADateTime: TDateTime): Boolean;
function DateTimeToModifiedJulianDate(const AValue: TDateTime): Double;
function ModifiedJulianDateToDateTime(const AValue: Double): TDateTime;
function TryModifiedJulianDateToDateTime(const AValue: Double; out ADateTime: TDateTime): Boolean;

function DateTimeToUnix(const AValue: TDateTime; AInputIsUTC: Boolean = True): Int64;
function UnixToDateTime(const AValue: Int64; AReturnUTC: Boolean = True): TDateTime;
function DateTimeToMilliseconds(const ADateTime: TDateTime): Int64;
function DateTimeToMac(const AValue: TDateTime): Int64;
function MacToDateTime(const AValue: Int64): TDateTime;
function UnixTimeStampToMac(const AValue: Int64): Int64;
function MacTimeStampToUnix(const AValue: Int64): Int64;
function DateTimeToDosDateTime(const AValue: TDateTime): LongInt;
function DosDateTimeToDateTime(AValue: LongInt): TDateTime;

{ the local time as UTC and back; TZOffset: the local time minus UTC, in minutes }
function LocalTimeToUniversal(LT: TDateTime): TDateTime; overload;
function LocalTimeToUniversal(LT: TDateTime; TZOffset: Integer): TDateTime; overload;
function UniversalTimeToLocal(UT: TDateTime): TDateTime; overload;
function UniversalTimeToLocal(UT: TDateTime; TZOffset: Integer): TDateTime; overload;

{ 2026-12-31T23:59:59.000Z and its relatives; a time that names no zone is UTC }
function DateToISO8601(const ADate: TDateTime; AInputIsUTC: Boolean = True): string;
function ISO8601ToDate(const AISODate: string; AReturnUTC: Boolean = True): TDateTime;
function ISO8601ToDateDef(const AISODate: string; ADefault: TDateTime; AReturnUTC: Boolean = True): TDateTime;
function TryISO8601ToDate(const AISODate: string; out Value: TDateTime; AReturnUTC: Boolean = True): Boolean;

type
  { the system's time zone }
  TTimeZone = class
  private
    class var FLocal: TTimeZone;
    class destructor Destroy;
    class function GetLocal: TTimeZone; static;
    function GetCurrentOffset: TTimeSpan;
    function GetName: string;
  public
    { the local time ADateTime minus UTC, as it was or will be then }
    function GetUtcOffset(const ADateTime: TDateTime): TTimeSpan;
    function ToUniversalTime(const ADateTime: TDateTime): TDateTime;
    function ToLocalTime(const ADateTime: TDateTime): TDateTime;
    property UtcOffset: TTimeSpan read GetCurrentOffset;
    property ID: string read GetName;
    property DisplayName: string read GetName;
    property Abbreviation: string read GetName;
    class property Local: TTimeZone read GetLocal;
  end;

implementation

const
  MsPerDay = 86400000;
  UnixDateDelta = 25569;
  MacDateDelta = 1462;

function np_io_local(Ms: Int64; ToUtc: LongInt): Int64; external;

{ milliseconds from 1899-12-30 on, and back: a day before it has its time added, not taken away }
function ToMs(const D: TDateTime): Int64;
begin
  Result := Int64(Trunc(D)) * MsPerDay + Round(Abs(Frac(D)) * MsPerDay);
end;

function FromMs(M: Int64): TDateTime;
var
  Day, Rest: Int64;
begin
  Day := M div MsPerDay;
  Rest := M mod MsPerDay;
  if Rest < 0 then
  begin
    Rest := Rest + MsPerDay;
    Dec(Day);
  end;
  if Day >= 0 then
    Result := Day + Rest / MsPerDay
  else
    Result := Day - Rest / MsPerDay;
end;

{ 1970's milliseconds, local <-> UTC }
function Shift(const D: TDateTime; ToUtc: Integer): TDateTime;
begin
  Result := FromMs(np_io_local(ToMs(D) - Int64(UnixDateDelta) * MsPerDay, ToUtc) + Int64(UnixDateDelta) * MsPerDay);
end;

function DateOf(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue);
end;

function TimeOf(const AValue: TDateTime): TDateTime;
begin
  Result := Abs(Frac(AValue));
end;

function DaysInAYear(const AYear: Word): Word;
begin
  Result := DaysPerYear[IsLeapYear(AYear)];
end;

function DaysInYear(const AValue: TDateTime): Word;
begin
  Result := DaysInAYear(YearOf(AValue));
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
var
  Y, M, D: Word;
begin
  DecodeDate(AValue, Y, M, D);
  Result := DaysInAMonth(Y, M);
end;

function WeeksInAYear(const AYear: Word): Word;
var
  Year: Word;
begin
  { (the 28th of December is in the last one) }
  Result := WeekOfTheYear(EncodeDate(AYear, 12, 28), Year);
end;

function WeeksInYear(const AValue: TDateTime): Word;
var
  Y, W, D: Word;
begin
  DecodeDateWeek(AValue, Y, W, D);
  Result := WeeksInAYear(Y);
end;

function IsInLeapYear(const AValue: TDateTime): Boolean;
begin
  Result := IsLeapYear(YearOf(AValue));
end;

function IsPM(const AValue: TDateTime): Boolean;
begin
  Result := HourOf(AValue) >= 12;
end;

function IsAM(const AValue: TDateTime): Boolean;
begin
  Result := HourOf(AValue) < 12;
end;

function IsValidDate(const AYear, AMonth, ADay: Word): Boolean;
begin
  Result := (AYear >= 1) and (AYear <= 9999) and (AMonth >= 1) and (AMonth <= 12) and (ADay >= 1) and
    (ADay <= DaysInAMonth(AYear, AMonth));
end;

function IsValidTime(const AHour, AMinute, ASecond, AMilliSecond: Word): Boolean;
begin
  Result := ((AHour < 24) and (AMinute < 60) and (ASecond < 60) and (AMilliSecond < 1000)) or
    ((AHour = 24) and (AMinute = 0) and (ASecond = 0) and (AMilliSecond = 0));
end;

function IsValidDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): Boolean;
begin
  Result := IsValidDate(AYear, AMonth, ADay) and IsValidTime(AHour, AMinute, ASecond, AMilliSecond);
end;

function IsValidDateDay(const AYear, ADayOfYear: Word): Boolean;
begin
  Result := (AYear >= 1) and (AYear <= 9999) and (ADayOfYear >= 1) and (ADayOfYear <= DaysInAYear(AYear));
end;

function IsValidDateWeek(const AYear, AWeekOfYear, ADayOfWeek: Word): Boolean;
begin
  Result := (AYear >= 1) and (AYear <= 9999) and (ADayOfWeek >= 1) and (ADayOfWeek <= 7) and (AWeekOfYear >= 1) and
    (AWeekOfYear <= WeeksInAYear(AYear));
end;

function IsValidDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word): Boolean;
var
  D: TDateTime;
begin
  Result := TryEncodeDateMonthWeek(AYear, AMonth, AWeekOfMonth, ADayOfWeek, D);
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

function IsSameDay(const AValue, ABasis: TDateTime): Boolean;
begin
  Result := SameDate(AValue, ABasis);
end;

function IsSameMonth(const AValue, ABasis: TDateTime): Boolean;
begin
  Result := (YearOf(AValue) = YearOf(ABasis)) and (MonthOf(AValue) = MonthOf(ABasis));
end;

function PreviousDayOfWeek(DayOfWeek: Word): Word;
begin
  if (DayOfWeek < 1) or (DayOfWeek > 7) then
    raise EConvertError.CreateFmt('Invalid day of week (%d)', [DayOfWeek]);
  Result := (DayOfWeek + 5) mod 7 + 1;
end;

{ the parts }

function YearOf(const AValue: TDateTime): Word;
var
  M, D: Word;
begin
  DecodeDate(AValue, Result, M, D);
end;

function MonthOf(const AValue: TDateTime): Word;
var
  Y, D: Word;
begin
  DecodeDate(AValue, Y, Result, D);
end;

function DayOf(const AValue: TDateTime): Word;
var
  Y, M: Word;
begin
  DecodeDate(AValue, Y, M, Result);
end;

function WeekOf(const AValue: TDateTime): Word;
begin
  Result := WeekOfTheYear(AValue);
end;

function HourOf(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) div 3600000;
end;

function MinuteOf(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) div 60000 mod 60;
end;

function SecondOf(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) div 1000 mod 60;
end;

function MilliSecondOf(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) mod 1000;
end;

{ starts and ends }

function StartOfAYear(const AYear: Word): TDateTime;
begin
  Result := EncodeDate(AYear, 1, 1);
end;

function EndOfAYear(const AYear: Word): TDateTime;
begin
  Result := EndOfTheDay(EncodeDate(AYear, 12, 31));
end;

function StartOfTheYear(const AValue: TDateTime): TDateTime;
begin
  Result := StartOfAYear(YearOf(AValue));
end;

function EndOfTheYear(const AValue: TDateTime): TDateTime;
begin
  Result := EndOfAYear(YearOf(AValue));
end;

function StartOfAMonth(const AYear, AMonth: Word): TDateTime;
begin
  Result := EncodeDate(AYear, AMonth, 1);
end;

function EndOfAMonth(const AYear, AMonth: Word): TDateTime;
begin
  Result := EndOfTheDay(EncodeDate(AYear, AMonth, DaysInAMonth(AYear, AMonth)));
end;

function StartOfTheMonth(const AValue: TDateTime): TDateTime;
begin
  Result := StartOfAMonth(YearOf(AValue), MonthOf(AValue));
end;

function EndOfTheMonth(const AValue: TDateTime): TDateTime;
begin
  Result := EndOfAMonth(YearOf(AValue), MonthOf(AValue));
end;

function StartOfTheWeek(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue) - DayOfTheWeek(AValue) + 1;
end;

function EndOfTheWeek(const AValue: TDateTime): TDateTime;
begin
  Result := EndOfTheDay(StartOfTheWeek(AValue) + 6);
end;

function StartOfAWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word): TDateTime;
begin
  Result := EncodeDateWeek(AYear, AWeekOfYear, ADayOfWeek);
end;

function EndOfAWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word): TDateTime;
begin
  Result := EndOfTheDay(EncodeDateWeek(AYear, AWeekOfYear, ADayOfWeek));
end;

function StartOfTheDay(const AValue: TDateTime): TDateTime;
begin
  Result := Trunc(AValue);
end;

function EndOfTheDay(const AValue: TDateTime): TDateTime;
begin
  Result := FromMs(Int64(Trunc(AValue)) * MsPerDay + MsPerDay - 1);
end;

function StartOfADay(const AYear, AMonth, ADay: Word): TDateTime;
begin
  Result := EncodeDate(AYear, AMonth, ADay);
end;

function StartOfADay(const AYear, ADayOfYear: Word): TDateTime;
begin
  Result := EncodeDateDay(AYear, ADayOfYear);
end;

function EndOfADay(const AYear, AMonth, ADay: Word): TDateTime;
begin
  Result := EndOfTheDay(EncodeDate(AYear, AMonth, ADay));
end;

function EndOfADay(const AYear, ADayOfYear: Word): TDateTime;
begin
  Result := EndOfTheDay(EncodeDateDay(AYear, ADayOfYear));
end;

{ one in another }

function MonthOfTheYear(const AValue: TDateTime): Word;
begin
  Result := MonthOf(AValue);
end;

function WeekOfTheYear(const AValue: TDateTime; out AYear: Word): Word;
var
  Thursday: TDateTime;
begin
  { a week is in the year its Thursday is in }
  Thursday := Trunc(AValue) - DayOfTheWeek(AValue) + 4;
  AYear := YearOf(Thursday);
  Result := (DayOfTheYear(Thursday) - 1) div 7 + 1;
end;

function WeekOfTheYear(const AValue: TDateTime): Word;
var
  Y: Word;
begin
  Result := WeekOfTheYear(AValue, Y);
end;

function DayOfTheYear(const AValue: TDateTime): Word;
begin
  Result := Trunc(AValue) - Trunc(StartOfTheYear(AValue)) + 1;
end;

function MilliSecondOfTheYear(const AValue: TDateTime): Int64;
begin
  Result := ToMs(AValue) - ToMs(StartOfTheYear(AValue));
end;

function HourOfTheYear(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheYear(AValue) div 3600000;
end;

function MinuteOfTheYear(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheYear(AValue) div 60000;
end;

function SecondOfTheYear(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheYear(AValue) div 1000;
end;

function WeekOfTheMonth(const AValue: TDateTime; out AYear, AMonth: Word): Word;
var
  D: Word;
begin
  DecodeDateMonthWeek(AValue, AYear, AMonth, Result, D);
end;

function WeekOfTheMonth(const AValue: TDateTime): Word;
var
  Y, M: Word;
begin
  Result := WeekOfTheMonth(AValue, Y, M);
end;

function DayOfTheMonth(const AValue: TDateTime): Word;
begin
  Result := DayOf(AValue);
end;

function MilliSecondOfTheMonth(const AValue: TDateTime): LongWord;
begin
  Result := ToMs(AValue) - ToMs(StartOfTheMonth(AValue));
end;

function HourOfTheMonth(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheMonth(AValue) div 3600000;
end;

function MinuteOfTheMonth(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheMonth(AValue) div 60000;
end;

function SecondOfTheMonth(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheMonth(AValue) div 1000;
end;

function DayOfTheWeek(const AValue: TDateTime): Word;
var
  N: Int64;
begin
  { (1899-12-30 was a Saturday) }
  N := (Trunc(AValue) + 5) mod 7;
  if N < 0 then
    N := N + 7;
  Result := N + 1;
end;

function MilliSecondOfTheWeek(const AValue: TDateTime): LongWord;
begin
  Result := ToMs(AValue) - ToMs(StartOfTheWeek(AValue));
end;

function HourOfTheWeek(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheWeek(AValue) div 3600000;
end;

function MinuteOfTheWeek(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheWeek(AValue) div 60000;
end;

function SecondOfTheWeek(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheWeek(AValue) div 1000;
end;

function MilliSecondOfTheDay(const AValue: TDateTime): LongWord;
begin
  { (rounded up to the next day's start: that one's, as DecodeDate has it) }
  Result := Round(Abs(Frac(AValue)) * MsPerDay);
  if Result >= MsPerDay then
    Result := 0;
end;

function HourOfTheDay(const AValue: TDateTime): Word;
begin
  Result := HourOf(AValue);
end;

function MinuteOfTheDay(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) div 60000;
end;

function SecondOfTheDay(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheDay(AValue) div 1000;
end;

function MinuteOfTheHour(const AValue: TDateTime): Word;
begin
  Result := MinuteOf(AValue);
end;

function SecondOfTheHour(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOfTheDay(AValue) mod 3600000 div 1000;
end;

function MilliSecondOfTheHour(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheDay(AValue) mod 3600000;
end;

function SecondOfTheMinute(const AValue: TDateTime): Word;
begin
  Result := SecondOf(AValue);
end;

function MilliSecondOfTheMinute(const AValue: TDateTime): LongWord;
begin
  Result := MilliSecondOfTheDay(AValue) mod 60000;
end;

function MilliSecondOfTheSecond(const AValue: TDateTime): Word;
begin
  Result := MilliSecondOf(AValue);
end;

{ between two }

function MilliSecondsBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := Abs(ToMs(ANow) - ToMs(AThen));
end;

function SecondsBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := MilliSecondsBetween(ANow, AThen) div 1000;
end;

function MinutesBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := MilliSecondsBetween(ANow, AThen) div 60000;
end;

function HoursBetween(const ANow, AThen: TDateTime): Int64;
begin
  Result := MilliSecondsBetween(ANow, AThen) div 3600000;
end;

function DaysBetween(const ANow, AThen: TDateTime): Integer;
begin
  Result := MilliSecondsBetween(ANow, AThen) div MsPerDay;
end;

function WeeksBetween(const ANow, AThen: TDateTime): Integer;
begin
  Result := MilliSecondsBetween(ANow, AThen) div (Int64(MsPerDay) * 7);
end;

function MonthsBetween(const ANow, AThen: TDateTime; AExact: Boolean): Integer;
var
  Y, M, D: Word;
begin
  if AExact then
  begin
    PeriodBetween(ANow, AThen, Y, M, D);
    Result := Y * 12 + M;
  end
  else
    Result := Trunc(MonthSpan(ANow, AThen) + 1E-9);
end;

function YearsBetween(const ANow, AThen: TDateTime): Integer;
begin
  Result := Trunc(YearSpan(ANow, AThen) + 1E-9);
end;

procedure PeriodBetween(const ANow, AThen: TDateTime; out Years, Months, Days: Word);
var
  A, B: TDateTime;
  Y1, M1, D1, Y2, M2, D2: Word;
  N: Integer;
begin
  A := ANow;
  B := AThen;
  if ToMs(A) > ToMs(B) then
  begin
    A := AThen;
    B := ANow;
  end;
  DecodeDate(A, Y1, M1, D1);
  DecodeDate(B, Y2, M2, D2);
  N := (Y2 - Y1) * 12 + M2 - M1;
  if Trunc(IncMonth(A, N)) > Trunc(B) then
    Dec(N);
  Years := N div 12;
  Months := N mod 12;
  Days := Trunc(B) - Trunc(IncMonth(A, N));
end;

function MilliSecondSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := MilliSecondsBetween(ANow, AThen);
end;

function SecondSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := MilliSecondSpan(ANow, AThen) / 1000;
end;

function MinuteSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := MilliSecondSpan(ANow, AThen) / 60000;
end;

function HourSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := MilliSecondSpan(ANow, AThen) / 3600000;
end;

function DaySpan(const ANow, AThen: TDateTime): Double;
begin
  Result := MilliSecondSpan(ANow, AThen) / MsPerDay;
end;

function WeekSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := DaySpan(ANow, AThen) / 7;
end;

function MonthSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := DaySpan(ANow, AThen) / ApproxDaysPerMonth;
end;

function YearSpan(const ANow, AThen: TDateTime): Double;
begin
  Result := DaySpan(ANow, AThen) / ApproxDaysPerYear;
end;

function WithinPastYears(const ANow, AThen: TDateTime; const AYears: Integer): Boolean;
begin
  Result := YearsBetween(ANow, AThen) <= AYears;
end;

function WithinPastMonths(const ANow, AThen: TDateTime; const AMonths: Integer): Boolean;
begin
  Result := MonthsBetween(ANow, AThen) <= AMonths;
end;

function WithinPastWeeks(const ANow, AThen: TDateTime; const AWeeks: Integer): Boolean;
begin
  Result := WeeksBetween(ANow, AThen) <= AWeeks;
end;

function WithinPastDays(const ANow, AThen: TDateTime; const ADays: Integer): Boolean;
begin
  Result := DaysBetween(ANow, AThen) <= ADays;
end;

function WithinPastHours(const ANow, AThen: TDateTime; const AHours: Int64): Boolean;
begin
  Result := HoursBetween(ANow, AThen) <= AHours;
end;

function WithinPastMinutes(const ANow, AThen: TDateTime; const AMinutes: Int64): Boolean;
begin
  Result := MinutesBetween(ANow, AThen) <= AMinutes;
end;

function WithinPastSeconds(const ANow, AThen: TDateTime; const ASeconds: Int64): Boolean;
begin
  Result := SecondsBetween(ANow, AThen) <= ASeconds;
end;

function WithinPastMilliSeconds(const ANow, AThen: TDateTime; const AMilliSeconds: Int64): Boolean;
begin
  Result := MilliSecondsBetween(ANow, AThen) <= AMilliSeconds;
end;

function InRange(V, A, B: Int64; Inclusive: Boolean): Boolean;
begin
  if Inclusive then
    Result := (V >= A) and (V <= B)
  else
    Result := (V > A) and (V < B);
end;

function DateTimeInRange(ADateTime, AStartDateTime, AEndDateTime: TDateTime; AInclusive: Boolean): Boolean;
begin
  Result := InRange(ToMs(ADateTime), ToMs(AStartDateTime), ToMs(AEndDateTime), AInclusive);
end;

function TimeInRange(ATime, AStartTime, AEndTime: TTime; AInclusive: Boolean): Boolean;
var
  T, A, B: Int64;
begin
  T := MilliSecondOfTheDay(ATime);
  A := MilliSecondOfTheDay(AStartTime);
  B := MilliSecondOfTheDay(AEndTime);
  { from 22:00 to 6:00: over midnight }
  if A <= B then
    Result := InRange(T, A, B, AInclusive)
  else
    Result := not InRange(T, B, A, not AInclusive);
end;

function DateInRange(ADate, AStartDate, AEndDate: TDate; AInclusive: Boolean): Boolean;
begin
  Result := InRange(Trunc(ADate), Trunc(AStartDate), Trunc(AEndDate), AInclusive);
end;

{ further on }

function IncYear(const AValue: TDateTime; const ANumberOfYears: Integer): TDateTime;
begin
  Result := IncMonth(AValue, ANumberOfYears * 12);
end;

function IncWeek(const AValue: TDateTime; const ANumberOfWeeks: Integer): TDateTime;
begin
  Result := IncMilliSecond(AValue, Int64(ANumberOfWeeks) * 7 * MsPerDay);
end;

function IncDay(const AValue: TDateTime; const ANumberOfDays: Integer): TDateTime;
begin
  Result := IncMilliSecond(AValue, Int64(ANumberOfDays) * MsPerDay);
end;

function IncHour(const AValue: TDateTime; const ANumberOfHours: Int64): TDateTime;
begin
  Result := IncMilliSecond(AValue, ANumberOfHours * 3600000);
end;

function IncMinute(const AValue: TDateTime; const ANumberOfMinutes: Int64): TDateTime;
begin
  Result := IncMilliSecond(AValue, ANumberOfMinutes * 60000);
end;

function IncSecond(const AValue: TDateTime; const ANumberOfSeconds: Int64): TDateTime;
begin
  Result := IncMilliSecond(AValue, ANumberOfSeconds * 1000);
end;

function IncMilliSecond(const AValue: TDateTime; const ANumberOfMilliSeconds: Int64): TDateTime;
begin
  Result := FromMs(ToMs(AValue) + ANumberOfMilliSeconds);
end;

{ made of parts }

function TryEncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word; out AValue: TDateTime): Boolean;
begin
  AValue := 0;
  Result := IsValidDateTime(AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond);
  if Result then
    AValue := FromMs(Int64(Trunc(EncodeDate(AYear, AMonth, ADay))) * MsPerDay + AHour * 3600000 + AMinute * 60000 + ASecond * 1000 +
      AMilliSecond);
end;

function EncodeDateTime(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
begin
  if not TryEncodeDateTime(AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond, Result) then
    InvalidDateTimeError(AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond);
end;

procedure DecodeDateTime(const AValue: TDateTime; out AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word);
begin
  DecodeDate(AValue, AYear, AMonth, ADay);
  DecodeTime(AValue, AHour, AMinute, ASecond, AMilliSecond);
end;

function TryEncodeDateWeek(const AYear, AWeekOfYear: Word; out AValue: TDateTime; const ADayOfWeek: Word): Boolean;
begin
  AValue := 0;
  Result := IsValidDateWeek(AYear, AWeekOfYear, ADayOfWeek);
  if Result then
    { the 4th of January is in the first week }
    AValue := StartOfTheWeek(EncodeDate(AYear, 1, 4)) + (AWeekOfYear - 1) * 7 + ADayOfWeek - 1;
end;

function EncodeDateWeek(const AYear, AWeekOfYear: Word; const ADayOfWeek: Word): TDateTime;
begin
  if not TryEncodeDateWeek(AYear, AWeekOfYear, Result, ADayOfWeek) then
    InvalidDateWeekError(AYear, AWeekOfYear, ADayOfWeek);
end;

procedure DecodeDateWeek(const AValue: TDateTime; out AYear, AWeekOfYear, ADayOfWeek: Word);
begin
  ADayOfWeek := DayOfTheWeek(AValue);
  AWeekOfYear := WeekOfTheYear(AValue, AYear);
end;

function TryEncodeDateDay(const AYear, ADayOfYear: Word; out AValue: TDateTime): Boolean;
begin
  AValue := 0;
  Result := IsValidDateDay(AYear, ADayOfYear);
  if Result then
    AValue := StartOfAYear(AYear) + ADayOfYear - 1;
end;

function EncodeDateDay(const AYear, ADayOfYear: Word): TDateTime;
begin
  if not TryEncodeDateDay(AYear, ADayOfYear, Result) then
    InvalidDateDayError(AYear, ADayOfYear);
end;

procedure DecodeDateDay(const AValue: TDateTime; out AYear, ADayOfYear: Word);
begin
  AYear := YearOf(AValue);
  ADayOfYear := DayOfTheYear(AValue);
end;

function TryEncodeDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word; out AValue: TDateTime): Boolean;
var
  Thursday: TDateTime;
begin
  AValue := 0;
  Result := IsValidDate(AYear, AMonth, 1) and (AWeekOfMonth >= 1) and (AWeekOfMonth <= 5) and (ADayOfWeek >= 1) and (ADayOfWeek <= 7);
  if not Result then
    Exit;
  { the 4th is in the first week; a week is the month's that its Thursday is in }
  Thursday := StartOfTheWeek(EncodeDate(AYear, AMonth, 4)) + (AWeekOfMonth - 1) * 7 + 3;
  Result := MonthOf(Thursday) = AMonth;
  if Result then
    AValue := Thursday - 4 + ADayOfWeek;
end;

function EncodeDateMonthWeek(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word): TDateTime;
begin
  if not TryEncodeDateMonthWeek(AYear, AMonth, AWeekOfMonth, ADayOfWeek, Result) then
    InvalidDateMonthWeekError(AYear, AMonth, AWeekOfMonth, ADayOfWeek);
end;

procedure DecodeDateMonthWeek(const AValue: TDateTime; out AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word);
var
  D: Word;
begin
  ADayOfWeek := DayOfTheWeek(AValue);
  DecodeDate(Trunc(AValue) - ADayOfWeek + 4, AYear, AMonth, D);
  AWeekOfMonth := (D - 1) div 7 + 1;
end;

function TryEncodeTimeInterval(Hour, Min, Sec, MSec: Word; out Time: TDateTime): Boolean;
begin
  Time := 0;
  Result := (Min < 60) and (Sec < 60) and (MSec < 1000);
  if Result then
    Time := FromMs(Int64(Hour) * 3600000 + Min * 60000 + Sec * 1000 + MSec);
end;

function EncodeTimeInterval(Hour, Minute, Second, MilliSecond: Word): TDateTime;
begin
  if not TryEncodeTimeInterval(Hour, Minute, Second, MilliSecond, Result) then
    raise EConvertError.CreateFmt('%d:%d:%d.%d is not a valid time', [Hour, Minute, Second, MilliSecond]);
end;

{ one part changed }

function TryRecodeDateTime(const AValue: TDateTime; const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word;
  out AResult: TDateTime): Boolean;
var
  Y, M, D, H, N, S, MS: Word;

  procedure Part(var P: Word; V: Word);
  begin
    if V <> RecodeLeaveFieldAsIs then
      P := V;
  end;

begin
  DecodeDateTime(AValue, Y, M, D, H, N, S, MS);
  Part(Y, AYear);
  Part(M, AMonth);
  Part(D, ADay);
  Part(H, AHour);
  Part(N, AMinute);
  Part(S, ASecond);
  Part(MS, AMilliSecond);
  Result := TryEncodeDateTime(Y, M, D, H, N, S, MS, AResult);
end;

function RecodeDateTime(const AValue: TDateTime; const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
begin
  if not TryRecodeDateTime(AValue, AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond, Result) then
    InvalidDateTimeError(AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond, AValue);
end;

const
  Same = RecodeLeaveFieldAsIs;

function RecodeYear(const AValue: TDateTime; const AYear: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, AYear, Same, Same, Same, Same, Same, Same);
end;

function RecodeMonth(const AValue: TDateTime; const AMonth: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, AMonth, Same, Same, Same, Same, Same);
end;

function RecodeDay(const AValue: TDateTime; const ADay: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, ADay, Same, Same, Same, Same);
end;

function RecodeHour(const AValue: TDateTime; const AHour: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, Same, AHour, Same, Same, Same);
end;

function RecodeMinute(const AValue: TDateTime; const AMinute: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, Same, Same, AMinute, Same, Same);
end;

function RecodeSecond(const AValue: TDateTime; const ASecond: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, Same, Same, Same, ASecond, Same);
end;

function RecodeMilliSecond(const AValue: TDateTime; const AMilliSecond: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, Same, Same, Same, Same, AMilliSecond);
end;

function RecodeDate(const AValue: TDateTime; const AYear, AMonth, ADay: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, AYear, AMonth, ADay, Same, Same, Same, Same);
end;

function RecodeTime(const AValue: TDateTime; const AHour, AMinute, ASecond, AMilliSecond: Word): TDateTime;
begin
  Result := RecodeDateTime(AValue, Same, Same, Same, AHour, AMinute, ASecond, AMilliSecond);
end;

{ compared }

function Compared(A, B: Int64): TValueRelationship;
begin
  if A < B then
    Result := LessThanValue
  else if A > B then
    Result := GreaterThanValue
  else
    Result := EqualsValue;
end;

function CompareDateTime(const A, B: TDateTime): TValueRelationship;
begin
  Result := Compared(ToMs(A), ToMs(B));
end;

function SameDateTime(const A, B: TDateTime): Boolean;
begin
  Result := ToMs(A) = ToMs(B);
end;

function CompareDate(const A, B: TDateTime): TValueRelationship;
begin
  Result := Compared(Trunc(A), Trunc(B));
end;

function SameDate(const A, B: TDateTime): Boolean;
begin
  Result := Trunc(A) = Trunc(B);
end;

function CompareTime(const A, B: TDateTime): TValueRelationship;
begin
  Result := Compared(MilliSecondOfTheDay(A), MilliSecondOfTheDay(B));
end;

function SameTime(const A, B: TDateTime): Boolean;
begin
  Result := MilliSecondOfTheDay(A) = MilliSecondOfTheDay(B);
end;

{ the third Friday }

function NthDayOfWeek(const AValue: TDateTime): Word;
begin
  Result := (DayOf(AValue) - 1) div 7 + 1;
end;

procedure DecodeDayOfWeekInMonth(const AValue: TDateTime; out AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word);
var
  D: Word;
begin
  DecodeDate(AValue, AYear, AMonth, D);
  ANthDayOfWeek := (D - 1) div 7 + 1;
  ADayOfWeek := DayOfTheWeek(AValue);
end;

function TryEncodeDayOfWeekInMonth(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word; out AValue: TDateTime): Boolean;
var
  D: Integer;
begin
  AValue := 0;
  Result := IsValidDate(AYear, AMonth, 1) and (ANthDayOfWeek >= 1) and (ADayOfWeek >= 1) and (ADayOfWeek <= 7);
  if not Result then
    Exit;
  D := 1 + (ADayOfWeek - DayOfTheWeek(EncodeDate(AYear, AMonth, 1)) + 7) mod 7 + (ANthDayOfWeek - 1) * 7;
  Result := D <= DaysInAMonth(AYear, AMonth);
  if Result then
    AValue := EncodeDate(AYear, AMonth, D);
end;

function EncodeDayOfWeekInMonth(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word): TDateTime;
begin
  if not TryEncodeDayOfWeekInMonth(AYear, AMonth, ANthDayOfWeek, ADayOfWeek, Result) then
    InvalidDayOfWeekInMonthError(AYear, AMonth, ANthDayOfWeek, ADayOfWeek);
end;

{ errors }

procedure InvalidDateTimeError(const AYear, AMonth, ADay, AHour, AMinute, ASecond, AMilliSecond: Word; const ABaseDate: TDateTime);

  function Part(V: Word; const Fmt: string): string;
  begin
    if V = Same then
      Result := '?'
    else
      Result := Format(Fmt, [V]);
  end;

begin
  raise EConvertError.Create('''' + Part(AYear, '%.4d') + '-' + Part(AMonth, '%.2d') + '-' + Part(ADay, '%.2d') + ' ' + Part(AHour, '%.2d') +
    ':' + Part(AMinute, '%.2d') + ':' + Part(ASecond, '%.2d') + '.' + Part(AMilliSecond, '%.3d') + ''' is not a valid date and time');
end;

procedure InvalidDateWeekError(const AYear, AWeekOfYear, ADayOfWeek: Word);
begin
  raise EConvertError.CreateFmt('Invalid date week: [%d, %d, %d]', [AYear, AWeekOfYear, ADayOfWeek]);
end;

procedure InvalidDateDayError(const AYear, ADayOfYear: Word);
begin
  raise EConvertError.CreateFmt('Invalid date day: [%d, %d]', [AYear, ADayOfYear]);
end;

procedure InvalidDateMonthWeekError(const AYear, AMonth, AWeekOfMonth, ADayOfWeek: Word);
begin
  raise EConvertError.CreateFmt('Invalid date month week: [%d, %d, %d, %d]', [AYear, AMonth, AWeekOfMonth, ADayOfWeek]);
end;

procedure InvalidDayOfWeekInMonthError(const AYear, AMonth, ANthDayOfWeek, ADayOfWeek: Word);
begin
  raise EConvertError.CreateFmt('Invalid day of week in month: [%d, %d, %d, %d]', [AYear, AMonth, ANthDayOfWeek, ADayOfWeek]);
end;

{ other counts }

function DateTimeToJulianDate(const AValue: TDateTime): Double;
begin
  Result := ToMs(AValue) / MsPerDay + EpochAsJulianDate;
end;

function TryJulianDateToDateTime(const AValue: Double; out ADateTime: TDateTime): Boolean;
var
  M: Int64;
begin
  M := Round((AValue - EpochAsJulianDate) * MsPerDay);
  Result := (M >= Int64(-693593) * MsPerDay) and (M < Int64(2958466) * MsPerDay);
  ADateTime := 0;
  if Result then
    ADateTime := FromMs(M);
end;

function JulianDateToDateTime(const AValue: Double): TDateTime;
begin
  if not TryJulianDateToDateTime(AValue, Result) then
    raise EConvertError.CreateFmt('%f Julian cannot be represented as a DateTime', [AValue]);
end;

function DateTimeToModifiedJulianDate(const AValue: TDateTime): Double;
begin
  Result := DateTimeToJulianDate(AValue) - 2400000.5;
end;

function ModifiedJulianDateToDateTime(const AValue: Double): TDateTime;
begin
  Result := JulianDateToDateTime(AValue + 2400000.5);
end;

function TryModifiedJulianDateToDateTime(const AValue: Double; out ADateTime: TDateTime): Boolean;
begin
  Result := TryJulianDateToDateTime(AValue + 2400000.5, ADateTime);
end;

function DateTimeToUnix(const AValue: TDateTime; AInputIsUTC: Boolean): Int64;
var
  M: Int64;
begin
  if AInputIsUTC then
    M := ToMs(AValue)
  else
    M := ToMs(Shift(AValue, 1));
  M := M - Int64(UnixDateDelta) * MsPerDay;
  Result := M div 1000;
  if (M mod 1000) < 0 then
    Dec(Result);
end;

function UnixToDateTime(const AValue: Int64; AReturnUTC: Boolean): TDateTime;
begin
  Result := FromMs((AValue + Int64(UnixDateDelta) * 86400) * 1000);
  if not AReturnUTC then
    Result := Shift(Result, 0);
end;

function DateTimeToMilliseconds(const ADateTime: TDateTime): Int64;
begin
  { from the year 1 on }
  Result := ToMs(ADateTime) + Int64(693594) * MsPerDay;
end;

function DateTimeToMac(const AValue: TDateTime): Int64;
begin
  Result := (ToMs(AValue) - Int64(MacDateDelta) * MsPerDay) div 1000;
end;

function MacToDateTime(const AValue: Int64): TDateTime;
begin
  Result := FromMs((AValue + Int64(MacDateDelta) * 86400) * 1000);
end;

function UnixTimeStampToMac(const AValue: Int64): Int64;
begin
  Result := AValue + Int64(UnixDateDelta - MacDateDelta) * 86400;
end;

function MacTimeStampToUnix(const AValue: Int64): Int64;
begin
  Result := AValue - Int64(UnixDateDelta - MacDateDelta) * 86400;
end;

function DateTimeToDosDateTime(const AValue: TDateTime): LongInt;
var
  Y, M, D, H, N, S, MS: Word;
begin
  DecodeDateTime(AValue, Y, M, D, H, N, S, MS);
  Result := LongInt((LongWord(Y - 1980) shl 25) or (LongWord(M) shl 21) or (LongWord(D) shl 16) or (LongWord(H) shl 11) or
    (LongWord(N) shl 5) or (S div 2));
end;

function DosDateTimeToDateTime(AValue: LongInt): TDateTime;
var
  V: LongWord;
begin
  V := LongWord(AValue);
  Result := EncodeDateTime((V shr 25) + 1980, (V shr 21) and 15, (V shr 16) and 31, (V shr 11) and 31, (V shr 5) and 63, (V and 31) * 2, 0);
end;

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

{ ISO 8601 }

function DateToISO8601(const ADate: TDateTime; AInputIsUTC: Boolean): string;
var
  Y, M, D, H, N, S, MS: Word;
  Zone: Int64;
  V: TDateTime;
  Sign: Char;
begin
  Zone := 0;
  V := ADate;
  if not AInputIsUTC then
  begin
    { a zone's difference has whole minutes there; about 1900 clocks went by the sun, to the second: the same moment }
    V := Shift(ADate, 1);
    Zone := (ToMs(ADate) - ToMs(V)) div 60000;
    V := FromMs(ToMs(V) + Zone * 60000);
  end;
  DecodeDateTime(V, Y, M, D, H, N, S, MS);
  Result := Format('%.4d-%.2d-%.2dT%.2d:%.2d:%.2d.%.3d', [Y, M, D, H, N, S, MS]);
  if AInputIsUTC then
    Result := Result + 'Z'
  else
  begin
    Sign := '+';
    if Zone < 0 then
      Sign := '-';
    Result := Result + Format('%s%.2d:%.2d', [Sign, Abs(Zone) div 60, Abs(Zone) mod 60]);
  end;
end;

function TryISO8601ToDate(const AISODate: string; out Value: TDateTime; AReturnUTC: Boolean): Boolean;
var
  S: string;
  At: Integer;

  { N digits as a number }
  function Num(N: Integer; out V: Word): Boolean;
  var
    I: Integer;
  begin
    V := 0;
    Result := At + N - 1 <= Length(S);
    if Result then
      for I := 0 to N - 1 do
        if S[At + I] in ['0'..'9'] then
          V := V * 10 + Ord(S[At + I]) - 48
        else
          Exit(False);
    Inc(At, N);
  end;

  function Is_(const C: string): Boolean;
  begin
    Result := (At <= Length(S)) and (Pos(S[At], C) > 0);
    if Result then
      Inc(At);
  end;

  function Digits: Integer;
  begin
    Result := 0;
    while (At + Result <= Length(S)) and (S[At + Result] in ['0'..'9']) do
      Inc(Result);
  end;

var
  Y, M, D, H, N, Sec, MS, ZH, ZM: Word;
  Ms1: Int64;
  Day: TDateTime;
  I, F: Integer;
  Dash, Minus: Boolean;
begin
  Value := 0;
  Result := False;
  S := Trim(AISODate);
  At := 1;
  M := 1;
  D := 1;
  if not Num(4, Y) then
    Exit;
  Day := 0;
  Dash := Is_('-');
  if Is_('Ww') then
  begin
    { 2026-W53-4 }
    D := 1;
    if not Num(2, M) then
      Exit;
    if Is_('-') or (not Dash and (Digits = 1)) then
      if not Num(1, D) then
        Exit;
    if not TryEncodeDateWeek(Y, M, Day, D) then
      Exit;
  end
  else if Digits = 3 then
  begin
    { 2026-365 }
    Num(3, D);
    if not TryEncodeDateDay(Y, D, Day) then
      Exit;
  end
  else
  begin
    if Digits >= 2 then
    begin
      if not Num(2, M) then
        Exit;
      if Is_('-') or (not Dash and (Digits >= 2)) then
        if not Num(2, D) then
          Exit;
    end
    else if Dash then
      Exit;
    if not IsValidDate(Y, M, D) then
      Exit;
    Day := EncodeDate(Y, M, D);
  end;
  Ms1 := ToMs(Day);
  if Is_('Tt ') then
  begin
    N := 0;
    Sec := 0;
    MS := 0;
    if not Num(2, H) then
      Exit;
    if Is_(':') or (Digits >= 2) then
    begin
      if not Num(2, N) then
        Exit;
      if Is_(':') or (Digits >= 2) then
      begin
        if not Num(2, Sec) then
          Exit;
        if Is_('.,') then
        begin
          F := Digits;
          if F = 0 then
            Exit;
          for I := 0 to 2 do
          begin
            MS := MS * 10;
            if I < F then
              MS := MS + Ord(S[At + I]) - 48;
          end;
          Inc(At, F);
        end;
      end;
    end;
    { (a leap second) }
    if (Sec = 60) and (N = 59) then
      Sec := 59;
    if not IsValidTime(H, N, Sec, MS) then
      Exit;
    Ms1 := Ms1 + H * 3600000 + N * 60000 + Sec * 1000 + MS;
    if not Is_('Zz') and (At <= Length(S)) then
    begin
      Minus := S[At] = '-';
      if not Is_('+-') then
        Exit;
      ZM := 0;
      if not Num(2, ZH) then
        Exit;
      if Is_(':') or (Digits = 2) then
        if not Num(2, ZM) then
          Exit;
      if (ZH > 24) or (ZM > 59) then
        Exit;
      if Minus then
        Ms1 := Ms1 + (ZH * 60 + ZM) * 60000
      else
        Ms1 := Ms1 - (ZH * 60 + ZM) * 60000;
    end;
  end;
  if At <= Length(S) then
    Exit;
  Value := FromMs(Ms1);
  if not AReturnUTC then
    Value := Shift(Value, 0);
  Result := True;
end;

function ISO8601ToDate(const AISODate: string; AReturnUTC: Boolean): TDateTime;
begin
  if not TryISO8601ToDate(AISODate, Result, AReturnUTC) then
    raise EDateTimeException.CreateFmt('Invalid date string: %s', [AISODate]);
end;

function ISO8601ToDateDef(const AISODate: string; ADefault: TDateTime; AReturnUTC: Boolean): TDateTime;
begin
  if not TryISO8601ToDate(AISODate, Result, AReturnUTC) then
    Result := ADefault;
end;

{ TTimeZone }

class destructor TTimeZone.Destroy;
begin
  FreeAndNil(FLocal);
end;

class function TTimeZone.GetLocal: TTimeZone;
begin
  if FLocal = nil then
    FLocal := TTimeZone.Create;
  Result := FLocal;
end;

function TTimeZone.ToUniversalTime(const ADateTime: TDateTime): TDateTime;
begin
  Result := Shift(ADateTime, 1);
end;

function TTimeZone.ToLocalTime(const ADateTime: TDateTime): TDateTime;
begin
  Result := Shift(ADateTime, 0);
end;

function TTimeZone.GetUtcOffset(const ADateTime: TDateTime): TTimeSpan;
begin
  Result := TTimeSpan.Create((ToMs(ADateTime) - ToMs(Shift(ADateTime, 1))) * 10000);
end;

function TTimeZone.GetCurrentOffset: TTimeSpan;
begin
  Result := GetUtcOffset(Now);
end;

{ GMT+02:00 }
function TTimeZone.GetName: string;
var
  M: Int64;
begin
  M := GetCurrentOffset.Ticks div 600000000;
  Result := 'GMT';
  if M < 0 then
    Result := Result + Format('-%.2d:%.2d', [-M div 60, -M mod 60])
  else if M > 0 then
    Result := Result + Format('+%.2d:%.2d', [M div 60, M mod 60]);
end;

end.
