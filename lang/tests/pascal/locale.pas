{ locale: el-GR }
program Locale;
{ P13: FloatToStr, Format, StrToFloat follow the system's locale; Str, Val and Write do not }
uses
  SysUtils;

var
  D: Double;
  S: string;
  Code: Integer;
begin
  WriteLn(FloatToStr(1.5), ' ', Format('%.2f %n', [2.25, 1234.5]), ' ', FormatSettings.DecimalSeparator);
  WriteLn(StrToFloat('2,5'):0:2, ' ', TryStrToFloat('2.5', D));
  Str(1.5:0:1, S);
  Val('3.25', D, Code);
  WriteLn(S, ' ', D:0:2, ' ', Code);
end.
