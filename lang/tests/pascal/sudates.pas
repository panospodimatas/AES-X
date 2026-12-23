program sudates;
{ SysUtils' dates and times from text, the system's last error, ExecuteProcess }
uses SysUtils;

var
  FS: TFormatSettings;
  D: TDateTime;
  Y, M, Dd: Word;

procedure Show(const Title: string; V: TDateTime);
begin
  WriteLn(Title, ' ', FormatDateTime('yyyy-mm-dd hh:nn:ss.zzz', V));
end;

procedure Try1(const S: string);
begin
  try
    Show('date ' + S, StrToDate(S, FS));
  except
    on E: EConvertError do
      WriteLn('date ', S, ': ', E.Message);
  end;
end;

procedure TryT(const S: string);
begin
  try
    Show('time ' + S, StrToTime(S, FS));
  except
    on E: EConvertError do
      WriteLn('time ', S, ': ', E.ClassName);
  end;
end;

procedure TryDT(const S: string);
begin
  try
    Show('datetime ' + S, StrToDateTime(S, FS));
  except
    on E: EConvertError do
      WriteLn('datetime ', S, ': ', E.Message);
  end;
end;

begin
  FS := FormatSettings;
  FS.ShortDateFormat := 'dd/mm/yyyy';
  FS.DateSeparator := '/';
  FS.TimeSeparator := ':';
  FS.DecimalSeparator := '.';
  FS.TwoDigitYearCenturyWindow := 50;
  Try1('25/12/2024');
  Try1('1/2/2000');
  Try1(' 29/02/2024 ');
  Try1('29/02/2023');
  Try1('31/04/2024');
  Try1('1/2/30');
  Try1('1/2/99');
  Try1('25-12-2024');
  Try1('');
  Try1('1/2/3/4');
  Try1('ab/cd/efgh');
  FS.ShortDateFormat := 'yyyy-mm-dd';
  FS.DateSeparator := '-';
  Try1('2024-12-25');
  FS.ShortDateFormat := 'm/d/yyyy';
  FS.DateSeparator := '/';
  Try1('12/25/2024');
  D := StrToDate('3/4', FS);
  DecodeDate(D, Y, M, Dd);
  WriteLn('two numbers ', M, ' ', Dd, ' ', Y = CurrentYear);
  FS.ShortDateFormat := 'dd/mm/yyyy';
  TryT('13:45');
  TryT('13:45:30');
  TryT('13:45:30.250');
  TryT('1:05 PM');
  TryT('12:00 AM');
  TryT('25:00');
  TryT('xx');
  TryDT('25/12/2024 13:45:30');
  TryDT('25/12/2024');
  TryDT('08:15');
  TryDT('25/12/2024 99:00');
  WriteLn('try ', TryStrToDate('25/12/2024', D, FS), ' ', TryStrToDate('nope', D, FS), ' ',
    TryStrToTime('10:20', D, FS), ' ', TryStrToDateTime('1/1/2001 1:02:03', D, FS));
  Show('def', StrToDateDef('zzz', 1.5));
  WriteLn('encode ', TryEncodeDate(2024, 2, 30, D), ' ', TryEncodeTime(23, 59, 59, 999, D), ' ', TryEncodeTime(24, 0, 0, 0, D));

  FileOpen('no such file.txt', fmOpenRead);
  WriteLn('oserror ', GetLastOSError);
  try
    RaiseLastOSError(2);
  except
    on E: EOSError do
      WriteLn('raised ', E.ErrorCode, ' ', Pos('System error, (OS Code 2)', E.Message) = 1);
  end;
  WriteLn('exec ', ExecuteProcess(GetEnvironmentVariable('ComSpec'), '/c exit 3'));
  try
    ExecuteProcess('Z:\no\such\program.exe', '');
  except
    on E: EOSError do
      WriteLn('exec failed ', E.ClassName, ' ', E.ErrorCode <> 0);
  end;
  Beep;
  WriteLn('done');
end.
