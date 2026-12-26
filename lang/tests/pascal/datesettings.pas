program datesettings;
{ DefaultFormatSettings' date and time formats, once a program has set them }
{$MODE DELPHI}{$H+}
uses SysUtils, DB;
function C(const A, B: string): Integer; begin Result := CompareStr(A, B); end;
function V(A, B: Pointer): Integer;
begin
  Result := 0;
  case Length('ab') of 2: Result := C(string(PWideChar(A)), string(PWideChar(B))); end;
end;
var X, Y: array[0..5] of WideChar;
begin
  X := 'w7'; Y := 'w1';
  WriteLn(V(@X, @Y) > 0, V(@Y, @X) < 0);
  DefaultFormatSettings.DateSeparator := '-'; DefaultFormatSettings.TimeSeparator := ':';
  DefaultFormatSettings.ShortDateFormat := 'yyyy-mm-dd'; DefaultFormatSettings.LongTimeFormat := 'hh:nn:ss';
  WriteLn(DateTimeToStr(46000.25), ' ', FormatDateTime('c', 46000.25), ' ', FormatDateTime('ddddd', 46000.25));
end.
