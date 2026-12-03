program SysUtil1;
{ SysUtils: Format, conversions, exceptions for errors, strings, file names, dates }
uses
  SysUtils;

var
  I: Integer;
  D: Double;
  S: string;
  Y, M, Dd: Word;
  T: TDateTime;
begin
  WriteLn(Format('%d items, %s, %5.2f, [%-6s], %x, %.3d, %%', [42, 'text', 3.14159, 'ab', 255, 7]));
  WriteLn(Format('%2:s %1:s %0:s', ['a', 'b', 'c']));
  WriteLn(Format('%e | %g | %n', [1234.5, 0.00001, 1234567.891]));
  WriteLn(IntToStr(-17), ' ', IntToStr(Int64(12345678901)), ' ', IntToHex(255, 4));
  WriteLn(StrToInt('123') + 1, ' ', StrToIntDef('x', -1), ' ', StrToInt('$1F'));
  WriteLn(FloatToStr(1.5), ' ', FloatToStr(1E20), ' ', FloatToStr(0.1 + 0.2), ' ', FloatToStr(-2.5E-7));
  WriteLn(FloatToStrF(1234.5678, ffFixed, 15, 2), ' ', FloatToStrF(1234.5678, ffNumber, 15, 1), ' ', FloatToStrF(1234.5678, ffExponent, 4, 2));
  WriteLn(FormatFloat('0.00', 2.345), ' ', FormatFloat('#,##0.0', 12345.67));
  D := StrToFloat('2.75');
  WriteLn(D:0:2, ' ', TryStrToFloat('abc', D), ' ', BoolToStr(True, True), ' ', StrToBool('yes'));
  try
    I := StrToInt('12x');
    WriteLn(I);
  except
    on E: EConvertError do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
  try
    I := 0;
    WriteLn(10 div I);
  except
    on E: EDivByZero do
      WriteLn(E.ClassName, ': ', E.Message);
  end;
  try
    raise Exception.CreateFmt('code %d at %s', [7, 'here']);
  except
    on E: Exception do
      WriteLn(E.Message);
  end;
  WriteLn('[', Trim('  x y  '), '][', TrimLeft('  x '), '][', TrimRight(' x  '), ']');
  WriteLn(CompareText('abc', 'ABD') < 0, ' ', SameText('Hello', 'hELLO'), ' ', QuotedStr('it''s'));
  WriteLn(StringReplace('a-b-c', '-', '+', [rfReplaceAll]), ' ', StringReplace('A-b-C', 'b', 'X', [rfIgnoreCase]));
  S := 'dir' + PathDelim + 'sub' + PathDelim + 'name.txt';
  WriteLn(ExtractFileName(S), ' ', ExtractFileExt(S), ' ', ExtractFileName(ChangeFileExt(S, '.bak')), ' ', ExtractFileName(ExcludeTrailingPathDelimiter(ExtractFilePath(S))));
  T := EncodeDate(2024, 2, 29) + EncodeTime(13, 45, 30, 0);
  DecodeDate(T, Y, M, Dd);
  WriteLn(Y, '-', M, '-', Dd, ' ', DayOfWeek(T), ' ', IsLeapYear(2024), ' ', IsLeapYear(1900));
  WriteLn(FormatDateTime('yyyy-mm-dd hh:nn:ss', T), ' ', FormatDateTime('yyyy-mm-dd', IncMonth(T, 12)));
  WriteLn(FileExists('npt_no_such_file.txt'), ' ', DirectoryExists('.'), ' ', IsValidIdent('_ok1'), ' ', IsValidIdent('1no'));
end.
