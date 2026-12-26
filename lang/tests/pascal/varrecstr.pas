program varrecstr;
{ The strings of an array of const, by their addresses }
{$MODE DELPHI}{$H+}
uses SysUtils;
type TB = array of Byte;
procedure Show(const A: array of const);
var I: Integer; S: string;
begin
  for I := 0 to High(A) do
    if A[I].VType = vtAnsiString then
    begin
      S := string(A[I].VAnsiString);
      WriteLn(S, ' ', Length(AnsiString(A[I].VAnsiString)), ' ' + AnsiString(A[I].VAnsiString) + '.');
    end;
end;
var P: Pointer; S, T: string; I: Integer;
begin
  S := 'made ' + IntToStr(1);
  for I := 1 to 3 do Show([S, S + 'x']);
  P := nil;
  string(P) := S + '!';
  T := string(P);
  WriteLn(T, ' ', string(P), ' ', string(Pointer(S)));
  string(P) := '';
  WriteLn(P = nil, ' ', T);
end.
