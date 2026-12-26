program widechars;

{ WideChar: case, sets, comparisons, for, with Char and strings }

{$mode objfpc}{$H+}
var C: WideChar; N: Integer; S: UnicodeString; K: Char;
begin
  C := 'b';
  case C of 'a': N := 1; 'b'..'d': N := 2; else N := 3; end;
  WriteLn(N, ' ', C in ['a'..'c'], ' ', C = 'b', ' ', C <> 'x', ' ', C < 'c', ' ', 'c' > C);
  K := C; WriteLn(K); C := K; Inc(C); WriteLn(Ord(C));
  C := WideChar(65); S := C; WriteLn(S, Length(S));
  for C := 'a' to 'e' do Write(Ord(C), ' '); WriteLn;
  S := 'x' + C; WriteLn(Length(S)); S := S + C + 'z'; WriteLn(S);
end.
