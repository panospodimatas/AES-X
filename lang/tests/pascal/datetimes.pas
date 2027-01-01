program datetimes;
// not: tos
{ dates written with thousandths, Now with them }
uses SysUtils;
var D: TDateTime;
begin
  D := EncodeDate(2026, 12, 31) + EncodeTime(23, 59, 59, 999);
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz', D), ' ', DateTimeToStr(D), ' ', DateToStr(D), ' ', TimeToStr(D), ' ', DayOfWeek(D));
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz ddd', EncodeDate(1850, 7, 4) - 0.25), ' ', FormatDateTime('yyyy', EncodeDate(9999, 12, 31)));
  WriteLn(Frac(Now * 86400) > 0, ' ', Frac(Now * 86400) > 0);
end.
