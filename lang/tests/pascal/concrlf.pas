program concrlf;
// not: linux freebsd netbsd gemx web tos
{ A #13#10 in what goes to Windows' console is one end of a line, not two }
{$APPTYPE CONSOLE}
begin
  Write('a'#13#10'b'#13#10#13#10'c');
  WriteLn;
  WriteLn('d'#13#10);
  WriteLn('e');
end.
