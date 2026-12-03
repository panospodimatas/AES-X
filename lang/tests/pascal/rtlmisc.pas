program RtlMisc;
{ Math, StrUtils, DateUtils }
uses
  SysUtils, Math, StrUtils, DateUtils;

var
  A: TStringDynArray;
  I: Integer;
  T: TDateTime;
begin
  WriteLn(Min(3, 7), ' ', Max(2.5, 1.5):0:1, ' ', Floor(-2.5), ' ', Ceil(2.1), ' ', Power(2, 10):0:0, ' ', IntPower(2, -2):0:2);
  WriteLn(Log10(1000):0:1, ' ', Log2(8):0:1, ' ', Hypot(3, 4):0:1, ' ', RadToDeg(Pi):0:1, ' ', Sign(-3.5), ' ', Sign(Int64(0)));
  WriteLn(MaxIntValue([3, 9, 2]), ' ', MinValue([2.5, -1.0, 3.0]):0:1, ' ', Sum([1.0, 2.0, 3.5]):0:1, ' ', Mean([1.0, 2.0, 3.0]):0:1);
  WriteLn(InRange(5, 1, 10), ' ', EnsureRange(15, 1, 10), ' ', IsNan(NaN), ' ', IsInfinite(Infinity), ' ', SameValue(0.1 + 0.2, 0.3));
  WriteLn(SimpleRoundTo(2.345, -2):0:2, ' ', RoundTo(1234.0, 2):0:0, ' ', Fmod(7.5, 2):0:1);
  WriteLn(LeftStr('Pascal', 3), ' ', RightStr('Pascal', 3), ' ', MidStr('Pascal', 2, 3), ' ', ReverseString('abc'), ' ', DupeString('ab', 3));
  WriteLn(StartsStr('Pa', 'Pascal'), ' ', EndsText('CAL', 'Pascal'), ' ', ContainsText('Pascal', 'SCA'), ' ', ReplaceText('a-A-a', 'a', 'x'));
  WriteLn(PosEx('a', 'banana', 3), ' ', IndexStr('b', ['a', 'b', 'c']), ' ', IndexText('C', ['a', 'b', 'c']), ' ', MatchStr('z', ['a']));
  WriteLn(IfThen(True, 'yes', 'no'), ' ', StuffString('abcdef', 2, 3, 'XY'), ' [', PadLeft('7', 3, '0'), '] [', PadRight('ab', 4), ']');
  A := SplitString('a,b;c', ',;');
  for I := 0 to High(A) do
    Write(A[I], '|');
  WriteLn(Length(A));
  T := EncodeDateTime(2024, 3, 15, 10, 30, 45, 500);
  WriteLn(YearOf(T), ' ', MonthOf(T), ' ', DayOf(T), ' ', HourOf(T), ' ', MinuteOf(T), ' ', SecondOf(T), ' ', MilliSecondOf(T));
  WriteLn(DayOfTheWeek(T), ' ', DayOfTheYear(T), ' ', DaysInMonth(T), ' ', DaysInAMonth(2023, 2), ' ', DaysInYear(T));
  WriteLn(DaysBetween(T, IncDay(T, 10)), ' ', HoursBetween(T, IncHour(T, 5)), ' ', MinutesBetween(T, IncMinute(T, 90)));
  WriteLn(FormatDateTime('yyyy-mm-dd', IncYear(EncodeDate(2024, 2, 29), 1)), ' ', FormatDateTime('yyyy-mm-dd', EndOfTheMonth(T)));
  WriteLn(DateTimeToUnix(EncodeDate(2000, 1, 1)), ' ', FormatDateTime('yyyy-mm-dd hh:nn', UnixToDateTime(86400 * 365)));
end.
