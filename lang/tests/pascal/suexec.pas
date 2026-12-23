program suexec;
// not: linux freebsd netbsd web gemx tos (cmd.exe; off Windows a program not found is system()'s exit code 127, not EOSError)
{ SysUtils' ExecuteProcess: a program's exit code, and the error when there is no program }
uses SysUtils;

begin
  WriteLn('exec ', ExecuteProcess(GetEnvironmentVariable('ComSpec'), '/c exit 3'));
  WriteLn('exec ', ExecuteProcess(GetEnvironmentVariable('ComSpec'), ['/c', 'exit', '0']));
  try
    ExecuteProcess('Z:\no\such\program.exe', '');
  except
    on E: EOSError do
      WriteLn('exec failed ', E.ClassName, ' ', E.ErrorCode <> 0);
  end;
end.
