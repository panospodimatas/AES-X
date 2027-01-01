program datesold1;
{$MODE DELPHI}
uses SysUtils, DateUtils;
var D: TDateTime; H, M, S, Z: Word;
begin
  D := EncodeDate(1899, 12, 1) - EncodeTime(6, 0, 0, 500);
  WriteLn(D:0:8); DecodeTime(D, H, M, S, Z); WriteLn(H, ' ', M, ' ', S, ' ', Z);
  WriteLn(FormatDateTime('ss', D)); WriteLn(FormatDateTime('hh":"nn":"ss', D)); WriteLn(FormatDateTime('zzz', D)); WriteLn(FormatDateTime('yyyy"-"mm"-"dd', D));
  WriteLn(DateTimeToStr(D)); WriteLn(MilliSecondOf(D)); WriteLn(SecondOf(D));
  D := 2.25; D := D + 0.5 / 86400; WriteLn(FormatDateTime('hh":"nn":"ss"."zzz', D));
end.
