program process2;
// not: web tos (a page and the Atari start no programs)

{ RunCommand, RunCommandIndir (both), RunCommandInDir and RunCommand of a command line, with the test itself as
  the child (ParamStr(0) and a mode word): output, exit status, a folder, errors left out or merged, a program
  not there, 200 KB of output (and 100 KB of errors at the same time) read without either side waiting forever }

uses
  SysUtils, Classes, Process;

{ ---- the child ---- }

procedure Child;
var
  Mode, Line: string;
  I, N: Integer;
begin
  Mode := ParamStr(1);
  if Mode = 'exit' then
    ExitCode := StrToInt(ParamStr(2))
  else if Mode = 'echo' then
  begin
    for I := 2 to ParamCount do
      WriteLn('[', ParamStr(I), ']');
  end
  else if Mode = 'err' then
  begin
    WriteLn('to-out');
    Flush(Output);
    WriteLn(ErrOutput, 'to-err');
    Flush(ErrOutput);
  end
  else if Mode = 'cwd' then
    WriteLn(ExtractFileName(ExcludeTrailingPathDelimiter(GetCurrentDir)))
  else if Mode = 'big' then
  begin
    { N lines of 99 characters and a line end: line I is its number and then letters }
    N := StrToInt(ParamStr(2));
    for I := 1 to N do
    begin
      Line := Format('%.6d', [I]);
      while Length(Line) < 99 do
        Line := Line + Chr(Ord('a') + (I + Length(Line)) mod 26);
      WriteLn(Line);
      if (ParamStr(3) = 'witherr') and (I mod 2 = 0) then
        WriteLn(ErrOutput, Line);
    end;
  end;
end;

{ ---- the parent ---- }

{ (Unix's ExitStatus is waitpid's: the exit code times 256) }
function Code(Status: Integer): Integer;
begin
  if Status > 255 then
    Result := Status shr 8
  else
    Result := Status;
end;

function NoCR(const S: string): string;
begin
  Result := StringReplace(S, #13, '', [rfReplaceAll]);
end;

procedure Show(const Title, Text: string);
var
  L: TStringList;
  I: Integer;
begin
  L := TStringList.Create;
  L.Text := NoCR(Text);
  WriteLn(Title, ': ', L.Count, ' line(s)');
  for I := 0 to L.Count - 1 do
    WriteLn('  ', L[I]);
  L.Free;
end;

procedure ShowBig(const Title, Text: string; Merged: Boolean);
var
  S: string;
  I: Integer;
  Sum: LongInt;
  L: TStringList;
begin
  S := NoCR(Text);
  Sum := 0;
  for I := 1 to Length(S) do
    Sum := (Sum * 31 + Ord(S[I])) mod 1000003;
  L := TStringList.Create;
  L.Text := S;
  { (merged: how the two streams interleave varies, only the counts don't) }
  if Merged then
    WriteLn(Title, ': ', Length(S), ' bytes, ', L.Count, ' lines')
  else
    WriteLn(Title, ': ', Length(S), ' bytes, ', L.Count, ' lines, sum ', Sum);
  if (L.Count > 0) and not Merged then
  begin
    WriteLn('  first ', L[0]);
    WriteLn('  last  ', L[L.Count - 1]);
  end;
  L.Free;
end;

procedure Parent;
var
  Exe, S, Dir: string;
  B: Boolean;
  R, ES: Integer;
begin
  Exe := ParamStr(0);

  S := '';
  B := RunCommand(Exe, ['echo', 'one', 'two words'], S);
  WriteLn('runcommand ', B);
  Show('  output', S);

  S := '';
  B := RunCommand(Exe, ['exit', '4'], S);
  WriteLn('runcommand exit 4: ', B, ' output ', Length(S));

  S := '';
  B := RunCommand(Exe, ['err'], S);
  WriteLn('runcommand err: ', B);
  Show('  output', S);

  S := '';
  B := RunCommand(Exe, ['err'], S, [poStderrToOutPut]);
  WriteLn('runcommand err merged: ', B);
  Show('  output', S);

  { (the options RunCommand doesn't take are dropped) }
  S := '';
  B := RunCommand(Exe, ['echo', 'w'], S, [poWaitOnExit, poRunSuspended, poNoConsole]);
  WriteLn('runcommand forbidden options: ', B);
  Show('  output', S);

  Dir := 'procsub2';
  CreateDir(Dir);
  S := '';
  ES := -1;
  R := RunCommandIndir(Dir, Exe, ['cwd'], S, ES);
  WriteLn('runcommandindir: ', R, ' exitstatus ', Code(ES));
  Show('  output', S);

  S := '';
  ES := -1;
  R := RunCommandIndir('', Exe, ['exit', '6'], S, ES);
  WriteLn('runcommandindir exit 6: ', R, ' exitstatus ', Code(ES));

  S := '';
  B := RunCommandIndir(Dir, Exe, ['cwd'], S);
  WriteLn('runcommandindir (boolean): ', B);
  Show('  output', S);

  S := '';
  B := RunCommandIndir(Dir, Exe, ['exit', '1'], S);
  WriteLn('runcommandindir (boolean) exit 1: ', B);

  S := '';
  B := RunCommandInDir(Dir, Exe + ' cwd', S);
  WriteLn('runcommandindir (command line): ', B);
  Show('  output', S);
  RemoveDir(Dir);

  S := '';
  B := RunCommand(Exe + ' echo "a b" c', S);
  WriteLn('runcommand (command line): ', B);
  Show('  output', S);

  S := '';
  B := RunCommand(Exe + ' exit 9', S);
  WriteLn('runcommand (command line) exit 9: ', B);

  S := 'x';
  B := RunCommand('gx-no-such-program-here', ['a'], S);
  WriteLn('runcommand missing: ', B, ' output ', Length(S));

  S := '';
  ES := -1;
  R := RunCommandIndir('', 'gx-no-such-program-here', [], S, ES);
  WriteLn('runcommandindir missing: ', R);

  S := '';
  B := RunCommand(Exe, ['big', '2048'], S);
  WriteLn('big ', B);
  ShowBig('  output', S, False);

  S := '';
  B := RunCommand(Exe, ['big', '1024', 'witherr'], S);
  WriteLn('big with errors ', B);
  ShowBig('  output', S, False);

  S := '';
  B := RunCommand(Exe, ['big', '1024', 'witherr'], S, [poStderrToOutPut]);
  WriteLn('big with errors merged ', B);
  ShowBig('  output', S, True);
end;

begin
  if ParamCount > 0 then
    Child
  else
    Parent;
end.
