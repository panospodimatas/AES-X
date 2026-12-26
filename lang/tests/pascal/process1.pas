program process1;
// not: web tos (a page and the Atari start no programs)

{ TProcess with the test itself as the child (ParamStr(0) and a mode word): the exit status with and without
  poWaitOnExit, Running and WaitOnExit, pipes (output, input closed for an end, errors on their own or in the
  output), quoted parameters, CommandLine, CurrentDirectory, Environment, Terminate, a program not there }

uses
  SysUtils, Classes, Process;

{ ---- the child ---- }

procedure Child;
var
  Mode, S: string;
  I, N: Integer;
begin
  Mode := ParamStr(1);
  { (the exit code set and the program ended, not Halt: gxPascal's leak check would see Mode) }
  if Mode = 'exit' then
    ExitCode := StrToInt(ParamStr(2))
  else if Mode = 'echo' then
  begin
    for I := 2 to ParamCount do
      WriteLn('[', ParamStr(I), ']');
  end
  else if Mode = 'upper' then
  begin
    N := 0;
    while not Eof(Input) do
    begin
      ReadLn(S);
      WriteLn(UpperCase(S));
      Inc(N);
    end;
    WriteLn('lines ', N);
  end
  else if Mode = 'err' then
  begin
    WriteLn('to-out');
    Flush(Output);
    WriteLn(ErrOutput, 'to-err');
    Flush(ErrOutput);
    ExitCode := 2;
  end
  else if Mode = 'cwd' then
    WriteLn(ExtractFileName(ExcludeTrailingPathDelimiter(GetCurrentDir)))
  else if Mode = 'env' then
  begin
    WriteLn('GXPROCTEST=', GetEnvironmentVariable('GXPROCTEST'));
    WriteLn('GXPROCNOTSET=', GetEnvironmentVariable('GXPROCNOTSET'));
  end
  else if Mode = 'sleep' then
    Sleep(20000);
end;

{ ---- the parent ---- }

{ all a pipe gives until its end, without the CRs a Windows child writes }
function ReadAll(S: TStream): string;
var
  Buf, T: string;
  N: Integer;
begin
  T := '';
  SetLength(Buf, 256);
  repeat
    N := S.Read(Buf[1], Length(Buf));
    if N > 0 then
      T := T + Copy(Buf, 1, N);
  until N <= 0;
  Result := StringReplace(T, #13, '', [rfReplaceAll]);
end;

procedure Show(const Title, Text: string);
var
  L: TStringList;
  I: Integer;
begin
  L := TStringList.Create;
  L.Text := Text;
  WriteLn(Title, ': ', L.Count, ' line(s)');
  for I := 0 to L.Count - 1 do
    WriteLn('  ', L[I]);
  L.Free;
end;

function NewChild(const Mode: string): TProcess;
begin
  Result := TProcess.Create(nil);
  Result.Executable := ParamStr(0);
  Result.Parameters.Add(Mode);
end;

procedure Parent;
var
  P: TProcess;
  S: string;
  Dir: string;
begin
  { poWaitOnExit: done when Execute returns }
  P := NewChild('exit');
  P.Parameters.Add('3');
  P.Options := [poWaitOnExit];
  P.Execute;
  WriteLn('waitonexit: running ', P.Running, ' exitstatus ', P.ExitStatus, ' exitcode ', P.ExitCode);
  WriteLn('pid>0 ', P.ProcessID > 0, ' handle<>0 ', P.Handle <> 0);
  P.Free;

  { WaitOnExit afterwards }
  P := NewChild('exit');
  P.Parameters.Add('5');
  P.Execute;
  WriteLn('wait: ', P.WaitOnExit, ' running ', P.Running, ' exitstatus ', P.ExitStatus, ' exitcode ', P.ExitCode);
  P.Free;

  { Running until it ends }
  P := NewChild('exit');
  P.Parameters.Add('0');
  P.Execute;
  while P.Running do
    Sleep(10);
  WriteLn('poll: running ', P.Running, ' exitcode ', P.ExitCode);
  P.Free;

  { output through a pipe; parameters with spaces }
  P := NewChild('echo');
  P.Parameters.Add('one');
  P.Parameters.Add('two words');
  P.Options := [poUsePipes];
  P.Execute;
  WriteLn('streams: input ', Assigned(P.Input), ' output ', Assigned(P.Output), ' stderr ', Assigned(P.Stderr));
  S := ReadAll(P.Output);
  P.WaitOnExit;
  Show('echo', S);
  P.Free;

  { input through a pipe, closed so the child sees its end }
  P := NewChild('upper');
  P.Options := [poUsePipes];
  P.Execute;
  S := 'hello pipes' + LineEnding + 'Second Line' + LineEnding;
  P.Input.Write(S[1], Length(S));
  P.CloseInput;
  WriteLn('closeinput: input ', Assigned(P.Input));
  S := ReadAll(P.Output);
  P.WaitOnExit;
  Show('upper', S);
  WriteLn('upper exitcode ', P.ExitCode);
  P.Free;

  { errors on their own pipe }
  P := NewChild('err');
  P.Options := [poUsePipes];
  P.Execute;
  Show('out', ReadAll(P.Output));
  Show('err', ReadAll(P.Stderr));
  P.WaitOnExit;
  WriteLn('err exitcode ', P.ExitCode);
  P.Free;

  { errors in the output }
  P := NewChild('err');
  P.Options := [poUsePipes, poStderrToOutPut];
  P.Execute;
  WriteLn('stderrtooutput: stderr ', Assigned(P.Stderr));
  Show('merged', ReadAll(P.Output));
  P.WaitOnExit;
  P.Free;

  { CommandLine (Free Pascal: deprecated) splits into Executable and Parameters }
  P := TProcess.Create(nil);
  P.CommandLine := ParamStr(0) + ' echo x "y z"';
  WriteLn('commandline: executable ', P.Executable = ParamStr(0), ' parameters ', P.Parameters.Count);
  WriteLn('  ', P.Parameters[0], '|', P.Parameters[1], '|', P.Parameters[2]);
  P.Options := [poUsePipes];
  P.Execute;
  Show('commandline', ReadAll(P.Output));
  P.WaitOnExit;
  P.Free;

  { CurrentDirectory }
  Dir := 'procsub';
  CreateDir(Dir);
  P := NewChild('cwd');
  P.CurrentDirectory := Dir;
  P.Options := [poUsePipes];
  P.Execute;
  Show('cwd', ReadAll(P.Output));
  P.WaitOnExit;
  P.Free;
  RemoveDir(Dir);

  { Environment: the child gets these and no others }
  P := NewChild('env');
  P.Environment.Add('GXPROCTEST=hello env');
  P.Environment.Add('SystemRoot=' + GetEnvironmentVariable('SystemRoot'));
  P.Options := [poUsePipes];
  P.Execute;
  Show('env', ReadAll(P.Output));
  P.WaitOnExit;
  P.Free;

  { Terminate, WaitOnExit with a time limit }
  P := NewChild('sleep');
  P.Execute;
  WriteLn('sleep: running ', P.Running);
  WriteLn('  waitonexit(50) ', P.WaitOnExit(50));
  WriteLn('  terminate ', P.Terminate(7));
  P.WaitOnExit;
  WriteLn('  running ', P.Running);
  P.Free;

  { no such program }
  P := TProcess.Create(nil);
  P.Executable := 'gx-no-such-program-here';
  try
    P.Execute;
    WriteLn('missing: started?');
  except
    on E: Exception do
      WriteLn('missing: ', E.ClassName, ' ', Pos('xecut', E.Message) > 0);
  end;
  P.Free;

  { nothing to run }
  P := TProcess.Create(nil);
  try
    P.Execute;
  except
    on E: EProcess do
      WriteLn('empty: ', E.ClassName, ': ', E.Message);
  end;
  P.Free;
end;

begin
  if ParamCount > 0 then
    Child
  else
    Parent;
end.
